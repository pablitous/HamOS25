// Protocolo JT65, de Joe Taylor (K1JT). El armado de mensajes sigue a WSJT-X (licencia GPL 3) y la tabla de prefijos es la suya.
// La corrección Reed-Solomon usa el método de Phil Karn (KA9Q).
#include "jt65_decoder.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static constexpr float PI2 = 6.2831853f;
static constexpr char SYNC[127] = "100110001111110101000101100100011100111101101111000110101011001101010100100000011000000011010010110101010011001001000011111111";
static const char PREFIX[] =
    "1A  1S  3A  3B6 3B8 3B9 3C  3C0 3D2 3D2C3D2R3DA 3V  3W  3X  3Y  3YB 3YP 4J  4L  4S  4U1I4U1U4W  4X  5A  5B  5H  5N  5R  5T  5U  5V  "
    "5W  5X  5Z  6W  6Y  7O  7P  7Q  7X  8P  8Q  8R  9A  9G  9H  9J  9K  9L  9M2 9M6 9N  9Q  9U  9V  9X  9Y  A2  A3  A4  A5  A6  A7  A9  "
    "AP  BS7 BV  BV9 BY  C2  C3  C5  C6  C9  CE  CE0XCE0YCE0ZCE9 CM  CN  CP  CT  CT3 CU  CX  CY0 CY9 D2  D4  D6  DL  DU  E3  E4  EA  EA6 "
    "EA8 EA9 EI  EK  EL  EP  ER  ES  ET  EU  EX  EY  EZ  F   FG  FH  FJ  FK  FKC FM  FO  FOA FOC FOM FP  FR  FRG FRJ FRT FT5WFT5XFT5ZFW  "
    "FY  M   MD  MI  MJ  MM  MU  MW  H4  H40 HA  HB  HB0 HC  HC8 HH  HI  HK  HK0 HK0MHL  HM  HP  HR  HS  HV  HZ  I   IS  IS0 J2  J3  J5  "
    "J6  J7  J8  JA  JDM JDO JT  JW  JX  JY  K   KG4 KH0 KH1 KH2 KH3 KH4 KH5 KH5KKH6 KH7 KH8 KH9 KL  KP1 KP2 KP4 KP5 LA  LU  LX  LY  LZ  "
    "OA  OD  OE  OH  OH0 OJ0 OK  OM  ON  OX  OY  OZ  P2  P4  PA  PJ2 PJ7 PY  PY0FPT0SPY0TPZ  R1F R1M S0  S2  S5  S7  S9  SM  SP  ST  SU  "
    "SV  SVA SV5 SV9 T2  T30 T31 T32 T33 T5  T7  T8  T9  TA  TF  TG  TI  TI9 TJ  TK  TL  TN  TR  TT  TU  TY  TZ  UA  UA2 UA9 UK  UN  UR  "
    "V2  V3  V4  V5  V6  V7  V8  VE  VK  VK0HVK0MVK9CVK9LVK9MVK9NVK9WVK9XVP2EVP2MVP2VVP5 VP6 VP6DVP8 VP8GVP8HVP8OVP8SVP9 VQ9 VR  VU  VU4 "
    "VU7 XE  XF4 XT  XU  XW  XX9 XZ  YA  YB  YI  YJ  YK  YL  YN  YO  YS  YU  YV  YV0 Z2  Z3  ZA  ZB  ZC4 ZD7 ZD8 ZD9 ZF  ZK1NZK1SZK2 ZK3 "
    "ZL  ZL7 ZL8 ZL9 ZP  ZS  ZS8 KC4 E5  ";

static const char SUFFIX[] = "P0123456789A", LETTERS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ +-./?";
static constexpr uint32_t BASE = 262177560;               // hasta acá, distintivos comunes; más arriba, CQ, QRZ y DE

// ---------- Reed-Solomon (63, 12) sobre símbolos de 6 bits ----------

