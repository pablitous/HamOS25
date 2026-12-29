// Colores, tablas y ayudas que usan las dos mitades de la interfaz.
#pragma once
#include <stdio.h>
#include <string.h>
#include "font_data.h"
#include "ui.h"

static constexpr uint16_t WHITE = 0xFFFF, BLACK = 0, BLUE = rgb(0x1e63b0), GREY = rgb(0x262b30), DIM = rgb(0x8b979f), SOFT = rgb(0xcfd6da),
                          ORANGE = rgb(0xff8a1f), RED = rgb(0xf0403a), DARKRED = rgb(0xa8261f), GRID = rgb(0x262d33), BAR = rgb(0x1a1f23),
                          PINK = rgb(0xff7a72), METER = rgb(0x2f86ff), UNLIT = rgb(0x20262b), GREEN = rgb(0x5bd07f);
static constexpr int32_t STEPS[] = {10, 50, 100, 500, 1000, 5000, 9000, 10000, 100000};
static constexpr int STEP_N = sizeof(STEPS) / sizeof(*STEPS);
static constexpr int SPANS[4][2] = {{25, 1}, {50, 1}, {100, 2}, {250, 5}};   // kHz a cada lado, kHz por punto
static constexpr int MAX_VOL = 63, MAX_SQL = 60, PAGE = 12;
static constexpr Rect TOAST = {50, 132, 380, 52};
static const char* const KEYS[16] = {"1", "2", "3", nullptr, "4", "5", "6", nullptr, "7", "8", "9", "kHz", ".", "0", "00", "MHz"};
struct MenuItem { Text t; uint8_t go; };   // go: ajustes si es menor que G_COUNT
enum : uint8_t { GO_MEM = 50, GO_STA, GO_SCAN, GO_DEC, GO_SHOT, GO_LANG, GO_INFO, GO_BATT };
static constexpr MenuItem MENU[] = {{T_MEMORIES, GO_MEM}, {T_STATIONS, GO_STA}, {T_SCAN, GO_SCAN}, {T_DECODE, GO_DEC},
                                    {T_RECEPTION, G_RX}, {T_SOUND, G_SOUND}, {T_DISPLAY_SET, G_DISPLAY}, {T_CLOCK, G_CLOCK},
                                    {T_ALARMS, G_ALARM}, {T_BLUETOOTH, G_BT}, {T_WIFI, G_WIFI}, {T_BATTERY, GO_BATT},
                                    {T_SHOT, GO_SHOT}, {T_LANGUAGE, GO_LANG}, {T_SYSTEM, G_SYSTEM}, {T_ABOUT, GO_INFO}};
static constexpr int MENU_N = sizeof(MENU) / sizeof(*MENU);
static constexpr Text SCAN_TEXT[] = {T_SEEK_UP, T_SEEK_DOWN, T_SCAN_BAND, T_SCAN_MEM, T_SCAN_SET};
static constexpr Text INFO_TEXT[] = {T_I_DEVICE, T_I_CIRCUIT, T_I_FIRMWARE, T_I_CHIP, T_I_STATUS, T_I_RDS, T_I_NET, T_I_BANDS, T_I_BANDS, T_I_BANDS, T_I_SOLAR, T_I_CREDITS};
static constexpr int INFO_N = sizeof(INFO_TEXT) / sizeof(*INFO_TEXT), INFO_NET = 6, INFO_SOLAR = 10, INFO_ROWS = 13, SET_ROWS = 6;

inline bool before(uint32_t a, uint32_t b) { return (int32_t)(a - b) < 0; }   // aguanta la vuelta del reloj
struct Hash {
  uint32_t h = 2166136261u;
  Hash& operator()(uint32_t v) { h = (h ^ v) * 16777619u; h ^= h >> 13; return *this; }
  Hash& operator()(const char* s) { while (*s) (*this)((uint32_t)(uint8_t)*s++); return *this; }
};

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline void stepText(char* o, size_t n, int32_t hz) { hz < 1000 ? snprintf(o, n, "%d Hz", (int)hz) : hz % 1000 ? snprintf(o, n, "%d.%d kHz", (int)(hz / 1000), (int)(hz / 100 % 10)) : snprintf(o, n, "%d kHz", (int)(hz / 1000)); }


inline void listGrid(int n, int& cols, int& rows, int& h) {
  cols = n > 40 ? 10 : n <= 4 ? 2 : n > 9 ? 4 : 3;
  rows = (n + cols - 1) / cols;
  h = (Ui::H - 50) / (rows ? rows : 1);
  if (h > 84) h = 84;
}
static const char* const DEC_NAMES[DEC_COUNT] = {"", "CW", "RTTY", "Hell", "SSTV", "Fax", "FT8", "FT4", "JT65"};
