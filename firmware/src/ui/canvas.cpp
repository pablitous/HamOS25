#include "canvas.h"
#include <string.h>
#include <stdlib.h>

void Canvas::fill(int x, int y, int w, int h, uint16_t c) {
  int x1 = x + w, y1 = y + h;
  if (x < r.x) x = r.x;
  if (y < r.y) y = r.y;
  if (x1 > r.x + r.w) x1 = r.x + r.w;
  if (y1 > r.y + r.h) y1 = r.y + r.h;
  for (; y < y1; y++) {
    uint16_t* p = row(y) + (x - r.x);
    for (int n = x1 - x; n > 0; n--) *p++ = c;
  }
}

void Canvas::blend(int x, int y, uint16_t c, int a) {
  if (a <= 0 || !r.has(x, y)) return;
  uint16_t& d = row(y)[x - r.x];
  if (a >= 16) { d = c; return; }
  // Mezcla los tres colores de una sola vez, con lugar para que no se pisen.
  uint32_t s = (c | (uint32_t)c << 16) & 0x07E0F81F, b = (d | (uint32_t)d << 16) & 0x07E0F81F;
  uint32_t m = ((s * a + b * (16 - a)) >> 4) & 0x07E0F81F;
  d = (uint16_t)(m | m >> 16);
}

void Canvas::round(int x, int y, int w, int h, uint16_t c) {
  static const uint8_t K[5][5] = {{0, 0, 3, 10, 15}, {0, 7, 16, 16, 16}, {3, 16, 16, 16, 16}, {10, 16, 16, 16, 16}, {15, 16, 16, 16, 16}};
  fill(x + 5, y, w - 10, h, c);
  fill(x, y + 5, 5, h - 10, c);
  fill(x + w - 5, y + 5, 5, h - 10, c);
  for (int j = 0; j < 5; j++)
    for (int i = 0; i < 5; i++) {
      int a = K[j][i];
      blend(x + i, y + j, c, a);
      blend(x + w - 1 - i, y + j, c, a);
      blend(x + i, y + h - 1 - j, c, a);
      blend(x + w - 1 - i, y + h - 1 - j, c, a);
    }
}

static uint16_t next(const char*& s) {   // UTF-8, hasta tres bytes
  uint8_t c = *s++;
  if (c < 0x80) return c;
  if (c < 0xE0) return (c & 31) << 6 | (*s++ & 63);
  uint16_t v = (c & 15) << 12 | (s[0] & 63) << 6 | (s[1] & 63);
  s += 2;
  return v;
}

static const Glyph* find(const Font& f, uint16_t cp) {
  int a = 0, b = f.count - 1;
  while (a <= b) {
    int m = (a + b) / 2;
    if (f.glyphs[m].cp == cp) return &f.glyphs[m];
    if (f.glyphs[m].cp < cp) a = m + 1; else b = m - 1;
  }
  return nullptr;
}

int Canvas::width(const Font& f, const char* s) {
  int w = 0;
  while (*s) if (const Glyph* g = find(f, next(s))) w += g->adv;
  return w;
}

void Canvas::text(const Font& f, const char* s, int x, int yc, uint16_t c, Align a, int maxW) {
  int w = a != LEFT || maxW ? width(f, s) : 0;
  if (maxW && w > maxW) { overflows++; strncpy(lastOverflow, s, sizeof lastOverflow - 1); }
  if (a == CENTER) x -= w / 2;
  if (a == RIGHT) x -= w;
  while (*s) {
    const Glyph* g = find(f, next(s));
    if (!g) { overflows++; strcpy(lastOverflow, "letra que falta"); continue; }
    int gx = x + g->x, gy = yc + g->y;
    x += g->adv;
    if (gx >= r.x + r.w || gx + g->w <= r.x || gy >= r.y + r.h || gy + g->h <= r.y) continue;
    const uint8_t* d = f.data + g->off;
    int stride = (g->w + 1) / 2;
    for (int j = 0; j < g->h; j++, d += stride)
      for (int i = 0; i < g->w; i++) {
        int v = i & 1 ? d[i / 2] & 15 : d[i / 2] >> 4;
        if (v) blend(gx + i, gy + j, c, v + (v > 7));
      }
  }
}

void Canvas::line(int x0, int y0, int x1, int y1, uint16_t c) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    blend(x0, y0, c, 16);
    blend(x0, y0 + 1, c, 16);
    if (x0 == x1 && y0 == y1) return;
    int k = 2 * e;
    if (k >= dy) { e += dy; x0 += sx; }
    if (k <= dx) { e += dx; y0 += sy; }
  }
}