static uint8_t EXP[64], LOG[64];                          // LOG[0] = 63 quiere decir cero
static void tables() {
  if (EXP[0]) return;
  LOG[0] = 63;
  for (int i = 0, v = 1; i < 63; i++) { EXP[i] = v; LOG[v] = i; v <<= 1; if (v & 64) v ^= 0x43; }
}
static int m63(int x) { return x % 63; }

int Jt65Decoder::solve(uint8_t cw[63], const uint8_t* erased, int n) {
  constexpr int R = 51, FCR = 3, Z = 63;
  tables();
  uint8_t s[R], lambda[R + 1] = {1}, b[R + 1], t[R + 1], omega[R + 1], root[R], loc[R], reg[R + 1];
  int any = 0;
  for (int i = 0; i < R; i++) {
    int v = cw[0];
    for (int j = 1; j < 63; j++) v = v ? cw[j] ^ EXP[m63(LOG[v] + FCR + i)] : cw[j];
    any |= v;
    s[i] = LOG[v];
  }
  if (!any) return 0;
  if (n > 0) {
    lambda[1] = EXP[m63(62 - erased[0])];
    for (int i = 1; i < n; i++) {
      int u = m63(62 - erased[i]);
      for (int j = i + 1; j > 0; j--) { int k = LOG[lambda[j - 1]]; if (k != Z) lambda[j] ^= EXP[m63(u + k)]; }
    }
  }
  for (int i = 0; i <= R; i++) b[i] = LOG[lambda[i]];
  int el = n;
  for (int r = n + 1; r <= R; r++) {                      // Berlekamp-Massey
    int d = 0;
    for (int i = 0; i < r; i++) if (lambda[i] && s[r - i - 1] != Z) d ^= EXP[m63(LOG[lambda[i]] + s[r - i - 1])];
    d = LOG[d];
    if (d == Z) { memmove(b + 1, b, R); b[0] = Z; continue; }
    t[0] = lambda[0];
    for (int i = 0; i < R; i++) t[i + 1] = b[i] != Z ? lambda[i + 1] ^ EXP[m63(d + b[i])] : lambda[i + 1];
    if (2 * el <= r + n - 1) {
      el = r + n - el;
      for (int i = 0; i <= R; i++) b[i] = lambda[i] ? m63(LOG[lambda[i]] - d + 63) : Z;
    } else { memmove(b + 1, b, R); b[0] = Z; }
    memcpy(lambda, t, sizeof lambda);
  }
  int deg = 0, count = 0;
  for (int i = 0; i <= R; i++) { lambda[i] = LOG[lambda[i]]; if (lambda[i] != Z) deg = i; }
  memcpy(reg, lambda, sizeof reg);
  for (int i = 1; i <= 63 && count < deg; i++) {          // raíces del localizador
    int q = 1;
    for (int j = deg; j > 0; j--) if (reg[j] != Z) { reg[j] = m63(reg[j] + j); q ^= EXP[reg[j]]; }
    if (q) continue;
    root[count] = i;
    loc[count++] = i - 1;
  }
  if (deg != count) return -1;
  int top = 0;
  for (int i = 0; i < deg; i++) {
    int v = 0;
    for (int j = i; j >= 0; j--) if (s[i - j] != Z && lambda[j] != Z) v ^= EXP[m63(s[i - j] + lambda[j])];
    if (v) top = i;
    omega[i] = LOG[v];
  }
  for (int j = count - 1; j >= 0; j--) {                  // Forney
    int num = 0, den = 0;
    for (int i = top; i >= 0; i--) if (omega[i] != Z) num ^= EXP[m63(omega[i] + i * root[j])];
    int k = EXP[m63(root[j] * (FCR - 1) + 63)];
    for (int i = (deg < R - 1 ? deg : R - 1) & ~1; i >= 0; i -= 2) if (lambda[i + 1] != Z) den ^= EXP[m63(lambda[i + 1] + i * root[j])];
    if (!den) return -1;
    if (num) cw[loc[j]] ^= EXP[m63(LOG[num] + LOG[k] + 63 - LOG[den])];
  }
  return count;
}

