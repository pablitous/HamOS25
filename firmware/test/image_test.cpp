// Pasa las señales de prueba del simulador por los decodificadores de imagen y guarda lo que se ve.  uso: image_test carpeta
#include "../src/dsp/image_decoder.h"
#include "../src/radio/sim_radio.h"
#include <cstdio>
#include <string>
static void save(const Picture& p, const std::string& n) {
  FILE* o = fopen(n.c_str(), "wb");
  fprintf(o, "P6 %d %d 255\n", p.w, p.h);
  for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) {
    uint8_t b[3];
    if (p.color) { uint16_t k = p.get(x, y); b[0] = (k >> 11) * 255 / 31; b[1] = (k >> 5 & 63) * 255 / 63; b[2] = (k & 31) * 255 / 31; } else b[0] = b[1] = b[2] = p.gray(x, y) * 17;
    fwrite(b, 1, 3, o);
  }
  fclose(o);
}
template <class D> static void run(D& d, Picture& p, Decode k, float seconds, const std::string& n) {
  SimRadio r;
  r.decoding(k);
  d.reset();
  int16_t b[256];
  for (int i = 0; i < seconds * 8000; i += 256) { r.audio(b, 256); d.feed(b, 256); }
  save(p, n);
}
int main(int, char** v) {
  std::string dir = v[1];
  Picture p;
  int bad = 0;
  auto ok = [&](bool c, const char* t) { printf("%s %s\n", c ? "ok " : "MAL", t); bad += !c; };
  { p.begin(SstvDecoder::W, SstvDecoder::H, true); SstvDecoder d(p); run(d, p, DEC_SSTV, 39, dir + "/i_sstv.ppm"); ok(std::string(d.mode()) == "Robot 36" && d.percent() == 100 && !d.busy(), "SSTV entera"); }
  { p.begin(FaxDecoder::W, FaxDecoder::H, false); FaxDecoder d(p); run(d, p, DEC_FAX, 366, dir + "/i_fax.ppm"); ok(!d.busy() && d.ioc() == 576, "fax: arranca y termina solo");
    int edge = 0; for (int y = 20; y < 150; y++) edge += p.gray(1, y) < 5 && p.gray(12, y) > 9; ok(edge > 120, "fax: alineado al borde izquierdo"); }
  { p.begin(HellDecoder::W, HellDecoder::H, false); HellDecoder d(p); run(d, p, DEC_HELL, 36, dir + "/i_hell.ppm"); ok(d.pitch() == 1000 || d.pitch() == 950, "Hell: encuentra el tono"); }
  return bad;
}
