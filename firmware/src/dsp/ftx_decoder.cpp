// La búsqueda de señales y la corrección de errores siguen a ft8_lib, de Kārlis Goba (licencia MIT, en ft8/LICENSE).
#include "ftx_decoder.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C" {
#include "ft8/constants.h"
#include "ft8/crc.h"
#include "ft8/message.h"
}

static constexpr float PI2 = 6.2831853f;
// Cada punto ocupa 4 bits. Los escalones crecen con el nivel: finos cerca del ruido y anchos arriba, para no saturar.
static const int8_t LEVEL[16] = {-20, -12, -6, 0, 4, 8, 12, 17, 23, 30, 37, 45, 54, 65, 78, 94};   // medios dB

// ---------- distintivos ya escuchados ----------
// Algunos mensajes traen solo un número en lugar del distintivo: se busca entre los que ya aparecieron.

static struct { char call[12]; uint32_t hash; } calls[48];
static int callAt = 0;
static void saveCall(const char* c, uint32_t h) {
  h &= 0x3FFFFF;
  for (auto& k : calls) if (k.hash == h && !strcmp(k.call, c)) return;
  strncpy(calls[callAt].call, c, 11);
  calls[callAt].call[11] = 0;
  calls[callAt].hash = h;
  callAt = (callAt + 1) % 48;
}
static bool findCall(ftx_callsign_hash_type_t type, uint32_t h, char* o) {
  int s = type == FTX_CALLSIGN_HASH_10_BITS ? 12 : type == FTX_CALLSIGN_HASH_12_BITS ? 10 : 0;
  for (auto& k : calls) if (*k.call && k.hash >> s == h) { strcpy(o, k.call); return true; }
  *o = 0;
  return false;
}
static ftx_callsign_hash_interface_t hashes = {findCall, saveCall};

// ---------- memoria ----------

bool FtxDecoder::begin(bool ft4, bool small) {
  end();
  ft4_ = ft4;
  osr_ = small ? 1 : 2;
  tones_ = ft4 ? 4 : 8;
  slot_ = ft4 ? 7500 : 15000;
  down_ = ft4 ? 3 : 5;                                  // 8000 x 4 / 5 = 6400: un símbolo de FT8 son 1024 muestras justas
  int sym = ft4 ? 512 : 1024;
  hop_ = sym / 2;
  fft_ = sym * osr_;
  float tone = ft4 ? 20.8333f : 6.25f;
  first_ = (int)(200 / tone) * osr_;
  bins_ = (int)(2900 / tone) * osr_ - first_;
  rows_ = ft4 ? 246 : 174;                              // medios símbolos
  bool ok = (hist_ = (int16_t*)calloc(fft_, 2)) && (work_ = (float*)malloc(fft_ * sizeof(float))) && (sin_ = (float*)malloc((fft_ / 4 + 1) * sizeof(float)));
  for (int i = 0; ok && i < memory(); i++) ok = (mag_[i] = (uint8_t*)calloc(1, (bins_ + 1) / 2));
  if (!ok) { end(); return false; }
  for (int i = 0; i <= fft_ / 4; i++) sin_[i] = sinf(PI2 * i / fft_);
  float cut = (ft4 ? 3700.f : 3080.f) / (8000 * L);     // filtro para cambiar la velocidad de muestreo
  for (int p = 0; p < L; p++) {
    float sum = 0;
    for (int i = 0; i < TAPS; i++) {
      float t = i * L + p - (TAPS * L - 1) / 2.f, w = 0.54f + 0.46f * cosf(PI2 * t / (TAPS * L));
      sum += taps_[p][i] = sinf(PI2 * cut * t) / t * w;
    }
    for (float& v : taps_[p]) v /= sum;
  }
  memset(in_, 0, sizeof in_);
  inAt_ = phase_ = fill_ = n_ = base_ = read_ = 0;
  at_ = corr_ = 0;
  start_ = slotStart_ = -1;
  noise_ = 0;
  taking_ = found_ = trust_ = false;
  last_ = total_ = miss_ = 0;
  return true;
}

void FtxDecoder::end() {
  for (auto& r : mag_) { free(r); r = nullptr; }
  free(hist_); free(work_); free(sin_);
  hist_ = nullptr; work_ = sin_ = nullptr;
  stage_ = IDLE;
}

// ---------- audio ----------

float FtxDecoder::sine(int k) const {
  k &= fft_ - 1;
  int q = fft_ / 4;
  return k <= q ? sin_[k] : k <= 2 * q ? sin_[2 * q - k] : k <= 3 * q ? -sin_[k - 2 * q] : -sin_[4 * q - k];
}

