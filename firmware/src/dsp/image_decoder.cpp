#include "image_decoder.h"
#include <math.h>
#include <string.h>

static constexpr float PI2 = 6.2831853f;
static int clampByte(float v) { return v <= 0 ? 0 : v >= 255 ? 255 : (int)v; }

// ---------- frecuencia ----------

float FmDemod::feed(int16_t x) {
  static float h[N];
  static const float dc = cosf(PI2 * 1700 / 8000), ds = sinf(PI2 * 1700 / 8000);
  if (h[N / 2] == 0) {   // pasa bajos de 1000 Hz
    float sum = 0;
    for (int i = 0; i < N; i++) {
      float t = i - N / 2, w = 0.54f - 0.46f * cosf(PI2 * i / (N - 1));
      h[i] = w * (t == 0 ? 0.25f : sinf(PI2 * 0.125f * t) / (PI2 / 2 * t));
      sum += h[i];
    }
    for (float& v : h) v /= sum;
  }
  re_[p_] = x * c_;
  im_[p_] = -x * s_;
  float c = c_ * dc - s_ * ds, k = 1.5f - 0.5f * (c_ * c_ + s_ * s_);   // el giro se corrige solo
  s_ = (c_ * ds + s_ * dc) * k;
  c_ = c * k;
  if (++p_ == N) p_ = 0;
  float r = 0, i = 0;
  for (int n = 0, q = p_; n < N; n++) { r += re_[q] * h[n]; i += im_[q] * h[n]; if (++q == N) q = 0; }
  float hz = 1700 + atan2f(i * lr_ - r * li_, r * lr_ + i * li_) * (8000 / PI2);
  lr_ = r;
  li_ = i;
  return hz;
}

// ---------- SSTV ----------

#define SCOTTIE(n, v, s) {n, v, SSTV_GBR, 320, 256, 3 + 2 * s, 9, 3 * s + 13.5f, {1.5f, 3 + s, 13.5f + 2 * s}, {s, s, s}}
#define MARTIN(n, v, s) {n, v, SSTV_GBR, 320, 256, 0, 4.862f, 3 * s + 7.15f, {5.434f, 6.006f + s, 6.578f + 2 * s}, {s, s, s}}
#define PD(n, v, w, h, s) {n, v, SSTV_PD, w, h, 0, 20, 22.08f + 4 * s, {22.08f, 22.08f + s, 22.08f + 2 * s, 22.08f + 3 * s}, {s, s, s, s}}
#define WRAASE(n, v, s) {n, v, SSTV_RGB, 320, 256, 0, 5.5225f, 6.0225f + 3 * s, {6.0225f, 6.0225f + s, 6.0225f + 2 * s}, {s, s, s}}
#define PASOKON(n, v, u) {n, v, SSTV_RGB, 640, 496, 0, 25 * u, 1965 * u, {30 * u, 675 * u, 1320 * u}, {640 * u, 640 * u, 640 * u}}
const SstvMode SSTV_MODES[] = {
    MARTIN("Martin 1", 44, 146.432f), MARTIN("Martin 2", 40, 73.216f),
    SCOTTIE("Scottie 1", 60, 138.24f), SCOTTIE("Scottie 2", 56, 88.064f), SCOTTIE("Scottie DX", 76, 345.6f),
    {"Robot 36", 8, SSTV_R36, 320, 240, 0, 9, 150, {12, 106}, {88, 44}},
    {"Robot 72", 12, SSTV_R72, 320, 240, 0, 9, 300, {12, 156, 231}, {138, 69, 69}},
    PD("PD 50", 93, 320, 256, 91.52f), PD("PD 90", 99, 320, 256, 170.24f), PD("PD 120", 95, 640, 496, 121.6f), PD("PD 160", 98, 512, 400, 195.584f),
    PD("PD 180", 96, 640, 496, 183.04f), PD("PD 240", 97, 640, 496, 244.48f), PD("PD 290", 94, 800, 616, 228.8f),
    WRAASE("Wraase SC2-60", 59, 78.12f), WRAASE("Wraase SC2-120", 63, 156.5025f), WRAASE("Wraase SC2-180", 55, 235.0f),
    PASOKON("Pasokon P3", 113, 0.2083333f), PASOKON("Pasokon P5", 114, 0.3125f), PASOKON("Pasokon P7", 115, 0.4166667f)};
