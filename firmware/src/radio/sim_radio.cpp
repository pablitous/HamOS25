#include "sim_radio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../dsp/jt65_decoder.h"
extern "C" {
#include "../dsp/ft8/encode.h"
#include "../dsp/ft8/message.h"
}

float SimRadio::noise() { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 16) / 65536.f; }
static float place(int n) { uint32_t h = (uint32_t)n * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (h & 0xFFFF) / 65536.f; }

float SimRadio::signal(int32_t hz, uint32_t now) {
  float v = .14f + noise() * .1f;
  int g = mode_ == FM ? 200000 : mode_ == AM ? 10000 : 4000, q = hz / g;
  for (int i = q - 1; i <= q + 1; i++)
    if (place(i) > .62f) {
      float d = fabsf(hz - (i + .5f) * g) / (g * .32f);
      if (d < 1) v += (1 - d * d) * (.25f + place(i + 9999) * .6f) * (.75f + .25f * sinf(now / 300.f + i));
    }
  return v > 1 ? 1 : v;
}
uint8_t SimRadio::level(uint32_t now) { s_ += (signal(hz_, now) * .85f - s_) * .25f; return s_ * 255; }

void SimRadio::spectrum(uint32_t now, uint8_t* out, int n) {
  float top = audioKHz(mode_, hz_, filter_), cut = mode_ == FM ? top : atof(FILTERS[mode_][filter_]), part = top / 5;
  bool shut = s_ < sql_ / 60.f;
  float a[5];
  for (int i = 0; i < 5; i++) a[i] = .5f + .5f * sinf(now / 170.f + i * 2.1f);
  bool side = mode_ == USB || mode_ == LSB || mode_ == CW;
  for (int i = 0; i < n; i++) {
    float k = i * top / n, v;
    if (side && k <= cut && !shut) {                     // tonos fijos en la banda: al sintonizar se corren
      float rf = (hz_ + (mode_ == LSB ? -k : k) * 1000) / 900.f;
      int c = (int)floorf(rf);
      float d = (rf - c - .5f) * 900 / 45;
      v = .05f + noise() * .12f + (place(c + 77777) > .6f ? expf(-d * d) * (.4f + .5f * place(c)) : 0);
      out[i] = v >= 1 ? 255 : v * 255;
      continue;
    }
    if (k > cut) v = .02f + noise() * .03f;
    else {
      int j = k / part;
      float d = k - (j + .5f) * part, w = shut ? 0 : expf(-d * d / (top * top * .0016f)) * a[j < 5 ? j : 4];
      v = fmaxf(.05f + noise() * .12f, w * s_ * 1.2f * (1 - k / top * .5f) * (.7f + noise() * .3f));
    }
    out[i] = v >= 1 ? 255 : v * 255;
  }
}
void SimRadio::wave(uint32_t now, int8_t* out, int n) {
  float amp = s_ < sql_ / 60.f ? 0 : .3f + s_ * .6f;
  for (int i = 0; i < n; i++) {
    float a = i / 9.f + now / 90.f, v = (sinf(a) * .5f + sinf(a * 2.3f + 1) * .3f + sinf(a * 5.1f) * .2f) * amp * (.6f + .4f * sinf(now / 260.f + i / 50.f));
    out[i] = v * 120;
  }
}
bool SimRadio::sweepReady(uint32_t now, uint8_t& level) {   // el chip real tarda unos 50 ms por punto
  if (now - askAt_ < 50) return false;
  level = signal(askHz_, now) * 255;
  return true;
}

void SimRadio::status(RadioStatus& s) {
  s = RadioStatus();
  s.ok = true;
  s.rssi = s_ * 70;
  s.snr = s_ * 40;
  s.part = 32; s.fwMajor = '1'; s.fwMinor = '0'; s.compMajor = '6'; s.compMinor = '0'; s.rev = 'A';
  s.antCap = cfg_.antCap ? cfg_.antCap : 1;
  bool fm = mode_ == FM && !narrowFm(mode_, hz_, filter_);
  s.mixer = fm ? hz_ < 64000000 || hz_ > 108000000 : hz_ > 30000000;
  s.chipHz = !s.mixer ? hz_ : fm ? 80000000 : 21400000;
  s.loHz = s.mixer ? abs(hz_ - s.chipHz) : 0;
  if (fm && !s.mixer && cfg_.rds && s_ > .3f) {
    snprintf(s.ps, sizeof s.ps, "FM %d.%d", (int)(hz_ / 1000000), (int)(hz_ / 100000 % 10));
    snprintf(s.rt, sizeof s.rt, "HamOS 25 simulated station");
    s.pty = 10;
    s.stereo = cfg_.stereo && s_ > .5f;
  }
}