static void parity(const uint8_t* data, uint8_t* p) {
  static uint8_t gen[52];
  tables();
  if (!gen[0]) {
    gen[0] = 1;
    for (int i = 0; i < 51; i++) {
      gen[i + 1] = 1;
      for (int j = i; j > 0; j--) gen[j] = gen[j] ? gen[j - 1] ^ EXP[m63(LOG[gen[j]] + 3 + i)] : gen[j - 1];
      gen[0] = EXP[m63(LOG[gen[0]] + 3 + i)];
    }
  }
  memset(p, 0, 51);
  for (int i = 0; i < 12; i++) {
    int f = data[i] ^ p[0];
    memmove(p, p + 1, 50);
    p[50] = 0;
    if (f) for (int j = 0; j < 51; j++) p[j] ^= EXP[m63(LOG[f] + LOG[gen[50 - j]])];
  }
}

// ---------- mensajes de 72 bits ----------

static int letter(char c) { const char* p = c ? strchr(LETTERS, c) : nullptr; return p ? (int)(p - LETTERS) : 36; }

static void callText(uint32_t n, char* o) {               // hasta 9 letras
  if (n >= BASE) {
    n -= BASE;
    if (n == 1) strcpy(o, "CQ");
    else if (n == 2) strcpy(o, "QRZ");
    else if (n >= 3 && n <= 1002) snprintf(o, 10, "CQ %03d", (int)(n - 3) % 1000);
    else strcpy(o, n == 267796945 - BASE ? "DE" : "?");
    return;
  }
  char c[7] = "";
  for (int i = 5; i > 2; i--) { c[i] = LETTERS[n % 27 + 10]; n /= 27; }
  c[2] = '0' + n % 10; n /= 10;
  c[1] = LETTERS[n % 36]; n /= 36;
  c[0] = LETTERS[n % 37];
  for (int i = 5; i > 0 && c[i] == ' '; i--) c[i] = 0;
  const char* p = *c == ' ' ? c + 1 : c;
  if (!strncmp(p, "3D0", 3)) snprintf(o, 10, "3DA0%s", p + 3);
  else if (*p == 'Q' && p[1] >= 'A' && p[1] <= 'Z') snprintf(o, 10, "3X%s", p + 1);
  else if (!strcmp(p, "CQ9DX")) strcpy(o, "CQ DX");
  else if (!strncmp(p, "E9", 2) && strlen(p) == 4) snprintf(o, 10, "CQ %s", p + 2);
  else strcpy(o, p);
}

static void gridText(int g, char* o, int& prefix) {       // hasta 4 letras
  prefix = 0;
  if (g >= 32400) {
    g -= 32401;
    *o = 0;
    if (g >= 1 && g <= 30) snprintf(o, 5, "-%02d", g);
    else if (g > 30 && g <= 60) snprintf(o, 5, "R-%02d", g - 30);
    else if (g > 60 && g < 64) strcpy(o, g == 61 ? "RO" : g == 62 ? "RRR" : "73");
    return;
  }
  int x = 179 - g / 180, y = g % 180;
  if (y >= 175) { int q = g / 180; prefix = 5 * (q % 90) + y - 174 + (q >= 90 ? 450 : 0); *o = 0; return; }
  if (!(y / 10) && (x / 10 == 10 || x / 10 == 11)) {      // KA y LA no son zonas: llevan el informe de señal
    int n = x % 10 * 10 + y % 10 - 50;
    snprintf(o, 5, "%s%c%02d", x / 10 == 11 ? "R" : "", n < 0 ? '-' : '+', abs(n) % 100);
    return;
  }
  snprintf(o, 5, "%c%c%d%d", 'A' + x / 10, 'A' + y / 10, x % 10, y % 10);
}