const int SSTV_COUNT = sizeof SSTV_MODES / sizeof *SSTV_MODES;

void SstvDecoder::reset() {
  on_ = false;
  m_ = nullptr;
  total_ = blocks_ = 0;
  sum_ = inBlock_ = 0;
  line_ = offset_ = 0;
  for (float& h : hist_) h = 0;
}

void SstvDecoder::feed(const int16_t* x, int n) {
  while (n--) {
    float hz = fm_.feed(*x++), v = (hz - 1050) / 5.2f;
    ring_[total_++ % RING] = clampByte(v + 0.5f);
    sum_ += hz;
    if (++inBlock_ == BLOCK) { inBlock_ = 0; block(sum_ / BLOCK); sum_ = 0; }
    while (on_ && total_ - base_ >= start_ + m_->period * rate_ + MARGIN) line();
  }
}

// Busca el encabezado: 1900 Hz, un arranque de 1200 Hz, 7 bits más paridad de 30 ms cada uno y un final de 1200 Hz.
void SstvDecoder::block(float hz) {
  hist_[blocks_++ % HIST] = hz;
  if (blocks_ < HIST) return;
  auto avg = [&](int from, int n) { float s = 0; for (int i = 0; i < n; i++) s += hist_[(blocks_ - 144 + from + i) % HIST]; return s / n; };   // de a 2,5 ms; 24 de guía y 10 bits de 12
  auto steady = [&](int from, int n, float f) { int bad = 0; for (int i = 0; i < n; i++) bad += fabsf(hist_[(blocks_ - 144 + from + i) % HIST] - f) > 150; return bad < 5; };
  if (avg(26, 8) > 1400 || avg(134, 8) > 1400) return;       // casi siempre termina acá
  float lead = avg(0, 18);
  if (fabsf(lead - 1900) > 150 || !steady(0, 20, lead)) return;
  float off = lead - 1900;
  if (fabsf(avg(26, 8) - 1200 - off) > 60 || fabsf(avg(134, 8) - 1200 - off) > 60) return;
  int code = 0, ones = 0;
  for (int b = 0; b < 8; b++) {
    float f = avg(38 + b * 12, 8) - off;
    if (fabsf(f - 1200) < 20 || f < 1000 || f > 1400) return;
    if (f < 1200) { ones++; if (b < 7) code |= 1 << b; }
  }
  if (ones & 1) return;
  // Afina el comienzo con el salto de 1900 a 1200 Hz del arranque.
  float best = 0;
  int at = 0;
  for (int d = -40; d <= 40; d++) {
    int32_t p = (int32_t)(total_ - 120 * BLOCK) + d;
    int a = 0, b = 0;
    for (int i = 1; i <= 24; i++) { a += ring_[(uint32_t)(p - i) % RING]; b += ring_[(uint32_t)(p + i - 1) % RING]; }
    if (a - b > best) { best = a - b; at = d; }
  }
  for (int i = 0; i < SSTV_COUNT; i++)
    if (SSTV_MODES[i].vis == code) { offset_ = (int)off; return begin(SSTV_MODES[i], at); }
}

void SstvDecoder::begin(const SstvMode& m, float start) {
  if (!pic_.color || pic_.w != W) return;
  bool same = on_ && line_ < 2;                               // el mismo encabezado, visto un poco después
  if (same) return;
  m_ = &m;
  on_ = true;
  rate_ = 8;
  base_ = total_ - 200;
  start_ = 200 + start + (m.syncAt > 0 ? 4.5f * rate_ : 0);   // Scottie manda un sincronismo de más al empezar, pero no todos lo mandan
  line_ = bad_ = 0;
  lastRow_ = -1;
  memset(cr_, 128, W);
  memset(cb_, 128, W);
  pic_.clear();
}

