// Imagen decodificada, guardada fila por fila: en la radio no hay un bloque de memoria tan grande entero.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

class Picture {
 public:
  static constexpr int MAX_H = 216, STRIP = 24, STRIPS = MAX_H / STRIP;
  bool color = false;
  bool blank = true;                       // todavía no se dibujó nada
  int w = 0, h = 0;
  uint16_t version[STRIPS] = {};           // sube cuando cambia algo de esa franja
  ~Picture() { release(); }

  // En color, cada 4 puntos ocupan 5 bytes: 6 bits de brillo para cada uno y el tinte compartido, como la televisión.
  // Con 16 bits por punto la imagen dejaba a la radio sin memoria para nada más. Sin color, 16 grises.
  bool begin(int width, int height, bool inColor) {
    release();
    w = width; h = height; color = inColor;
    for (int y = 0; y < h; y++) if (!(row_[y] = (uint8_t*)calloc(1, stride()))) { release(); return false; }
    touchAll();
    return true;
  }
  void release() { for (auto& r : row_) { free(r); r = nullptr; } w = h = 0; blank = true; touchAll(); }
  void clear() { for (int y = 0; y < h; y++) memset(row_[y], 0, stride()); blank = true; touchAll(); }
  void touch(int y) { blank = false; version[y / STRIP]++; }
  void touchAll() { for (auto& v : version) v++; }

  void setRow(int y, const uint8_t rgb[][3], bool mix) {   // mix: promedia con lo que había
    for (int x = 0; x + 3 < w; x += 4) {
      uint8_t* p = row_[y] + x / 4 * 5;
      uint32_t was = p[0] << 16 | p[1] << 8 | p[2], now = 0;
      int r = 0, g = 0, b = 0;
      for (int k = 0; k < 4; k++) {
        const uint8_t* c = rgb[x + k];
        r += c[0]; g += c[1]; b += c[2];
        int v = (77 * c[0] + 150 * c[1] + 29 * c[2] + 512) >> 10;
        if (v > 63) v = 63;
        if (mix) v = (v + (was >> (18 - 6 * k) & 63) + 1) / 2;
        now = now << 6 | v;
      }
      int cb = (-43 * r - 85 * g + 128 * b) / 1024 + 128, cr = (128 * r - 107 * g - 21 * b) / 1024 + 128;
      if (mix) { cb = (cb + p[3] + 1) / 2; cr = (cr + p[4] + 1) / 2; }
      p[0] = now >> 16; p[1] = now >> 8; p[2] = now;
      p[3] = clip(cb); p[4] = clip(cr);
    }
  }
  uint16_t get(int x, int y) const {       // color de 16 bits
    if (blank) return 0;
    const uint8_t* p = row_[y] + x / 4 * 5;
    int l = ((p[0] << 16 | p[1] << 8 | p[2]) >> (18 - 6 * (x % 4)) & 63) * 255 / 63, cb = p[3] - 128, cr = p[4] - 128;
    return (clip(l + 359 * cr / 256) >> 3) << 11 | (clip(l - (88 * cb + 183 * cr) / 256) >> 2) << 5 | clip(l + 454 * cb / 256) >> 3;
  }
  void setGray(int x, int y, int v) { uint8_t& b = row_[y][x / 2]; b = x & 1 ? (b & 0xF0) | v : (b & 15) | v << 4; }
  int gray(int x, int y) const { uint8_t b = row_[y][x / 2]; return x & 1 ? b & 15 : b >> 4; }
  void scroll(int n) {                     // sube n filas y deja libres las de abajo
    while (n--) { uint8_t* first = row_[0]; memmove(row_, row_ + 1, sizeof(row_[0]) * (h - 1)); row_[h - 1] = first; memset(first, 0, stride()); }
    touchAll();
  }
  void rotateLeft(int n) {                 // corre la imagen de costado (grises)
    uint8_t t[256];
    for (int y = 0; y < h; y++) {
      memcpy(t, row_[y], stride());
      for (int x = 0; x < w; x++) { int s = (x + n) % w; setGray(x, y, s & 1 ? t[s / 2] & 15 : t[s / 2] >> 4); }
    }
    touchAll();
  }
 private:
  static int clip(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
  int stride() const { return color ? (w + 3) / 4 * 5 : (w + 1) / 2; }
  uint8_t* row_[MAX_H] = {};
};