static void affix(int k, char* call) {                    // agrega el prefijo o el sufijo de la tabla
  char c[10];
  snprintf(c, sizeof c, "%s", call);
  if (k >= 1 && k <= 339) { char p[5]; snprintf(p, sizeof p, "%.4s", PREFIX + 4 * (k - 1)); for (int i = 3; i && p[i] == ' '; i--) p[i] = 0; snprintf(call, 16, "%s/%s", p, c); }
  else if (k > 400 && k <= 412) snprintf(call, 16, "%s/%c", c, SUFFIX[k - 401]);
}

void Jt65Decoder::unpack(const uint8_t* d, char* o, int n) {
  uint32_t a = (uint32_t)d[0] << 22 | d[1] << 16 | d[2] << 10 | d[3] << 4 | d[4] >> 2, b = (uint32_t)(d[4] & 3) << 26 | d[5] << 20 | d[6] << 14 | d[7] << 8 | d[8] << 2 | d[9] >> 4;
  int g = (d[9] & 15) << 12 | d[10] << 6 | d[11];
  if (g & 32768) {                                        // texto libre: 13 letras
    uint32_t c = (g & 32767) + (a & 1) * 32768 + (b & 1) * 65536;
    char t[14] = "";
    a >>= 1; b >>= 1;
    for (int i = 4; i >= 0; i--) { t[i] = LETTERS[a % 42]; a /= 42; t[5 + i] = LETTERS[b % 42]; b /= 42; }
    for (int i = 12; i >= 10; i--) { t[i] = LETTERS[c % 42]; c /= 42; }
    for (int i = 12; i >= 0 && t[i] == ' '; i--) t[i] = 0;
    snprintf(o, n, "%s", t);
    return;
  }
  char c1[16], c2[16], gr[5];
  int prefix;
  gridText(g, gr, prefix);
  callText(b, c2);
  static const struct { uint32_t from; const char* word; bool suffix; } EXTRA[] = {
      {267747660, "DE", true}, {267698375, "QRZ", true}, {267649090, "CQ", true}, {265825581, "DE", false}, {264002072, "QRZ", false}, {262178563, "CQ", false}};
  if (a >= 262178563 && a < 267796945) {                  // prefijo o sufijo que no está en la tabla
    for (auto& e : EXTRA) {
      if (a < e.from) continue;
      uint32_t k = a - e.from;
      char p[5] = "", w[16];
      int len = e.suffix ? 3 : 4, m = 0;
      for (int i = len - 1; i >= 0; i--) { p[i] = LETTERS[k % 37]; k /= 37; }
      for (int i = 0; i < len; i++) if (p[i] != ' ') p[m++] = p[i];
      p[m] = 0;
      snprintf(w, sizeof w, "%.10s/%.4s", e.suffix ? c2 : p, e.suffix ? p : c2);
      snprintf(o, n, "%s %s %s", e.word, w, gr);
      break;
    }
  } else {
    callText(a, c1);
    if (prefix) prefix > 450 ? affix(prefix - 450, c2) : affix(prefix, c1);
    snprintf(o, n, "%s %s %s", c1, c2, gr);
  }
  for (int i = strlen(o) - 1; i >= 0 && o[i] == ' '; i--) o[i] = 0;
}

static bool packCall(const char* s, uint32_t& n) {
  if (!strcmp(s, "CQ")) { n = BASE + 1; return true; }
  int len = strlen(s);
  char c[7] = "      ";
  if (len < 3 || len > 6) return false;
  if (s[2] >= '0' && s[2] <= '9') memcpy(c, s, len);
  else if (len < 6) memcpy(c + 1, s, len);
  if (c[2] < '0' || c[2] > '9') return false;
  n = letter(c[0]) * 36 + letter(c[1]);
  n = n * 10 + c[2] - '0';
  for (int i = 3; i < 6; i++) { if (c[i] != ' ' && (c[i] < 'A' || c[i] > 'Z')) return false; n = n * 27 + letter(c[i]) - 10; }
  return true;
}

