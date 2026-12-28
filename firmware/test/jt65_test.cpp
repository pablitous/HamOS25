// JT65 con grabaciones reales (las de WSJT-X, pasadas a 8000 muestras por segundo), y sus mensajes y su corrección de errores.
// uso: jt65_test [-b] [archivo.raw ...]     -b: JT65B
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../src/dsp/jt65_decoder.h"

struct Out : FtxSink {
  int n = 0;
  void message(const FtxMessage& m) override { n++; printf("%6d %3d %5.2f %4d # %s\n", (int)(m.ms / 1000), m.snr, m.dt / 100.0, m.hz, m.text); }
};
int main(int argc, char** argv) {
  int bad = 0, spacing = 1;
  uint8_t t[126], cw[63], er[51];
  srand(1);
  for (int k = 0; k < 3000; k++) {   // borra e símbolos y equivoca otros: tiene que recuperar siempre
    uint8_t good[63] = {};
    Jt65Decoder::encode(k & 1 ? "CQ LU1ABC GF05" : "HOLA MUNDO 73", t);
    static const char S[] = "100110001111110101000101100100011100111101101111000110101011001101010100100000011000000011010010110101010011001001000011111111";
    int n = 0; uint8_t s[63];
    for (int i = 0; i < 126; i++) if (S[i] == '0') { int v = t[i] - 2; v ^= v >> 1; v ^= v >> 2; v ^= v >> 4; s[n++] = v; }
    for (int i = 0; i < 9; i++) for (int j = 0; j < 7; j++) good[62 - (i * 7 + j)] = s[j * 9 + i];
    memcpy(cw, good, 63);
    int e = rand() % 52, w = rand() % ((51 - e) / 2 + 1), order[63];
    for (int i = 0; i < 63; i++) order[i] = i;
    for (int i = 62; i; i--) std::swap(order[i], order[rand() % (i + 1)]);
    for (int i = 0; i < e; i++) { er[i] = order[i]; cw[order[i]] = rand() & 63; }
    for (int i = e; i < e + w; i++) cw[order[i]] ^= 1 + rand() % 63;
    if (Jt65Decoder::solve(cw, er, e) < 0 || memcmp(cw, good, 63)) bad++;
    if (k < 2) { uint8_t d[12]; char o[40]; for (int i = 0; i < 12; i++) d[i] = cw[11 - i]; Jt65Decoder::unpack(d, o, sizeof o); bad += strcmp(o, k & 1 ? "CQ LU1ABC GF05" : "HOLA MUNDO 73") != 0; }
  }
  printf("%s corrección de errores, %d fallas\n", bad ? "MAL" : "ok ", bad);
  Out o;
  double worst = 0;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-b")) { spacing = 2; continue; }
    FILE* f = fopen(argv[i], "rb");
    if (!f) return 1;
    std::vector<int16_t> a(480000);
    if (!fread(a.data(), 2, a.size(), f)) return 1;
    fclose(f);
    a.resize(480000 + 32000);
    static Jt65Decoder d;
    if (!d.begin(spacing)) return 1;
    printf("# %s\n", argv[i]);
    auto t0 = std::chrono::steady_clock::now();
    for (size_t k = 0; k < a.size(); k += 480) {
      d.feed(&a[k], a.size() - k < 480 ? a.size() - k : 480, k / 8, true);
      for (bool more = true; more;) { auto t = std::chrono::steady_clock::now(); more = d.work(o); double e = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); if (e > worst) worst = e; }
    }
    printf("= %d mensajes, %.0f ms, paso más largo %.2f ms\n", d.decoded(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), worst);
  }
  return bad != 0;
}