void FtxDecoder::fft(float* x, int n) const {           // n complejos, en el lugar
  for (int i = 1, j = 0; i < n; i++) {
    int b = n >> 1;
    for (; j & b; b >>= 1) j ^= b;
    j ^= b;
    if (i < j) { float a = x[2 * i], c = x[2 * i + 1]; x[2 * i] = x[2 * j]; x[2 * i + 1] = x[2 * j + 1]; x[2 * j] = a; x[2 * j + 1] = c; }
  }
  for (int len = 2; len <= n; len <<= 1) {
    int h = len / 2, step = fft_ / len;
    for (int k = 0; k < h; k++) {
      float c = sine(k * step + fft_ / 4), s = -sine(k * step);
      for (int i = k; i < n; i += len) {
        float *a = x + 2 * i, *b = a + len;
        float r = b[0] * c - b[1] * s, m = b[0] * s + b[1] * c;
        b[0] = a[0] - r; b[1] = a[1] - m; a[0] += r; a[1] += m;
      }
    }
  }
}

void FtxDecoder::row() {
  for (int i = 0; i < fft_; i++) work_[i] = hist_[i] * (0.5f - 0.5f * sine(i + fft_ / 4));
  int n = fft_ / 2;
  fft(work_, n);                                        // los pares van como parte real y los impares como imaginaria
  float sum = 0;
  uint8_t* o = mag_[(base_ + n_) % memory()];
  for (int i = 0; i < bins_; i++) {
    int k = first_ + i;
    float ar = work_[2 * k], ai = work_[2 * k + 1], br = work_[2 * (n - k)], bi = -work_[2 * (n - k) + 1];
    float er = ar + br, ei = ai + bi, dr = ai - bi, di = br - ar, c = sine(k + fft_ / 4), sn = -sine(k);
    float re = er + dr * c - di * sn, im = ei + dr * sn + di * c;
    float v = 20 * log10f(re * re + im * im + 1);       // medios dB
    sum += v;
    int d = (int)(v - noise_), q = 0;
    while (q < 15 && d * 2 >= LEVEL[q] + LEVEL[q + 1]) q++;
    if (i & 1) o[i / 2] |= q << 4; else o[i / 2] = q;
  }
  float mean = sum / bins_;
  noise_ = noise_ ? noise_ + (mean - noise_) * 0.1f : mean;
}

void FtxDecoder::feed(const int16_t* x, int n, uint32_t ms, bool exact) {
  if (!hist_ || n <= 0) return;
  if (exact && !trust_) corr_ = 0;
  trust_ = exact;
  int32_t now = (ms + corr_) % slot_;
  if (!taking_ && now < at_) {                          // empieza un turno
    taking_ = true;
    n_ = fill_ = 0;
    start_ = trust_ ? (int32_t)ms - now : -1;
  }
  at_ = now;
  for (int i = 0; i < n; i++) {
    in_[inAt_] = in_[inAt_ + TAPS] = x[i];
    inAt_ = (inAt_ + 1) % TAPS;                         // la más vieja
    for (; phase_ < L; phase_ += down_) {
      const float *t = taps_[phase_], *p = in_ + inAt_;
      float v = 0;
      for (int k = 0; k < TAPS; k++) v += t[k] * p[TAPS - 1 - k];
      hist_[fft_ - hop_ + fill_] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
      if (++fill_ < hop_) continue;
      fill_ = 0;
      if (!noise_) row();                               // para arrancar con una idea del ruido
      if (taking_) {
        row();
        n_++;
        if (n_ == SPARE && stage_ != IDLE) finish();    // el turno nuevo ya pisa al anterior
        if (n_ == rows_) {
          taking_ = false;
          stage_ = SEARCH;
          read_ = base_;
          base_ = (base_ + rows_) % memory();
          n_ = pos_ = cands_ = done_ = total_ = dts_ = dtSum_ = 0;
          slotStart_ = start_;
        }
      }
      memmove(hist_, hist_ + hop_, (fft_ - hop_) * 2);
    }
    phase_ -= L;
  }
}

// ---------- búsqueda ----------

int FtxDecoder::level(int r, int f) const { r += read_; uint8_t b = mag_[r < memory() ? r : r - memory()][f / 2]; return LEVEL[f & 1 ? b >> 4 : b & 15]; }