void Jt65Decoder::encode(const char* text, uint8_t* tones) {
  char a[14] = "", b[14] = "", g[14] = "";
  uint32_t n1 = 0, n2 = 0, ng = 0;
  bool ok = sscanf(text, "%13s %13s %13s", a, b, g) == 3 && packCall(a, n1) && packCall(b, n2);
  if (ok && *g == '-') ng = 32401 + atoi(g + 1);
  else if (ok && !strncmp(g, "R-", 2)) ng = 32431 + atoi(g + 2);
  else if (ok && (!strcmp(g, "RRR") || !strcmp(g, "73"))) ng = *g == 'R' ? 32463 : 32464;
  else if (ok && strlen(g) == 4) ng = (179 - (g[0] - 'A') * 10 - (g[2] - '0')) * 180 + (g[1] - 'A') * 10 + g[3] - '0';
  else {
    char t[14];
    snprintf(t, sizeof t, "%-13.13s", text);
    n1 = n2 = ng = 0;
    for (int i = 0; i < 5; i++) { n1 = n1 * 42 + letter(t[i]); n2 = n2 * 42 + letter(t[5 + i]); }
    for (int i = 10; i < 13; i++) ng = ng * 42 + letter(t[i]);
    n1 = n1 * 2 + (ng >> 15 & 1);
    n2 = n2 * 2 + (ng >> 16 & 1);
    ng = (ng & 32767) + 32768;
  }
  uint8_t d[12] = {(uint8_t)(n1 >> 22 & 63), (uint8_t)(n1 >> 16 & 63), (uint8_t)(n1 >> 10 & 63), (uint8_t)(n1 >> 4 & 63), (uint8_t)((n1 & 15) << 2 | (n2 >> 26 & 3)), (uint8_t)(n2 >> 20 & 63),
                   (uint8_t)(n2 >> 14 & 63), (uint8_t)(n2 >> 8 & 63), (uint8_t)(n2 >> 2 & 63), (uint8_t)((n2 & 3) << 4 | (ng >> 12 & 15)), (uint8_t)(ng >> 6 & 63), (uint8_t)(ng & 63)};
  uint8_t cw[63], s[63];
  for (int i = 0; i < 12; i++) cw[i] = d[11 - i];
  parity(cw, cw + 12);
  for (int i = 0; i < 9; i++) for (int j = 0; j < 7; j++) { uint8_t v = cw[62 - (i * 7 + j)]; s[j * 9 + i] = v ^ v >> 1; }
  for (int i = 0, k = 0; i < 126; i++) tones[i] = SYNC[i] == '1' ? 0 : s[k++] + 2;
}

// ---------- audio ----------

bool Jt65Decoder::begin(int spacing) {
  end();
  tables();
  spacing_ = spacing;
  hist_ = (int16_t*)calloc(N, 2);
  work_ = (float*)malloc(N * 2 * sizeof(float));
  sin_ = (float*)malloc((N / 2 + 1) * sizeof(float));     // un cuarto de vuelta de N * 2
  taps_ = (float*)malloc(PH * TAPS * sizeof(float));
  cand_ = (Cand*)calloc(CANDS, sizeof(Cand));
  bool ok = true;
  for (auto& m : mem_) ok = ok && (m = (Peak*)calloc(CHUNK * SEGS * PEAKS, sizeof(Peak)));
  score_ = (int16_t*)work_;
  if (!ok || !hist_ || !work_ || !sin_ || !taps_ || !cand_) { end(); return false; }
  for (int i = 0; i <= N / 2; i++) sin_[i] = sinf(PI2 * i / (N * 2));
  for (int p = 0; p < PH; p++) {                          // filtro para pasar de 8000 a 5512,5 muestras por segundo
    float sum = 0;
    for (int i = 0; i < TAPS; i++) {
      float t = i + 1 - TAPS / 2 - (p + .5f) / PH, w = .54f + .46f * cosf(PI2 * t / (TAPS + 1));
      sum += taps_[p * TAPS + i] = fabsf(t) < 1e-4f ? PI2 * 2650 / 8000 : sinf(PI2 * 2650 / 8000 * t) / t * w;
    }
    for (int i = 0; i < TAPS; i++) taps_[p * TAPS + i] /= sum;
  }
  memset(in_, 0, sizeof in_);
  for (float& v : noise_) v = 0;
  inAt_ = fill_ = phase_ = count_ = dones_ = 0;
  at_ = -1;
  rows_ = 0;
  return true;
}

