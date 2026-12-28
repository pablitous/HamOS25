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

  bool begin(int width, int height, bool inColor) {   // color: 16 bits por punto; si no, 16 grises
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

  void set(int x, int y, uint16_t c) { memcpy(row_[y] + x * 2, &c, 2); }
  uint16_t get(int x, int y) const { uint16_t c; memcpy(&c, row_[y] + x * 2, 2); return c; }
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
  int stride() const { return color ? w * 2 : (w + 1) / 2; }
  uint8_t* row_[MAX_H] = {};
};
