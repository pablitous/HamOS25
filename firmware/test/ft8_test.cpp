// FT8 y FT4 con grabaciones reales (las de ft8_lib, pasadas a 8000 muestras por segundo).
// uso: ft8_test [-small] [-ft4] [-lost ms] archivo.raw ...     un archivo = un turno, enteros de 16 bits
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../src/dsp/ftx_decoder.h"

struct Out : FtxSink {
  int n = 0;
  void message(const FtxMessage& m) override { n++; printf("%6d %3d %5.2f %4d ~ %s\n", (int)(m.ms / 1000), m.snr, m.dt / 100.0, m.hz, m.text); }
};
static FtxDecoder d;
static Out o;
static uint32_t clock_ = 0;
static double worst = 0, cpu = 0;

static void play(const int16_t* p, int n, int ms) {
  for (int k = 0; k < n; k += 480) {
    d.feed(p + k, n - k < 480 ? n - k : 480, ms < 0 ? clock_ += 60 : ms + k / 8, ms >= 0);
    for (bool more = true; more;) {
      auto t = std::chrono::steady_clock::now();
      more = d.work(o);
      double e = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
      cpu += e;
      if (e > worst) worst = e;
    }
  }
}

int main(int argc, char** argv) {
  bool small = false, ft4 = false;
  int lost = -1, files = 0;
  std::vector<int16_t> all, quiet(800);
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-small")) { small = true; continue; }
    if (!strcmp(argv[i], "-ft4")) { ft4 = true; continue; }
    if (!strcmp(argv[i], "-lost")) { lost = atoi(argv[++i]); continue; }
    FILE* f = fopen(argv[i], "rb");
    if (!f) return 1;
    std::vector<int16_t> a(ft4 ? 60000 : 120000);
    if (!fread(a.data(), 2, a.size(), f)) return 1;
    fclose(f);
    files++;
    if (lost >= 0) { for (int r = 0; r < 12; r++) all.insert(all.end(), a.begin(), a.end()); continue; }
    if (!d.begin(ft4, small)) return 1;
    printf("# %s\n", argv[i]);
    int slot = d.slotMs();
    play(quiet.data(), 800, slot * 2 - 100);
    play(a.data(), a.size(), slot * 2);
    play(quiet.data(), 800, slot * 3);
  }
  if (lost >= 0) {   // sin hora: la grabación repetida, empezando en cualquier momento
    d.begin(ft4, small);
    int s = 0;
    for (size_t at = lost * 8; at + 480 <= all.size(); at += 480, s++) {
      int had = o.n;
      play(&all[at], 480, -1);
      if (!had && o.n) printf("enganchó a los %d s\n", s * 60 / 1000);
    }
  }
  if (files) printf("= %d mensajes en %d turnos, paso más largo %.2f ms, cálculo por turno %.0f ms\n", o.n, files, worst, cpu / files);
  return !o.n;
}