float SstvDecoder::mean(float from, float len) const {
  int a = (int)(from + 0.5f), b = (int)(from + len + 0.5f), s = 0;
  if (b <= a) b = a + 1;
  for (int i = a; i < b; i++) s += ring_[(base_ + (uint32_t)i) % RING];
  return 1050 + 5.2f * s / (b - a);
}

bool SstvDecoder::sync(float at, float len) {                 // ubica el pulso y corrige comienzo y velocidad
  int range = (int)(rate_ * (line_ ? line_ < 4 ? 4 : 2 : m_->syncAt > 0 ? 9 : 5)), n = (int)(len + 0.5f), best = 0;
  if (at - 8 < range) range = at < 8 ? 0 : (int)at - 8;
  float low = 1e9f;
  for (int d = -range; d <= range; d++) {
    float v = mean(at + d, n) + abs(d) * 0.3f;
    if (v < low) { low = v; best = d; }
  }
  if (mean(at + best, n) - offset_ > 1330) return false;
  start_ += best * (line_ ? line_ < 4 ? 0.7f : 0.25f : 1.0f);
  if (line_ >= 4) {
    rate_ += best * 0.02f / m_->period;
    if (rate_ > 8.02f) rate_ = 8.02f;
    if (rate_ < 7.98f) rate_ = 7.98f;
  }
  return true;
}

void SstvDecoder::line() {
  const SstvMode& m = *m_;
  bad_ = sync(start_ + m.syncAt * rate_, m.sync * rate_) ? 0 : bad_ + 1;
  if (bad_ > 25) { on_ = false; return; }                     // se cortó la señal
  uint8_t rgb[W][3], c[4][W];
  int parts = m.kind == SSTV_PD ? 4 : m.kind == SSTV_R36 ? 2 : 3;
  for (int p = 0; p < parts; p++) {
    float step = m.len[p] * rate_ / W, at = start_ + m.at[p] * rate_;
    for (int x = 0; x < W; x++) c[p][x] = level(mean(at + x * step, step));
    c[p][0] = c[p][1];                                        // los bordes se mezclan con lo de al lado
    c[p][W - 1] = c[p][W - 2];
  }
  auto mix = [&](const uint8_t* y) {
    for (int x = 0; x < W; x++) {
      float l = 1.164457f * (y[x] - 16), r = cr_[x] - 128, b = cb_[x] - 128;
      rgb[x][0] = clampByte(l + 1.596128f * r);
      rgb[x][1] = clampByte(l - 0.813022f * r - 0.391786f * b);
      rgb[x][2] = clampByte(l + 2.017364f * b);
    }
  };
  if (m.kind <= SSTV_RGB) {
    static const uint8_t ORDER[2][3] = {{1, 2, 0}, {0, 1, 2}};
    for (int x = 0; x < W; x++) for (int p = 0; p < 3; p++) rgb[x][ORDER[m.kind][p]] = c[p][x];
    emit(line_, rgb);
  } else if (m.kind == SSTV_R36) {                            // una línea trae un color y la siguiente el otro
    memcpy(mean(start_ + 100 * rate_, 4.5f * rate_) - offset_ < 1900 ? cr_ : cb_, c[1], W);
    mix(c[0]);
    emit(line_, rgb);
  } else {
    memcpy(cr_, c[1], W);
    memcpy(cb_, c[2], W);
    mix(c[0]);
    emit(line_, rgb);
    if (m.kind == SSTV_PD) { mix(c[3]); emit(line_ + 1, rgb); }
  }
  line_ += m.kind == SSTV_PD ? 2 : 1;
  start_ += m.period * rate_;
  if (line_ >= m.h) { line_ = m.h; on_ = false; }
  uint32_t move = start_ > 1000 ? (uint32_t)start_ - 500 : 0;  // que el número no crezca y pierda precisión
  base_ += move;
  start_ -= move;
}