void Jt65Decoder::end() {
  for (auto& m : mem_) { free(m); m = nullptr; }
  free(hist_); free(work_); free(sin_); free(taps_); free(cand_);
  hist_ = score_ = nullptr; work_ = sin_ = taps_ = nullptr; cand_ = nullptr;
}

void Jt65Decoder::feed(const int16_t* x, int n, uint32_t ms, bool exact) {
  if (!cand_) return;
  exact_ = exact;
  at_ = exact ? ms % 60000 : -1;
  for (int i = 0; i < n; i++) {
    in_[inAt_] = in_[inAt_ + TAPS] = x[i];
    inAt_ = (inAt_ + 1) % TAPS;
    phase_ += 441;                                        // 441 / 640 = 5512,5 / 8000
    if (phase_ < 640) continue;
    phase_ -= 640;                                        // cuánto se pasó, en 1/441 de muestra
    const float *t = taps_ + phase_ * PH / 441 * TAPS, *p = in_ + inAt_;
    float v = 0;
    for (int k = 0; k < TAPS; k++) v += t[k] * p[TAPS - 1 - k];
    hist_[N / 2 + fill_] = v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v;
    if (++fill_ < N / 2) continue;
    fill_ = 0;
    now_ = ms + i / 8;
    row();
    memmove(hist_, hist_ + N / 2, N);
  }
}

// Un renglón: 2048 muestras (un símbolo) y otras tantas de relleno, para ver medios tonos.
void Jt65Decoder::row() {
  constexpr int Q = N / 2, FULL = N * 2;
  auto sine = [&](int k) { k &= FULL - 1; return k <= Q ? sin_[k] : k <= 2 * Q ? sin_[2 * Q - k] : k <= 3 * Q ? -sin_[k - 2 * Q] : -sin_[4 * Q - k]; };
  float* x = work_;
  for (int i = 0; i < N; i++) x[i] = hist_[i];
  memset(x + N, 0, N * sizeof(float));
  for (int i = 1, j = 0; i < N; i++) {
    int b = N >> 1;
    for (; j & b; b >>= 1) j ^= b;
    j ^= b;
    if (i < j) { float a = x[2 * i], c = x[2 * i + 1]; x[2 * i] = x[2 * j]; x[2 * i + 1] = x[2 * j + 1]; x[2 * j] = a; x[2 * j + 1] = c; }
  }
  for (int len = 2; len <= N; len <<= 1)
    for (int k = 0, h = len / 2, step = FULL / len; k < h; k++) {
      float c = sine(k * step + Q), s = -sine(k * step);
      for (int i = k; i < N; i += len) {
        float *a = x + 2 * i, *b = a + len, r = b[0] * c - b[1] * s, m = b[0] * s + b[1] * c;
        b[0] = a[0] - r; b[1] = a[1] - m; a[0] += r; a[1] += m;
      }
    }
  Peak* out = peaks(rows_);
  for (int s = 0; s < SEGS; s++, out += PEAKS) {
    float pw[SEG], sum = 0;
    for (int i = 0; i < SEG; i++) {
      int k = FIRST + s * SEG + i;
      float ar = x[2 * k], ai = x[2 * k + 1], br = x[2 * (N - k)], bi = -x[2 * (N - k) + 1];
      float er = ar + br, ei = ai + bi, dr = ai - bi, di = br - ar, c = sine(k + Q), sn = -sine(k);
      float re = er + dr * c - di * sn, im = ei + dr * sn + di * c;
      sum += pw[i] = re * re + im * im + 1;
    }
    float cut = sum / SEG * 3, low = 0;                   // el ruido es el promedio sin las señales
    int n = 0;
    for (float v : pw) if (v < cut) { low += v; n++; }
    low = low / n * 1.16f;
    noise_[s] = noise_[s] ? noise_[s] + (low - noise_[s]) * (low < noise_[s] ? .2f : .05f) : low;
    for (int p = 0; p < PEAKS; p++) {
      int best = 0;
      for (int i = 1; i < SEG; i++) if (pw[i] > pw[best]) best = i;
      float db = 20 * log10f(pw[best] / noise_[s]);
      out[p] = {(uint8_t)best, (uint8_t)(db < 0 ? 0 : db > 255 ? 255 : db)};
      pw[best] = 0;
    }
  }
  rows_++;
  if (rows_ >= SPAN) search();
}

