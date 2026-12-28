// La copia en vivo tiene que quedar igual a la pantalla. Corre la interfaz con toques al azar y rearma la imagen desde los bytes.
// uso: live_test [archivo]   guarda los bytes y la pantalla final, para probar también el lector de la web
#include "../src/ui/live.h"
#include "test_host.h"
struct Out : ByteOut { std::vector<uint8_t> v; void write(const uint8_t* d, int n) override { v.insert(v.end(), d, d + n); } };
static bool decode(const std::vector<uint8_t>& v, size_t& at, std::vector<uint16_t>& im) {
  while (at < v.size()) {
    if (v[at] != 0xA5 || v[at + 1] != 0x5A) return false;
    auto u = [&](size_t i) { return v[i] | v[i + 1] << 8; };
    size_t p = at + 2;
    char t = v[p];
    int x = u(p + 1), y = u(p + 3), w = u(p + 5), h = u(p + 7), d = u(p + 9), len = u(p + 11);
    uint16_t c = 0xFFFF;
    for (size_t i = p; i < p + 13 + len; i++) { c ^= v[i] << 8; for (int k = 0; k < 8; k++) c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1; }
    size_t q = p + 13, end = q + len;
    if (c != u(end)) return false;
    if (t == 'V') for (int r = h - 1; r >= d; r--) memcpy(&im[(y + r) * 480 + x], &im[(y + r - d) * 480 + x], w * 2);
    if (t == 'R') {
      int n = d ? h : w, count = d ? w : h, st = d ? 480 : 1, nx = d ? 1 : 480;
      for (int l = 0; l < count; l++) {
        uint16_t* o = &im[y * 480 + x + l * nx];
        if (!v[q]) { q++; for (int i = 0; i < n; i++) o[i * st] = o[i * st - nx]; continue; }
        for (int i = 0; i < n;) { int k = v[q++]; if (k < 128) for (int j = 0; j < k; j++, q += 2) o[i++ * st] = u(q); else { for (int j = 0; j < k - 126; j++) o[i++ * st] = u(q); q += 2; } }
      }
      if (q != end) return false;
    }
    at = end + 2;
  }
  return true;
}
int main(int argc, char** argv) {
  static SimRadio radio; static TestHost host; static Ui ui(radio, host); static Img lcd, full; Out o; LiveEncoder enc(o);
  std::vector<uint16_t> pc(480 * 320, 0xF81F);
  uint32_t t = 1000; size_t at = 0; int bad = 0, compared = 0;
  srand(7);
  ui.begin(t);
  auto run = [&](int ms, bool all) { for (int e = t + ms; (int)t < e; t += 16) { ui.tick(t, lcd); if (all) while (ui.live(enc)) {} else ui.live(enc); } };
  for (int s = 0; s < 1500; s++) {
    if (rand() % 3) ui.tap(rand() % 480, rand() % 320); else ui.turn(rand() % 5 - 2);
    if (s % 25 == 0) { for (int i = 0; i < 6; i++) { ui.tap(430, 20); t += 16; ui.tick(t, lcd); } }
    run(200, false);
    if (s % 5) continue;
    run(32, true);
    if (!decode(o.v, at, pc)) { puts("MAL paquete"); return 1; }
    bool same = true;
    for (int i = 0; i < 480 * 320; i++) if (pc[i] != lcd.p[i]) { if (bad++ < 4) printf("paso %d distinto en %d,%d\n", s, i % 480, i / 480); same = false; break; }
    compared++;
  }
  printf("%s en vivo: %d comparaciones, %d distintas, %zu bytes\n", bad ? "MAL" : "ok ", compared, bad, o.v.size());
  if (argc > 1) { FILE* f = fopen((std::string(argv[1]) + ".bin").c_str(), "wb"); fwrite(o.v.data(), 1, o.v.size(), f); fclose(f); f = fopen((std::string(argv[1]) + ".565").c_str(), "wb"); fwrite(pc.data(), 2, pc.size(), f); fclose(f); }
  // Cuánto ocupa la pantalla principal quieta, sin tocar nada.
  for (int i = 0; i < 6; i++) ui.tap(430, 20);
  static TestHost h2; h2.i["splash"] = 0; static Ui u2(radio, h2); u2.begin(t);
  size_t first = 0, b0; 
  { b0 = o.v.size(); u2.tick(t, lcd); while (u2.live(enc)) {} first = o.v.size() - b0; }
  b0 = o.v.size(); int fr = 0;
  for (int i = 0; i < 100; i++) { t += 60; u2.tick(t, lcd); fr++; while (u2.live(enc)) {} }
  printf("pantalla entera %zu bytes; cada cuadro %zu bytes: hasta %.1f por segundo a 46 KB/s\n", first, (o.v.size() - b0) / fr, 46000.0 * fr / (o.v.size() - b0));
  return bad;
}