void SstvDecoder::emit(int y, const uint8_t rgb[][3]) {
  int rows = m_->h * W / m_->w, r = y * rows / m_->h;
  if (rows > H) { rows = H; r = y * H / m_->h; }
  int end = (y + 1) * rows / m_->h;
  if (end <= r) end = r + 1;
  for (; r < end && r < H; r++) {
    bool again = r == lastRow_;                               // dos líneas en la misma fila: se promedian
    for (int x = 0; x < W; x++) {
      uint16_t c = (rgb[x][0] >> 3) << 11 | (rgb[x][1] >> 2) << 5 | rgb[x][2] >> 3;
      if (again) { uint16_t o = pic_.get(x, r); c = (c & o) + (((c ^ o) & 0xF7DE) >> 1); }
      pic_.set(x, r, c);
    }
    lastRow_ = r;
    pic_.touch(r);
  }
}

// ---------- fax ----------

void FaxDecoder::reset() {
  on_ = false;
  n_ = nCell_ = cell_ = sums_ = tone_ = toneWas_ = whites_ = phased_ = y_ = shift_ = 0;
  rows_ = col_ = first_ = 0;
  memset(goer_, 0, sizeof goer_);
  memset(acc_, 0, sizeof acc_);
}

void FaxDecoder::start(int ioc) {
  if (ioc) ioc_ = ioc;
  on_ = true;
  y_ = sums_ = shift_ = phased_ = whites_ = 0;
  rows_ = 0;
  memset(acc_, 0, sizeof acc_);
  pic_.clear();
}

void FaxDecoder::feed(const int16_t* x, int n) {
  static float K[3];
  if (!K[0]) { const int F[3] = {300, 675, 450}; for (int i = 0; i < 3; i++) K[i] = 2 * cosf(PI2 * F[i] / 8000); }   // comienzo 576, comienzo 288 y final
  while (n--) {
    float v = (fm_.feed(*x++) - 1500) * 0.31875f;             // 1500 Hz negro, 2300 Hz blanco
    v = v < 0 ? 0 : v > 255 ? 255 : v;
    for (int i = 0; i < 3; i++) { float s = v - 128 + K[i] * goer_[i][0] - goer_[i][1]; goer_[i][1] = goer_[i][0]; goer_[i][0] = s; }
    col_ += v;
    nCell_++;
    n_++;
    if (n_ * W >= (cell_ + 1) * LINE) { now_[cell_++] = clampByte(col_ / nCell_); col_ = 0; nCell_ = 0; }
    if (n_ == LINE) { n_ = cell_ = 0; line(); }
  }
}

void FaxDecoder::line() {   // terminó medio segundo de señal
  static float K[3];
  if (!K[0]) { const int F[3] = {300, 675, 450}; for (int i = 0; i < 3; i++) K[i] = 2 * cosf(PI2 * F[i] / 8000); }
  int t = 0;
  for (int i = 0; i < 3; i++) {
    float a = goer_[i][0], b = goer_[i][1], m = sqrtf(fmaxf(0, a * a + b * b - K[i] * a * b)) * 2 / LINE;
    goer_[i][0] = goer_[i][1] = 0;
    if (m > 45) t = i + 1;                                    // el blanco y negro alternado, bien marcado
  }
  tone_ = t && t == toneWas_ ? tone_ + 1 : t ? 1 : 0;
  toneWas_ = t;
  if (tone_ == 3 && t < 3) return start(t == 1 ? 576 : 288);
  if (tone_ == 3 && t == 3) { on_ = false; return; }
  if (!on_ || t) return;
  // Líneas de alineación: todo negro con una marca blanca corta (5 %) siempre en el mismo lugar, o al revés.
  if (phased_ >= 0) {
    int lo = 0, hi = 0, first = -1, mid = 0;
    for (int x = 0; x < W; x++) { lo += now_[x] < 100; hi += now_[x] > 155; }
    bool white = lo > hi;
    int few = white ? hi : lo, many = white ? lo : hi;
    if (few > W * 3 / 100 && few < W * 8 / 100 && many > W * 90 / 100) {
      for (int x = 0; x < W; x++) {
        if ((now_[x] > 127) != white) continue;
        if (first < 0) first = x;
        mid += (x - first + W / 2) % W - W / 2;
      }
      int n = 0;
      for (int x = 0; x < W; x++) n += (now_[x] > 127) == white;
      mid = (first + mid / n + W) % W;
      int d = abs(mid - mark_);
      whites_ = d < 8 || d > W - 8 ? whites_ + 1 : 1;
      mark_ = mid;
      if (whites_ >= 3) { shift_ = mid; phased_ = 1; }
    } else if (phased_) phased_ = -1;                         // empezó la imagen
    if (phased_ > 0) return;
  }
  for (int x = 0; x < W; x++) acc_[x] += now_[(x + shift_) % W];
  sums_++;
  rows_ += W / (PI2 / 2 * ioc_);                              // filas de pantalla por línea, para no deformar
  if (rows_ >= 1) { rows_ -= 1; flush(); }
}