// ---------- señales de prueba para los decodificadores ----------

static const uint8_t GLYPHS[][5] = {   // C Q espacio D E H A M S O 2 5, por columnas, punto 0 abajo
    {62, 65, 65, 65, 34}, {62, 65, 69, 66, 61}, {0, 0, 0, 0, 0}, {127, 65, 65, 65, 62}, {127, 73, 73, 73, 65}, {127, 8, 8, 8, 127},
    {63, 68, 68, 68, 63}, {127, 32, 24, 32, 127}, {50, 73, 73, 73, 38}, {62, 65, 65, 65, 62}, {49, 67, 69, 73, 49}, {114, 81, 81, 81, 78}};
static bool letterDot(int n, int col, int row) {   // texto "CQ DE HAMOS25 ", letras de 7 x 7 puntos con el espacio
  static const uint8_t TEXT[] = {0, 1, 2, 3, 4, 2, 5, 6, 7, 9, 8, 10, 11, 2};
  return col > 0 && col < 6 && row >= 0 && row < 7 && GLYPHS[TEXT[n % 14]][col - 1] >> row & 1;
}

static float card(int part, float x, float y) {    // imagen de SSTV: 0 = luz, 1 = rojo, 2 = azul; todo de 0 a 1
  static const float BARS[6][3] = {{1, 1, 0}, {0, 1, 1}, {0, 1, 0}, {1, 0, 1}, {1, 0, 0}, {0, 0, 1}};
  float r, g, b, dx = x - .5f, dy = (y - .55f) * .75f, d = dx * dx + dy * dy;
  int c = (int)((x - .06f) / .88f * 14 * 7), row = 7 - (int)((y - .07f) / .015f);
  if (y > .75f) { const float* k = BARS[x >= 1 ? 5 : (int)(x * 6)]; r = k[0]; g = k[1]; b = k[2]; }
  else if (x > .06f && y > .07f && y < .175f && letterDot(c / 7, c % 7, row - 1)) r = g = b = 1;
  else if (d < .03f) { r = 1; g = .75f - y * .5f; b = .1f; }   // sol
  else { r = .1f + y * .6f; g = .2f + y * .3f; b = .6f - y * .2f; }
  float l = .299f * r + .587f * g + .114f * b;
  return part == 0 ? (16 + 219 * l) / 255 : part == 1 ? .5f + (r - l) * .627f : .5f + (b - l) * .496f;
}
static float chart(float x, int line) {            // mapa del tiempo: marco, isobaras y texto
  float y = line / 700.f, dx = x - .6f, dy = (y - .55f) * .75f, d = sqrtf(dx * dx + dy * dy) + .03f * sinf(x * 9 + y * 7);
  int c = (int)((x - .05f) / .5f * 14 * 7), row = 7 - (int)((y - .04f) / .008f);
  if (x < .012f || x > .988f || y < .012f || y > .985f) return 0;
  if (x > .05f && x < .55f && letterDot(c / 7, c % 7, row)) return 0;
  return d - .07f * floorf(d / .07f) < .006f && d < .5f ? 0 : 1;
}

