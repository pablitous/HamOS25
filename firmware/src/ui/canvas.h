// Lienzo chico en memoria: se dibuja un pedazo de pantalla y se manda entero, sin parpadeo.
#pragma once
#include <stdint.h>

struct Glyph { uint16_t cp; uint32_t off; uint8_t w, h; int8_t x, y; uint8_t adv; };
struct Font { const uint8_t* data; const Glyph* glyphs; uint16_t count; uint8_t size; };

constexpr uint16_t rgb(uint32_t c) { return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F); }
struct Rect { int16_t x, y, w, h; bool has(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
enum Align : uint8_t { LEFT, CENTER, RIGHT };

// A dónde van los pedazos ya dibujados: pantalla real, simulador o captura.
struct Sink { virtual void push(const Rect& r, const uint16_t* px) = 0; virtual ~Sink() {} };

// Copia de la pantalla en otro equipo. Además de pedazos, entiende correr una zona hacia abajo.
struct LiveSink : Sink { virtual void scroll(const Rect& r, int dy) = 0; };

class Canvas {
 public:
  static constexpr int MAX_PX = 480 * 32;
  uint16_t buf[MAX_PX];
  Rect r{};
  int overflows = 0;                 // textos que no entraron en su lugar (lo miran las pruebas)
  char lastOverflow[48] = "";

  void fill(int x, int y, int w, int h, uint16_t c);
  void round(int x, int y, int w, int h, uint16_t c);       // esquinas de 5 puntos, suavizadas
  void text(const Font& f, const char* s, int x, int yc, uint16_t c, Align a = LEFT, int maxW = 0);
  void line(int x0, int y0, int x1, int y1, uint16_t c);
  static int width(const Font& f, const char* s);
  uint16_t* row(int y) { return buf + (y - r.y) * r.w; }    // fila y de la pantalla, desde r.x
 private:
  void blend(int x, int y, uint16_t c, int a);              // a: 0..16
};
