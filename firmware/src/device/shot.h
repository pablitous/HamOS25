// Captura comprimida: cada pedazo es 'T', x, y, ancho, alto y los puntos en tandas; al final 'E' y un CRC-32.
// Tanda: n < 128, siguen n + 1 puntos distintos; n >= 128, el punto que sigue se repite n - 126 veces.
#pragma once
#include <Arduino.h>
#include "../ui/canvas.h"

class ShotSink : public Sink {
 public:
  explicit ShotSink(Print& o) : out_(o) {}
  void push(const Rect& r, const uint16_t* p) override {
    put('T'); put16(r.x); put16(r.y); put16(r.w); put16(r.h);
    int n = r.w * r.h, i = 0;
    while (i < n) {
      int k = 1;
      while (i + k < n && k < 129 && p[i + k] == p[i]) k++;
      if (k >= 2) { put(k + 126); put16(p[i]); i += k; continue; }
      while (i + k < n && k < 128 && !(i + k + 1 < n && p[i + k] == p[i + k + 1])) k++;
      put(k - 1);
      for (int j = 0; j < k; j++) put16(p[i + j]);
      i += k;
    }
  }
  void end() { uint32_t c = ~crc_; put('E'); for (int i = 0; i < 4; i++) raw(c >> i * 8); flush(); }
 private:
  void put16(uint16_t v) { put(v); put(v >> 8); }
  void put(uint8_t c) {
    crc_ ^= c;
    for (int i = 0; i < 8; i++) crc_ = crc_ >> 1 ^ (0xEDB88320u & -(crc_ & 1));
    raw(c);
  }
  void raw(uint8_t c) { b_[n_++] = c; if (n_ == sizeof b_) flush(); }
  void flush() { if (n_) out_.write(b_, n_); n_ = 0; }
  Print& out_;
  uint32_t crc_ = ~0u;
  uint8_t b_[512];
  size_t n_ = 0;
};
