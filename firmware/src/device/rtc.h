// Reloj con pila, si la radio tiene uno: de fábrica o agregado en los mismos cables I2C. Guarda la hora UTC.
#pragma once
#include <stdint.h>
#include "../radio/si473x.h"

class RtcChip {
 public:
  explicit RtcChip(ChipBus& b) : bus_(b) {}
  // Busca uno y lee la hora: segundos desde 1970, o 0 si no hay chip o nunca lo pusieron en hora.
  uint32_t begin() {
    kind_ = NONE;
    uint8_t d[7];
    if (get(DS, 0, d, 7) && looksLikeClock(d)) {        // en 0x68 también hay chips que no son relojes
      uint8_t t[2];
      kind_ = get(DS, 0x11, t, 2) && !(t[1] & 0x3F) && get(DS, 0x0E, t, 2) && !(t[1] & 0x70) ? DS3231 : DS1307;
    } else if (get(PCF, 2, d, 7)) kind_ = PCF8563;
    return read();
  }
  uint32_t read() {
    uint8_t d[7], s = 0;
    if (kind_ == NONE || !get(kind_ == PCF8563 ? PCF : DS, kind_ == PCF8563 ? 2 : 0, d, 7)) return 0;
    if (d[0] & 0x80) return 0;                           // estuvo parado
    if (kind_ == DS3231 && (!get(DS, 0x0F, &s, 1) || s & 0x80)) return 0;
    if (kind_ == PCF8563) { uint8_t day = d[3], month = d[5]; d[3] = 1; d[4] = day; d[5] = month; }
    if (!looksLikeClock(d)) return 0;
    int h = d[2] & 0x40 && kind_ != PCF8563 ? bcd(d[2] & 0x1F) % 12 + (d[2] & 0x20 ? 12 : 0) : bcd(d[2] & 0x3F);
    int y = bcd(d[6]);
    if (y < 24) return 0;                                // de fábrica arrancan en 2000
    return days(2000 + y, bcd(d[5] & 0x1F), bcd(d[4] & 0x3F)) * 86400u + h * 3600 + bcd(d[1] & 0x7F) * 60 + bcd(d[0] & 0x7F);
  }
  bool write(uint32_t t) {
    if (kind_ == NONE) return false;
    uint32_t n = t / 86400;
    int y = 1970, m = 1, len;
    while (n >= (uint32_t)(len = leap(y) ? 366 : 365)) { n -= len; y++; }
    while (n >= (uint32_t)(len = month(y, m))) { n -= len; m++; }
    uint8_t s = dec(t % 60), mi = dec(t / 60 % 60), h = dec(t / 3600 % 24), da = dec(n + 1), mo = dec(m), ye = dec(y % 100), wd = (t / 86400 + 4) % 7;
    if (kind_ == PCF8563) { uint8_t b[] = {2, s, mi, h, da, wd, mo, ye}; return bus_.write(PCF, b, sizeof b); }
    uint8_t b[] = {0, s, mi, h, (uint8_t)(wd + 1), da, mo, ye}, st[2] = {0x0F, 0};
    if (!bus_.write(DS, b, sizeof b)) return false;
    return kind_ != DS3231 || (get(DS, 0x0F, st + 1, 1) && (st[1] &= 0x7F, bus_.write(DS, st, 2)));
  }
  const char* name() const { static const char* const N[] = {"", "DS3231", "DS1307", "PCF8563"}; return N[kind_]; }

 private:
  enum Kind : uint8_t { NONE, DS3231, DS1307, PCF8563 };
  static constexpr uint8_t DS = 0x68, PCF = 0x51;
  static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
  static uint8_t dec(int v) { return v / 10 << 4 | v % 10; }
  static bool in(uint8_t v, int lo, int hi) { return (v & 15) < 10 && bcd(v) >= lo && bcd(v) <= hi; }
  static bool leap(int y) { return y % 4 == 0; }         // alcanza hasta 2099
  static int month(int y, int m) { return m == 2 ? 28 + leap(y) : 30 + (m + (m > 7)) % 2; }
  static uint32_t days(int y, int m, int d) { uint32_t n = d - 1; for (int i = 1970; i < y; i++) n += leap(i) ? 366 : 365; for (int i = 1; i < m; i++) n += month(y, i); return n; }
  static bool looksLikeClock(const uint8_t* d) {
    return in(d[0] & 0x7F, 0, 59) && in(d[1] & 0x7F, 0, 59) && (d[2] & 0x40 ? in(d[2] & 0x1F, 1, 12) : in(d[2] & 0x3F, 0, 23)) && in(d[3], 1, 7) &&
           in(d[4] & 0x3F, 1, 31) && in(d[5] & 0x1F, 1, 12) && (d[6] & 15) < 10 && d[6] >> 4 < 10;
  }
  bool get(uint8_t chip, uint8_t reg, uint8_t* d, int n) { return bus_.write(chip, &reg, 1) && bus_.read(chip, d, n); }
  ChipBus& bus_;
  Kind kind_ = NONE;
};