int FtxDecoder::score(int t, int f) const {             // qué tan bien aparecen los tonos de sincronismo
  int sum = 0, n = 0, groups = ft4_ ? 4 : 3, len = ft4_ ? 4 : 7, gap = ft4_ ? 33 : 36, from = ft4_ ? 1 : 0;
  for (int m = 0; m < groups; m++)
    for (int k = 0; k < len; k++) {
      int r = t + 2 * (from + gap * m + k), tone = ft4_ ? kFT4_Costas_pattern[m][k] : kFT8_Costas_pattern[k];
      if (r < 0) continue;
      if (r >= rows_) break;
      int at = f + tone * osr_, v = level(r, at);
      if (tone) { sum += v - level(r, at - osr_); n++; }
      if (tone < tones_ - 1) { sum += v - level(r, at + osr_); n++; }
      if (k && r >= 2) { sum += v - level(r - 2, at); n++; }
      if (k + 1 < len && r + 2 < rows_) { sum += v - level(r + 2, at); n++; }
    }
  return n ? sum / n : 0;
}

bool FtxDecoder::work(FtxSink& out) {
  if (stage_ == SEARCH) {
    int from = ft4_ ? -20 : -16, to = ft4_ ? 72 : 36, top = bins_ - tones_ * osr_, step = 120, parts = (top + step - 1) / step;
    int t = from + pos_ / parts, f = pos_ % parts * step;
    pos_++;
    if (t >= to) { stage_ = TRY; done_ = 0; return true; }
    for (int e = f + step < top ? f + step : top; f < e; f++) {
      int s = score(t, f);
      if (s < 9 || (cands_ == CANDS && s <= cand_[CANDS - 1].score)) continue;
      int i = cands_ < CANDS ? cands_++ : CANDS - 1;     // queda ordenada, la mejor primero
      for (; i && cand_[i - 1].score < s; i--) cand_[i] = cand_[i - 1];
      cand_[i] = {(int16_t)s, (int16_t)t, (int16_t)f};
    }
    return true;
  }
  if (stage_ != TRY) return false;
  while (done_ < cands_) {
    const Cand& c = cand_[done_++];
    bool near = false;
    for (int i = 0; i < total_ && i < SEEN; i++) near |= abs(hit_[i].t - c.t) <= 3 && abs(hit_[i].f - c.f) <= osr_;
    if (near) continue;                                 // es la misma señal
    attempt(c, out);
    return true;
  }
  finish();
  return false;
}

void FtxDecoder::finish() {
  stage_ = IDLE;
  last_ = total_;
  miss_ = total_ ? 0 : miss_ + 1;
  if (trust_) return;
  // Sin hora exacta: corre el comienzo del turno hasta encontrar mensajes, y después se queda ahí.
  int shift = 0;
  if (total_) { shift = -(dtSum_ / dts_ * 10); found_ = true; }
  else if (!found_ || miss_ > 8) { shift = -slot_ / 6; found_ = taking_ = false; }
  corr_ = (corr_ + shift + slot_) % slot_;
  at_ = (at_ + shift + slot_) % slot_;                  // para no confundir el cambio con un turno nuevo
}

// ---------- mensaje ----------

static float tanhFast(float x) {
  if (x < -4.97f) return -1;
  if (x > 4.97f) return 1;
  float y = x * x;
  return x * (945 + y * (105 + y)) / (945 + y * (420 + y * 15));
}
static float atanhFast(float x) { float y = x * x; return x * (945 + y * (-735 + y * 64)) / (945 + y * (-1050 + y * 225)); }

bool FtxDecoder::solve(uint8_t* bits) {                 // LDPC (174, 91) por propagación de creencias
  memset(tov_, 0, sizeof tov_);
  for (int it = 0; it < 22; it++) {
    int ones = 0, bad = 0;
    for (int n = 0; n < 174; n++) ones += bits[n] = llr_[n] + tov_[n][0] + tov_[n][1] + tov_[n][2] > 0;
    if (!ones) return false;
    for (int m = 0; m < 83; m++) { int x = 0; for (int i = 0; i < kFTX_LDPC_Num_rows[m]; i++) x ^= bits[kFTX_LDPC_Nm[m][i] - 1]; bad += x; }
    if (!bad) return true;
    if (it > 8 && bad > 30) return false;               // no va a llegar: no gastar tiempo
    for (int m = 0; m < 83; m++)
      for (int i = 0; i < kFTX_LDPC_Num_rows[m]; i++) {
        int n = kFTX_LDPC_Nm[m][i] - 1;
        float v = llr_[n];
        for (int j = 0; j < 3; j++) if (kFTX_LDPC_Mn[n][j] - 1 != m) v += tov_[n][j];
        toc_[m][i] = tanhFast(-v / 2);
      }
    for (int n = 0; n < 174; n++)
      for (int j = 0; j < 3; j++) {
        int m = kFTX_LDPC_Mn[n][j] - 1;
        float v = 1;
        for (int i = 0; i < kFTX_LDPC_Num_rows[m]; i++) if (kFTX_LDPC_Nm[m][i] - 1 != n) v *= toc_[m][i];
        tov_[n][j] = -2 * atanhFast(v);
      }
  }
  return false;
}