float SimRadio::tone() {   // frecuencia que toca en este momento, 0 si no hay señal
  if (dec_ == DEC_CW) {
    static const char* const TEXT[] = {"-.-.", "--.-", " ", "-..", ".", " ", "...", "---", "..---", ".....", " ", "-.-", " ", " "};
    static bool key[400];
    static int keys = 0;
    if (!keys)
      for (auto w : TEXT) {
        if (*w == ' ') { keys += 4; continue; }
        for (const char* p = w; *p; p++) { for (int i = 0; i < (*p == '.' ? 1 : 3); i++) key[keys++] = true; keys++; }
        keys += 2;
      }
    return key[pos_ / 480 % keys] ? cfg_.cwPitch : 0;   // 20 palabras por minuto
  }
  if (dec_ == DEC_RTTY) {
    static const char TEXT[] = "CQ DE HAMOS KKK  ", L[33] = "\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV";
    int k = pos_ / 88, half = k % 15, code = (const char*)memchr(L + 1, TEXT[k / 15 % (sizeof TEXT - 1)], 31) - L;
    bool mark = half < 2 ? false : half >= 12 ? true : code >> (half - 2) / 2 & 1;
    return mark ? 2125 : 2295;
  }
  if (dec_ == DEC_HELL) {
    uint32_t dot = (uint32_t)(pos_ / (8000 / 245.f)), col = dot / 14;
    return letterDot(col / 7, col % 7, (int)(dot % 14) / 2) ? 980 : 0;   // 7 puntos de alto, cada uno doble
  }
  if (dec_ == DEC_SSTV) {   // Robot 36
    float ms = pos_ % 312000 / 8.f - 500;
    if (ms < 0) return 0;
    if (ms < 610) return ms >= 300 && ms < 310 ? 1200 : 1900;
    if ((ms -= 610) < 300) { int b = ms / 30; return b == 0 || b == 9 ? 1200 : (0x88 >> (b - 1) & 1) ? 1100 : 1300; }
    ms -= 300;
    int line = ms / 150;
    if (line >= 240) return 0;
    ms -= line * 150;
    if (ms < 9) return 1200;
    if (ms < 12) return 1500;
    if (ms < 100) return 1500 + 800 * card(0, (ms - 12) / 88, line / 240.f);
    if (ms < 104.5f) return line & 1 ? 2300 : 1500;
    return ms < 106 ? 1900 : 1500 + 800 * card(line & 1 ? 2 : 1, (ms - 106) / 44, line / 240.f);
  }
  if (dec_ == DEC_FAX) {    // comienzo, alineación, mapa y final
    int line = pos_ / 4000 % 740, at = pos_ % 4000;
    float x = at / 4000.f;
    if (line < 8) return pos_ * 600 / 8000 & 1 ? 2300 : 1500;
    if (line < 24) { float d = fabsf(x - .3f); return d < .025f ? 2300 : 1500; }
    if (line >= 724) return line < 734 ? (pos_ * 900 / 8000 & 1 ? 2300 : 1500) : 1500;
    x -= .3f;
    return 1500 + 800 * chart(x < 0 ? x + 1 : x, line - 24);
  }
  return 0;
}

float SimRadio::ftAudio() {   // cuatro estaciones por turno, con distinta fuerza
  static const char* const TEXT[2][4] = {{"CQ LU1ABC GF05", "PY2XYZ EA4ABC -12", "CQ DX K1ABC FN42", "CE3XYZ LU7ABC RR73"}, {"LU1ABC CX2XYZ GF15", "EA4ABC PY2XYZ R-08", "K1ABC G4XYZ IO91", "CQ ZP5ABC GG14"}};
  static const int HZ[4] = {640, 1130, 1710, 2250}, AMP[4] = {2600, 900, 420, 1500};
  bool ft4 = dec_ == DEC_FT4, jt = dec_ == DEC_JT65;
  int slot = jt ? 480000 : ft4 ? 60000 : 120000, count = jt ? 126 : ft4 ? 105 : 79;
  float sym = jt ? 8000 * 4096 / 11025.f : ft4 ? 384 : 1280, gap = jt ? 2.69165f : ft4 ? 20.8333f : 6.25f;
  if (ftPos_ >= slot) {
    ftPos_ = utc >= 0 ? utc * 8LL % slot : 0;
    ftTurn_ = utc >= 0 ? utc / (slot / 8) : ftTurn_ + 1;
    for (int i = 0; i < 4; i++) {
      if (jt) { Jt65Decoder::encode(TEXT[ftTurn_ & 1][i], ftTone_[i]); continue; }
      ftx_message_t m;
      ftx_message_init(&m);
      ftx_message_encode(&m, nullptr, TEXT[ftTurn_ & 1][i]);
      ft4 ? ft4_encode(m.payload, ftTone_[i]) : ft8_encode(m.payload, ftTone_[i]);
    }
  }
  int k = ftPos_++ - (jt ? 8000 : 4000), n = k / sym;
  if (k < 0 || n >= count) return 0;
  float v = 0;
  for (int i = 0; i < 4; i++) {
    ftPhase_[i] += 6.2831853f * (HZ[i] + ftTone_[i][n] * gap) / 8000;
    if (ftPhase_[i] > 6.2831853f) ftPhase_[i] -= 6.2831853f;
    v += sinf(ftPhase_[i]) * AMP[i];
  }
  return v;
}

int SimRadio::audio(int16_t* out, int max) {
  if (dec_ >= DEC_FT8) {
    for (int i = 0; i < max; i++) out[i] = ftAudio() + (noise() - .5f) * 2500;
    return max;
  }
  for (int i = 0; i < max; i++, pos_++) {
    float f = tone();
    phase_ += 2 * (float)M_PI * f / 8000;
    if (phase_ > 6.2831853f) phase_ -= 6.2831853f;
    out[i] = (f > 0 ? sinf(phase_) * 6000 : 0) + (noise() - .5f) * 2500;
  }
  return max;
}
