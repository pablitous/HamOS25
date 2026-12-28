// Un conversor que entrega otra cantidad de muestras que la pedida: con la corrección, FT8 tiene que decodificar igual.
// uso: pace_test archivo.raw     una grabación de FT8 a 8000 muestras por segundo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../src/dsp/ftx_decoder.h"
#include "../src/dsp/pace.h"
struct Out : FtxSink { int n = 0; void message(const FtxMessage&) override { n++; } };
static int play(const std::vector<int16_t>& a, float real, bool fix) {
  RateMeter m(32000);
  To8000 r;
  static FtxDecoder d;
  Out o;
  d.begin(false, false);
  std::vector<int16_t> out;
  int64_t us = 1;
  uint32_t ms = 0;
  // dos vueltas: en la primera mide, en la segunda decodifica
  for (int turn = 0; turn < 3; turn++)
    for (double t = 0; t < a.size() / 8000.0; ) {
      for (int i = 0; i < 128; i++, t += 1 / real) {
        double p = t * 8000; size_t k = (size_t)p; float f = p - k, v = k + 1 < a.size() ? a[k] * (1 - f) + a[k + 1] * f : 0, y;
        if (r.add(v, fix ? m.rate() : 32000, y)) out.push_back((int16_t)y);
      }
      us += (int64_t)(128e6 / real) + rand() % 400 - 200;
      m.add(128, us);
      uint32_t now = us / 1000;
      // la pantalla saca lo que corresponde al tiempo que pasó, como en la radio
      while (now - ms >= 60) {
        size_t want = 480 < out.size() ? 480 : out.size();
        if (want) d.feed(out.data(), want, 86400000 / 2 + ms, true);
        out.erase(out.begin(), out.begin() + want);
        if (out.size() > 3840) out.erase(out.begin(), out.end() - 1024);
        ms += 60;
        while (d.work(o)) {}
      }
    }
  printf("   entrega %5.0f, %s: mide %7.1f, %d mensajes\n", real, fix ? "corregido " : "sin corregir", m.rate(), o.n);
  return o.n;
}
int main(int c, char** v) {
  FILE* f = c > 1 ? fopen(v[1], "rb") : nullptr;
  if (!f) return 2;
  std::vector<int16_t> a(120000);
  if (!fread(a.data(), 2, a.size(), f)) return 2;
  fclose(f);
  int good = play(a, 32000, false), bad = 0;
  for (float r : {25600.f, 26112.f, 30000.f, 31800.f, 32000.f, 32300.f, 35200.f, 39000.f}) { play(a, r, false); bad += play(a, r, true) < good * 0.8f; }
  printf("%s FT8 con el conversor corrido\n", bad ? "MAL" : "ok ");
  return bad != 0;
}
