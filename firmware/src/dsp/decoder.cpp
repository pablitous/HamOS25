#include "decoder.h"
#include <math.h>
#include <string.h>

// ---------- CW ----------

void CwDecoder::reset() {
  memset(this, 0, sizeof *this);
  dit_ = 60;   // 20 palabras por minuto para empezar
  best_ = 6;
  code_ = 1;
  spaced_ = true;
}

static char morse(int code) {   // código con un 1 adelante: punto = 0, raya = 1
  static const struct { uint8_t code; char c; } T[] = {
      {0b101, 'A'}, {0b11000, 'B'}, {0b11010, 'C'}, {0b1100, 'D'}, {0b10, 'E'}, {0b10010, 'F'}, {0b1110, 'G'}, {0b10000, 'H'}, {0b100, 'I'},
      {0b10111, 'J'}, {0b1101, 'K'}, {0b10100, 'L'}, {0b111, 'M'}, {0b110, 'N'}, {0b1111, 'O'}, {0b10110, 'P'}, {0b11101, 'Q'}, {0b1010, 'R'},
      {0b1000, 'S'}, {0b11, 'T'}, {0b1001, 'U'}, {0b10001, 'V'}, {0b1011, 'W'}, {0b11001, 'X'}, {0b11011, 'Y'}, {0b11100, 'Z'},
      {0b111111, '0'}, {0b101111, '1'}, {0b100111, '2'}, {0b100011, '3'}, {0b100001, '4'}, {0b100000, '5'}, {0b110000, '6'}, {0b111000, '7'},
      {0b111100, '8'}, {0b111110, '9'}, {0b1010101, '.'}, {0b1110011, ','}, {0b1001100, '?'}, {0b110010, '/'}, {0b110001, '='}, {0b101010, '+'},
      {0b1100001, '-'}, {0b1011010, '@'}, {0b1111000, ':'}, {0b110110, '('}, {0b1101101, ')'}};
  for (auto& t : T) if (t.code == code) return t.c;
  return '_';
}

void CwDecoder::element(float ms) {   // punto o raya, y de paso aprende la velocidad
  bool dash = ms > dit_ * 2;
  float unit = dash ? ms / 3 : ms;
  if (unit > 15 && unit < 250) dit_ += (unit - dit_) * 0.2f;
  if (len_ < 7) { code_ = code_ << 1 | dash; len_++; }
}

void CwDecoder::letter(TextSink& out) {
  if (!len_) return;
  char c = morse(code_);
  out.put(c);
  len_ = 0;
  code_ = 1;
  spaced_ = false;
}

void CwDecoder::block(TextSink& out) {
  float p[TONES];
  int top = 0;
  for (int i = 0; i < TONES; i++) {
    float k = 2 * cosf(2 * (float)M_PI * (400 + i * STEP) / 8000);
    p[i] = sqrtf(fmaxf(0, s1_[i] * s1_[i] + s2_[i] * s2_[i] - k * s1_[i] * s2_[i])) / BLOCK;
    s1_[i] = s2_[i] = 0;
    avg_[i] += (p[i] - avg_[i]) * 0.02f;
    if (avg_[i] > avg_[top]) top = i;
  }
  if (avg_[top] > avg_[best_] * 1.3f) best_ = top;   // se queda con el tono más fuerte
  float v = p[best_];
  peak_ = v > peak_ ? peak_ + (v - peak_) * 0.4f : peak_ * 0.998f;
  floor_ = v < floor_ ? floor_ + (v - floor_) * 0.3f : floor_ + (v - floor_) * 0.004f;
  bool signal = peak_ > 40 && peak_ > floor_ * 3;
  float mid = floor_ + (peak_ - floor_) * (on_ ? 0.4f : 0.55f);
  bool on = signal && v > mid;
  run_++;
  float ms = run_ * 8;
  if (on != on_) {
    if (on_ && ms > dit_ * 0.35f) element(ms);
    on_ = on;
    run_ = 0;
  } else if (!on) {
    if (len_ && ms > dit_ * 2.1f) letter(out);
    if (!spaced_ && ms > dit_ * 5) { out.put(' '); spaced_ = true; }
  }
}

void CwDecoder::feed(const int16_t* x, int n, TextSink& out) {
  static float K[TONES];
  if (!K[0]) for (int i = 0; i < TONES; i++) K[i] = 2 * cosf(2 * (float)M_PI * (400 + i * STEP) / 8000);
  while (n--) {
    float v = *x++;
    for (int i = 0; i < TONES; i++) { float s = v + K[i] * s1_[i] - s2_[i]; s2_[i] = s1_[i]; s1_[i] = s; }
    if (++n_ >= BLOCK) { n_ = 0; block(out); }
  }
}

// ---------- RTTY ----------

void RttyDecoder::reset() {
  bool inv = inverted;
  int c = center;
  memset(this, 0, sizeof *this);
  inverted = inv;
  center = c;
}

void RttyDecoder::feed(const int16_t* x, int n, TextSink& out) {
  static const char L[33] = "\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV", F[33] = "\0003\n- \a87\r$4',!:(5\")2#6019?&\0./;";
  const float w[2] = {2 * (float)M_PI * (center - 85) / 8000, 2 * (float)M_PI * (center + 85) / 8000};
  while (n--) {
    float v = *x++, e[2];
    for (int t = 0; t < 2; t++) {   // energía de cada tono en el último bit
      ph_[t] += w[t];
      if (ph_[t] > 2 * (float)M_PI) ph_[t] -= 2 * (float)M_PI;
      float a = v * cosf(ph_[t]), b = v * sinf(ph_[t]);
      re_[t] += a - hist_[t][0][pos_];
      im_[t] += b - hist_[t][1][pos_];
      hist_[t][0][pos_] = a;
      hist_[t][1][pos_] = b;
      e[t] = re_[t] * re_[t] + im_[t] * im_[t];
    }
    if (++pos_ >= BIT) pos_ = 0;
    bool mark = (e[0] < e[1]) == inverted;   // reposo en el tono de abajo, salvo invertido
    bool alive = e[0] + e[1] > 4e6f;
    if (!bit_) {
      idle_ = mark && alive ? idle_ + 1 : idle_;
      if (!mark && alive && idle_ > BIT / 2) { bit_ = 1; wait_ = BIT / 2; code_ = 0; }
      if (!alive) idle_ = 0;
      continue;
    }
    if (--wait_ > 0) continue;
    wait_ = BIT;
    if (bit_ == 1) { if (mark) { bit_ = 0; continue; } }   // no era un arranque
    else if (bit_ <= 6) code_ |= mark << (bit_ - 2);
    else {
      bit_ = 0;
      idle_ = mark ? BIT : 0;
      if (!mark) continue;
      if (code_ == 27) figs_ = true;
      else if (code_ == 31) figs_ = false;
      else {
        char c = figs_ ? F[code_] : L[code_];
        if (c == ' ') figs_ = false;
        if (c && c != '\r' && c != '\a') out.put(c);
      }
      continue;
    }
    bit_++;
  }
}