static int most(int a, int b) { return a > b ? a : b; }

bool FtxDecoder::attempt(const Cand& c, FtxSink& out) {
  int data = ft4_ ? 87 : 58, nb = ft4_ ? 2 : 3;
  for (int k = 0; k < data; k++) {
    int sym = ft4_ ? k + (k < 29 ? 5 : k < 58 ? 9 : 13) : k + (k < 29 ? 7 : 14), r = c.t + 2 * sym;
    float* l = llr_ + k * nb;
    if (r < 0 || r >= rows_) { l[0] = l[1] = l[nb - 1] = 0; continue; }
    int s[8];
    for (int i = 0; i < tones_; i++) s[i] = level(r, c.f + (ft4_ ? kFT4_Gray_map[i] : kFT8_Gray_map[i]) * osr_);
    if (ft4_) { l[0] = most(s[2], s[3]) - most(s[0], s[1]); l[1] = most(s[1], s[3]) - most(s[0], s[2]); continue; }
    l[0] = most(most(s[4], s[5]), most(s[6], s[7])) - most(most(s[0], s[1]), most(s[2], s[3]));
    l[1] = most(most(s[2], s[3]), most(s[6], s[7])) - most(most(s[0], s[1]), most(s[4], s[5]));
    l[2] = most(most(s[1], s[3]), most(s[5], s[7])) - most(most(s[0], s[2]), most(s[4], s[6]));
  }
  float a = 0, b = 0;
  for (float v : llr_) { a += v; b += v * v; }
  float var = (b - a * a / 174) / 174;
  if (var <= 0) return false;
  for (float& v : llr_) v *= sqrtf(24 / var);

  uint8_t bits[174], pack[12] = {};
  if (!solve(bits)) return false;
  for (int i = 0; i < 91; i++) if (bits[i]) pack[i / 8] |= 128 >> i % 8;
  uint16_t crc = ftx_extract_crc(pack);
  pack[9] &= 0xF8;
  pack[10] = 0;
  if (crc != ftx_compute_crc(pack, 96 - 14)) return false;
  int n = total_ < SEEN ? total_ : SEEN;
  for (int i = 0; i < n; i++) if (seen_[i] == crc) return false;

  ftx_message_t m;
  ftx_message_init(&m);
  for (int i = 0; i < 10; i++) m.payload[i] = pack[i] ^ (ft4_ ? kFT4_XOR_sequence[i] : 0);
  m.hash = crc;
  FtxMessage o;
  char text[FTX_MAX_MESSAGE_LENGTH + 4] = "";
  ftx_message_offsets_t where;
  if (ftx_message_decode(&m, &hashes, text, &where) != FTX_MESSAGE_RC_OK || !*text) return false;
  if (total_ < SEEN) { seen_[total_] = crc; hit_[total_] = c; }
  total_++;

  // Nivel: el tono de cada símbolo contra el ruido, llevado a los 2500 Hz que usan todos los programas.
  int sum = 0, cnt = 0, groups = ft4_ ? 4 : 3, len = ft4_ ? 4 : 7;
  for (int g = 0; g < groups; g++)
    for (int k = 0; k < len; k++) {
      int r = c.t + 2 * ((ft4_ ? 1 + 33 * g : 36 * g) + k);
      if (r >= 0 && r < rows_) { sum += level(r, c.f + (ft4_ ? kFT4_Costas_pattern[g][k] : kFT8_Costas_pattern[k]) * osr_); cnt++; }
    }
  float sym = ft4_ ? 0.048f : 0.16f, tone = 1 / sym;
  o.ms = slotStart_;
  o.snr = cnt ? sum / cnt / 2 - (ft4_ ? 22 : 27) : 0;
  o.hz = (int16_t)((first_ + c.f) * tone / osr_ + 0.5f);
  float dt = (c.t * 0.5f - (osr_ == 2 ? 1.f : 0.5f)) * sym - 0.5f;
  o.dt = (int16_t)(dt * 100);
  dtSum_ += o.dt;
  dts_++;
  snprintf(o.text, sizeof o.text, "%.35s", text);
  out.message(o);
  return true;
}