// ---------- búsqueda ----------

void Jt65Decoder::search() {                              // ¿hay una señal que termina justo ahora?
  uint32_t start = rows_ - SPAN;
  memset(score_, 0, BINS * 2);
  for (int i = 0; i < 126; i++) {
    if (SYNC[i] != '1') continue;
    const Peak* p = peaks(start + 2 * i);
    for (int s = 0; s < SEGS; s++)
      for (int k = 0; k < PEAKS; k++, p++) { int v = p->level; score_[s * SEG + p->bin] += v > 40 ? 35 + v / 8 : v > 8 ? v : 0; }
  }
  for (int k = 0; k < CANDS; k++) if (cand_[k].score && !cand_[k].tries && ++cand_[k].age > 6) cand_[k].tries = 1;
  for (int f = 1; f < BINS - 1 - spacing_ * 130; f++) {
    int s = score_[f];
    if (s < 330 || s < score_[f - 1] || s <= score_[f + 1]) continue;
    int at = -1, worst = -1;
    bool skip = false;
    for (int k = 0; k < CANDS; k++) {
      Cand& c = cand_[k];
      if (c.score && abs(c.f - f) <= 2 && start - c.row < 12) { if (c.score >= s || c.tries) skip = true; at = k; break; }
      if (!c.tries && (worst < 0 || c.score < cand_[worst].score)) worst = k;
    }
    if (at < 0) at = worst;
    if (skip || at < 0 || cand_[at].score >= s) continue;
    grab(cand_[at], start, f, s);
  }
}

void Jt65Decoder::grab(Cand& c, uint32_t start, int f, int score) {
  c.f = f; c.score = score; c.row = start; c.age = c.tries = 0;
  for (int i = 0, n = 0; i < 126; i++) {
    if (SYNC[i] == '1') continue;
    const Peak* p = peaks(start + 2 * i);
    int best = 0, second = 8, tone = 0, from = f + 4 * spacing_, step = 2 * spacing_;
    for (int s = from / SEG; s <= (from + 63 * step) / SEG && s < SEGS; s++)
      for (int k = 0; k < PEAKS; k++) {
        const Peak& q = p[s * PEAKS + k];
        int d = s * SEG + q.bin - from;
        if (d < 0 || d % step || d / step > 63) continue;
        if (q.level > best) { second = best > 8 ? best : 8; best = q.level; tone = d / step; }
        else if (q.level > second) second = q.level;
      }
    c.sym[n] = tone;
    c.level[n] = best;
    c.margin[n++] = best > second ? best - second : 0;
  }
}

