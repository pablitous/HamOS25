// Decodifica lo que genera sstv_make.py, con ruido, sintonía corrida y reloj desviado.  uso: sstv_test modo.hz salida.ppm corrimiento_hz ppm ruido
#include "../src/dsp/image_decoder.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int c, char** v) {
  if (c < 6) return 2;
  FILE* f = fopen(v[1], "rb");
  std::vector<float> hz;
  float t;
  while (fread(&t, 4, 1, f) == 1) hz.push_back(t);
  fclose(f);
  double off = atof(v[3]), ppm = atof(v[4]), nz = atof(v[5]), ph = 0;
  Picture p;
  p.begin(SstvDecoder::W, SstvDecoder::H, true);
  static SstvDecoder d(p);
  d.reset();
  auto gen = [&](double a, double h) { ph += 2 * M_PI * h / 8000; double n = 0; for (int i = 0; i < 6; i++) n += rand() / (double)RAND_MAX - .5; int16_t s = a * sin(ph) + n * nz; d.feed(&s, 1); };
  for (int i = 0; i < 12000; i++) gen(0, 0);
  for (double i = 0; i < hz.size(); i += 1 + ppm / 1e6) gen(5000, hz[(size_t)i] + off);
  for (int i = 0; i < 16000; i++) gen(0, 0);
  int rows = 0;
  FILE* o = fopen(v[2], "wb");
  fprintf(o, "P6 %d %d 255\n", p.w, p.h);
  for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) { uint16_t k = p.get(x, y); uint8_t b[3] = {(uint8_t)((k >> 11) * 255 / 31), (uint8_t)((k >> 5 & 63) * 255 / 63), (uint8_t)((k & 31) * 255 / 31)}; fwrite(b, 1, 3, o); }
  fclose(o);
  printf("%s, %d %%, sintonia %d Hz, sigue=%d\n", d.mode(), d.percent(), d.offset(), d.busy());
  return rows;
}