void FaxDecoder::flush() {
  if (!pic_.w || pic_.color) return;
  if (y_ >= pic_.h) { pic_.scroll(Picture::STRIP); y_ -= Picture::STRIP; }
  for (int x = 0; x < W; x++) { pic_.setGray(x, y_, acc_[x] / sums_ >> 4); acc_[x] = 0; }
  pic_.touch(y_++);
  sums_ = 0;
}

// ---------- Feld Hell ----------

void HellDecoder::reset() {
  memset(s1_, 0, sizeof s1_);
  memset(s2_, 0, sizeof s2_);
  memset(avg_, 0, sizeof avg_);
  ph_ = re_ = im_ = peak_ = floor_ = due_ = 0;
  n_ = count_ = dot_ = x_ = y_ = 0;
  best_ = 9;
}

void HellDecoder::feed(const int16_t* x, int n) {
  static float K[TONES];
  if (!K[0]) for (int i = 0; i < TONES; i++) K[i] = 2 * cosf(PI2 * (500 + i * 50) / 8000);
  constexpr float DOT = 8000 / (17.5f * DOTS);                // muestras por punto
  while (n--) {
    float v = *x++;
    for (int i = 0; i < TONES; i++) { float s = v + K[i] * s1_[i] - s2_[i]; s2_[i] = s1_[i]; s1_[i] = s; }
    if (++n_ == 160) {                                        // sigue el tono más fuerte
      n_ = 0;
      int top = 0;
      for (int i = 0; i < TONES; i++) {
        float p = sqrtf(fmaxf(0, s1_[i] * s1_[i] + s2_[i] * s2_[i] - K[i] * s1_[i] * s2_[i])) / 160;
        s1_[i] = s2_[i] = 0;
        avg_[i] += (p - avg_[i]) * 0.03f;
        if (avg_[i] > avg_[top]) top = i;
      }
      if (avg_[top] > avg_[best_] * 1.3f) best_ = top;
    }
    ph_ += PI2 * pitch() / 8000;
    if (ph_ > PI2) ph_ -= PI2;
    re_ += v * cosf(ph_);
    im_ += v * sinf(ph_);
    count_++;
    due_ += 1;
    if (due_ < DOT) continue;
    due_ -= DOT;
    float e = sqrtf(re_ * re_ + im_ * im_) / count_;
    re_ = im_ = count_ = 0;
    peak_ = e > peak_ ? peak_ + (e - peak_) * 0.3f : peak_ * 0.9995f;
    floor_ = e < floor_ ? e : floor_ + (e - floor_) * 0.002f;
    float g = peak_ > floor_ * 1.5f + 5 ? (e - floor_) / (peak_ - floor_) : 0;
    int c = g <= 0.1f ? 0 : g >= 0.75f ? 15 : (int)((g - 0.1f) / 0.65f * 15);
    if (pic_.w && !pic_.color) {
      for (int k = 0; k < 2; k++)                             // dos veces, una arriba de otra: siempre se ve una entera
        for (int d = 0; d < 4; d++) pic_.setGray(x_ + d % 2, y_ * ROW + 6 + (2 * DOTS - 1 - dot_ - k * DOTS) * 2 + d / 2, c);
      if (dot_ == DOTS - 1) for (int s = 0; s < ROW / Picture::STRIP; s++) pic_.touch(y_ * ROW + s * Picture::STRIP);
    }
    if (++dot_ == DOTS) {
      dot_ = 0;
      x_ += 2;
      if (x_ >= W) { x_ = 0; if (y_ == H / ROW - 1) pic_.scroll(ROW); else y_++; }
    }
  }
}
