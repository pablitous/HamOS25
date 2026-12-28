// Reloj con pila contra chips de mentira.
#include <cstdio>
#include <cstring>
#include <ctime>
#include "../src/device/rtc.h"
struct Chip : ChipBus {
  uint8_t addr = 0, m[64] = {}, at = 0; int size = 64;
  bool write(uint8_t a, const uint8_t* d, int n) override { if (a != addr) return false; at = d[0]; for (int i = 1; i < n; i++) m[at++ % size] = d[i]; return true; }
  bool read(uint8_t a, uint8_t* d, int n) override { if (a != addr) return false; for (int i = 0; i < n; i++) d[i] = m[at++ % size]; return true; }
  void reset(bool) override {} void lo(int, int64_t) override {} void lna(bool) override {} void wait(int) override {} uint32_t now() override { return 0; } const uint8_t* ssbPatch(int&) override { return nullptr; }
};
static int bad = 0;
static void check(bool ok, const char* w) { printf("%s %s\n", ok ? "ok " : "MAL", w); bad += !ok; }
int main() {
  { Chip c; RtcChip r(c); check(!r.begin() && !*r.name() && !r.write(1800000000), "sin chip no inventa nada"); }
  struct { uint8_t addr; const char* name; int size; } K[] = {{0x68, "DS3231", 19}, {0x68, "DS1307", 64}, {0x51, "PCF8563", 16}};
  for (auto& k : K) {
    Chip c; c.addr = k.addr; c.size = k.size;
    if (k.addr == 0x68) { c.m[3] = 1; c.m[4] = 1; c.m[5] = 1; if (k.size == 19) { c.m[0x0E] = 0x1C; c.m[0x0F] = 0x88; c.m[0x11] = 25; } else { memset(c.m + 8, 0xFF, 56); c.m[0] = 0x80; } }
    else { c.m[2] = 0x80; c.m[5] = 1; c.m[7] = 1; }
    RtcChip r(c);
    char s[90];
    snprintf(s, sizeof s, "%s: lo reconoce y avisa que no está en hora", k.name);
    check(!r.begin() && !strcmp(r.name(), k.name), s);
    int wrong = 0;
    for (uint32_t t = 1735689599; t < 4000000000u; t += 7654321) {
      r.write(t);
      time_t x = t; tm* g = gmtime(&x);
      const uint8_t* d = c.m + (k.addr == 0x51 ? 2 : 0);
      int day = d[k.addr == 0x51 ? 3 : 4], mon = d[5];
      wrong += r.begin() != t || (day >> 4) * 10 + (day & 15) != g->tm_mday || (mon >> 4) * 10 + (mon & 15) != g->tm_mon + 1 || d[k.addr == 0x51 ? 4 : 3] != g->tm_wday + (k.addr == 0x68);
    }
    snprintf(s, sizeof s, "%s: guarda y lee fechas de 2025 a 2096", k.name);
    check(!wrong, s);
    if (k.addr == 0x68) { r.write(1798383600); c.m[2] = 0x40 | 0x20 | 0x03; snprintf(s, sizeof s, "%s: entiende el modo de 12 horas", k.name); check(r.read() % 86400 / 3600 == 15, s); }
  }
  { Chip c; c.addr = 0x68; memset(c.m, 0xFF, 64); RtcChip r(c); check(!r.begin() && !*r.name(), "otro chip en la misma dirección no se confunde"); }
  printf("%d fallas\n", bad);
  return bad != 0;
}