bool Jt65Decoder::work(FtxSink& out) {
  if (!cand_) return false;
  int k = -1;
  for (int i = 0; i < CANDS; i++) if (cand_[i].tries && (k < 0 || cand_[i].score > cand_[k].score)) k = i;
  if (k < 0) return false;
  auto shadow = [&](const auto& o) {                      // una señal fuerte deja copias falsas muy cerca
    return o.score > cand_[k].score && abs(o.f - cand_[k].f) < 16 && cand_[k].row - o.row + 24 < 48;
  };
  bool copy = false;
  for (int i = 0; i < CANDS; i++) copy |= shadow(cand_[i]);
  for (int i = 0; i < OLD && i < dones_; i++) copy |= shadow(done_[i]);
  if (copy) { cand_[k].score = cand_[k].tries = 0; return true; }
  if (attempt(cand_[k], out) || ++cand_[k].tries > 90) cand_[k].score = cand_[k].tries = 0;
  return true;
}

// Cada intento descarta otros símbolos dudosos. La primera vez, los menos seguros; después, al azar pero con preferencia por esos.
bool Jt65Decoder::attempt(Cand& c, FtxSink& out) {
  uint8_t hard[63], order[63], cw[63], erased[51];
  int sure[63];
  for (int i = 0; i < 9; i++) for (int j = 0; j < 7; j++) {   // deshace Gray y el intercalado
    int at = j * 9 + i, k = 62 - (i * 7 + j), v = c.sym[at];
    v ^= v >> 1; v ^= v >> 2; v ^= v >> 4;
    hard[k] = v;
    sure[k] = c.margin[at] * 3 + c.level[at];
    if (c.tries > 1) { seed_ = seed_ * 1664525u + 1013904223u; sure[k] += seed_ >> 26; }
  }
  for (int i = 0; i < 63; i++) { int j = i; for (; j && sure[order[j - 1]] > sure[i]; j--) order[j] = order[j - 1]; order[j] = i; }
  int n = c.tries == 1 ? 20 : 30 + c.tries % 8 * 2;
  for (int i = 0; i < n; i++) erased[i] = order[i];
  memcpy(cw, hard, 63);
  if (solve(cw, erased, n) < 0) return false;
  int same = 0, zero = 0, level = 0;
  for (int i = 0; i < 9; i++) for (int j = 0; j < 7; j++) { int k = 62 - (i * 7 + j); zero += cw[k] == cw[0]; if (cw[k] == hard[k]) { same++; level += c.level[j * 9 + i]; } }
  if (same < (level > same * 36 ? 40 : level > same * 30 ? 32 : 24) || zero == 63) return false;                // con menos coincidencias podría ser casualidad; todos iguales es una portadora

  FtxMessage m;
  char text[40];
  uint8_t d[12];
  for (int i = 0; i < 12; i++) d[i] = cw[11 - i];
  unpack(d, text, sizeof text);
  for (int i = 0; i < OLD && i < dones_; i++) if (!strncmp(done_[i].text, text, 23) && abs(done_[i].f - c.f) < 6 && c.row - done_[i].row + 40 < 80) return true;
  Done& o = done_[dones_++ % OLD];
  o.row = c.row; o.f = c.f; o.score = c.score;
  snprintf(o.text, sizeof o.text, "%.23s", text);
  snprintf(m.text, sizeof m.text, "%.35s", text);
  m.snr = level / same / 2 - 30;
  m.hz = (int16_t)((FIRST + c.f) * 1.345825f + .5f);
  int32_t begun = (int32_t)(now_ - (int32_t)((rows_ - c.row + 1) * 185.7596f));
  int32_t slot = exact_ ? (begun + 86400000 + 30000 - 1000) / 60000 * 60000 % 86400000 : -1;
  m.ms = slot;
  m.dt = exact_ ? (int16_t)(((begun - 1000 - slot + 86400000 + 30000) % 60000 - 30000) / 10) : 0;
  count_++;
  out.message(m);
  return true;
}
