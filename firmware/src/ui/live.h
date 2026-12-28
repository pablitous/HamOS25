// Pantalla en vivo por cable. Cada paquete: A5 5A, tipo, x, y, ancho, alto, dato (2 bytes cada uno), largo, contenido y CRC-16.
//   'R' dibuja un pedazo. dato 0: línea por línea; 1: columna por columna (se manda lo que ocupe menos).
//       Al empezar una línea, 0 = igual que la anterior. Si no, n < 128: siguen n puntos distintos; n >= 128: el que sigue se repite n - 126 veces.
//   'V' corre esa zona 'dato' puntos hacia abajo.   'S' la persona pidió una captura desde la radio.
#pragma once
#include <string.h>
#include "canvas.h"

struct ByteOut { virtual void write(const uint8_t* d, int n) = 0; virtual ~ByteOut() {} };

class LiveEncoder : public LiveSink {
 public:
  explicit LiveEncoder(ByteOut& o) : out_(o) {}
  void push(const Rect& r, const uint16_t* p) override {
    int a = lines(r, p, false, false), b = lines(r, p, true, false);
    head('R', r, b < a, b < a ? b : a);
    lines(r, p, b < a, true);
    tail();
  }
  void scroll(const Rect& r, int dy) override { head('V', r, dy, 0); tail(); }
  void shot() { head('S', {}, 0, 0); tail(); }
 private:
  int lines(const Rect& r, const uint16_t* p, bool cols, bool emit) {   // devuelve cuántos bytes ocupa
    int n = cols ? r.h : r.w, count = cols ? r.w : r.h, step = cols ? r.w : 1, next = cols ? 1 : r.w, size = 0;
    for (int l = 0; l < count; l++, p += next) {
      bool same = l > 0;
      for (int i = 0; same && i < n; i++) same = p[i * step] == p[i * step - next];
      if (same) { size++; if (emit) put(0); continue; }
      for (int i = 0; i < n;) {
        int k = 1;
        while (i + k < n && k < 129 && p[(i + k) * step] == p[i * step]) k++;
        if (k > 1) { size += 3; if (emit) { put(k + 126); put16(p[i * step]); } i += k; continue; }
        while (i + k < n && k < 127 && !(i + k + 1 < n && p[(i + k) * step] == p[(i + k + 1) * step])) k++;
        size += 1 + 2 * k;
        if (emit) { put(k); for (int j = 0; j < k; j++) put16(p[(i + j) * step]); }
        i += k;
      }
    }
    return size;
  }
  void head(char type, const Rect& r, int data, int len) {
    raw(0xA5); raw(0x5A);
    crc_ = 0xFFFF;
    put(type); put16(r.x); put16(r.y); put16(r.w); put16(r.h); put16(data); put16(len);
  }
  void tail() { uint16_t c = crc_; raw(c); raw(c >> 8); if (n_) out_.write(b_, n_); n_ = 0; }
  void put16(uint16_t v) { put(v); put(v >> 8); }
  void put(uint8_t c) { crc_ ^= c << 8; for (int i = 0; i < 8; i++) crc_ = crc_ & 0x8000 ? crc_ << 1 ^ 0x1021 : crc_ << 1; raw(c); }
  void raw(uint8_t c) { b_[n_++] = c; if (n_ == sizeof b_) { out_.write(b_, n_); n_ = 0; } }
  ByteOut& out_;
  uint16_t crc_ = 0;
  uint8_t b_[256];
  int n_ = 0;
};
