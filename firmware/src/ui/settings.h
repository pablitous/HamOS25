// Ajustes: cada uno es una línea de esta tabla. La pantalla, el guardado y los límites salen solos de acá.
#pragma once
#include "lang.h"

enum Fmt : uint8_t { F_BOOL, F_INT, F_PERCENT, F_MINUTES, F_SECONDS, F_DB, F_HZ, F_UNIT, F_TZ, F_TWO, F_OPTIONS, F_ACTION };
enum Group : uint8_t { G_RX, G_SOUND, G_DISPLAY, G_CLOCK, G_SCAN, G_ALARM, G_BT, G_WIFI, G_SYSTEM, G_COUNT };
constexpr Text GROUP_NAMES[G_COUNT] = {T_RECEPTION, T_SOUND, T_DISPLAY_SET, T_CLOCK, T_SCAN, T_ALARMS, T_BLUETOOTH, T_WIFI, T_SYSTEM};

//    id           grupo      nombre        clave       forma       mín   máx  salto  inicial  opciones (primera, separadas por posición en TEXTS)
#define SETTINGS(X)                                                                       \
  X(C_AGC,       G_RX,      T_AGC,          "agc",      F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_ATT,       G_RX,      T_ATT,          "att",      F_INT,      0,    36,   1,   0, T_COUNT)            \
  X(C_LNA,       G_RX,      T_LNA,          "lna",      F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_AVC,       G_RX,      T_AVC,          "avc",      F_INT,      12,   90,   2,   36, T_COUNT)           \
  X(C_SOFT,      G_RX,      T_SOFT_MUTE,    "soft",     F_DB,       0,    32,   1,   8, T_COUNT)            \
  X(C_STEREO,    G_RX,      T_STEREO,       "stereo",   F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_RDS,       G_RX,      T_RDS,          "rds",      F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_DEEMPH,    G_RX,      T_DEEMPH,       "deemph",   F_OPTIONS,  0,    1,    1,   1, T_US50)             \
  X(C_ANTCAP,    G_RX,      T_ANT_CAP,      "antcap",   F_INT,      0,    500,  1,   0, T_COUNT)            \
  X(C_BFO,       G_RX,      T_BFO_CAL,      "bfo",      F_HZ,       -2000, 2000, 5,  0, T_COUNT)            \
  X(C_PITCH,     G_RX,      T_CW_PITCH,     "pitch",    F_HZ,       400,  1000, 50,  700, T_COUNT)          \
  X(C_FMLOW,     G_RX,      T_FM_FROM,      "fmlow",    F_OPTIONS,  0,    1,    1,   1, T_FM_LOW)           \
  X(C_REGION,    G_RX,      T_MW_STEP,      "region",   F_OPTIONS,  0,    1,    1,   0, T_MW_10)            \
  X(C_BEEP,      G_SOUND,   T_BEEP,         "beep",     F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_MUTEON,    G_SOUND,   T_MUTE_START,   "muteon",   F_BOOL,     0,    1,    1,   0, T_COUNT)            \
  X(C_SLEEP,     G_SOUND,   T_SLEEP,        "",         F_MINUTES,  0,    120,  5,   0, T_COUNT)            \
  X(C_BRIGHT,    G_DISPLAY, T_BRIGHT,       "bright",   F_PERCENT,  5,    100,  5,   80, T_COUNT)           \
  X(C_SAVER,     G_DISPLAY, T_SAVER,        "saver",    F_MINUTES,  0,    60,   1,   0, T_COUNT)            \
  X(C_PALETTE,   G_DISPLAY, T_PALETTE,      "palette",  F_OPTIONS,  0,    3,    1,   0, T_PAL_CLASSIC)      \
  X(C_DIGITS,    G_DISPLAY, T_DIGITS,       "digits",   F_OPTIONS,  0,    3,    1,   0, T_COL_WHITE)        \
  X(C_FLIP,      G_DISPLAY, T_FLIP,         "flip",     F_BOOL,     0,    1,    1,   0, T_COUNT)            \
  X(C_SPLASH,    G_DISPLAY, T_SPLASH,       "splash",   F_BOOL,     0,    1,    1,   1, T_COUNT)            \
  X(C_CLKSRC,    G_CLOCK,   T_CLK_SOURCE,   "clkman",   F_OPTIONS,  0,    1,    1,   0, T_CLK_AUTO)         \
  X(C_TZ,        G_CLOCK,   T_TIMEZONE,     "tz",       F_TZ,       -24,  28,   1,   -6, T_COUNT)           \
  X(C_HOUR,      G_CLOCK,   T_HOUR,         "",         F_TWO,      0,    23,   1,   0, T_COUNT)            \
  X(C_MINUTE,    G_CLOCK,   T_MINUTE,       "",         F_TWO,      0,    59,   1,   0, T_COUNT)            \
  X(C_THRESH,    G_SCAN,    T_THRESH,       "thresh",   F_UNIT,     1,    9,    1,   5, T_COUNT)            \
  X(C_DWELL,     G_SCAN,    T_DWELL,        "dwell",    F_SECONDS,  1,    30,   1,   5, T_COUNT)            \
  X(C_ALARM,     G_ALARM,   T_ALARM,        "alarm",    F_BOOL,     0,    1,    1,   0, T_COUNT)            \
  X(C_ALARMH,    G_ALARM,   T_HOUR,         "alarmh",   F_TWO,      0,    23,   1,   7, T_COUNT)            \
  X(C_ALARMM,    G_ALARM,   T_MINUTE,       "alarmm",   F_TWO,      0,    59,   1,   0, T_COUNT)            \
  X(C_ALARMDO,   G_ALARM,   T_ALARM_DO,     "alarmdo",  F_OPTIONS,  0,    1,    1,   0, T_DO_BEEP)          \
  X(C_BT,        G_BT,      T_BLUETOOTH,    "bt",       F_OPTIONS,  0,    2,    1,   0, T_BT_OFF)           \
  X(C_WIFI,      G_WIFI,    T_WIFI,         "wifi",     F_OPTIONS,  0,    2,    1,   0, T_WIFI_OFF)         \
  X(C_WIFINET,   G_WIFI,    T_PICK_NET,     "",         F_ACTION,   0,    0,    1,   0, T_COUNT)            \
  X(C_ENCREV,    G_SYSTEM,  T_KNOB_REV,     "encrev",   F_BOOL,     0,    1,    1,   0, T_COUNT)            \
  X(C_ENCSTEP,   G_SYSTEM,  T_KNOB_STEP,    "encstep",  F_INT,      1,    4,    1,   4, T_COUNT)            \
  X(C_TOUCH,     G_SYSTEM,  T_CALIBRATE,    "",         F_ACTION,   0,    0,    1,   0, T_COUNT)            \
  X(C_RESET,     G_SYSTEM,  T_FACTORY,      "",         F_ACTION,   0,    0,    1,   0, T_COUNT)            \
  X(C_RESTART,   G_SYSTEM,  T_RESTART,      "",         F_ACTION,   0,    0,    1,   0, T_COUNT)

enum Cfg : uint8_t {
#define X(id, g, t, k, f, a, b, s, d, o) id,
  SETTINGS(X)
#undef X
  CFG_COUNT
};
struct Setting { Group group; Text name; const char* key; Fmt fmt; int16_t min, max, step, def; Text options; };
extern const Setting SETTING[CFG_COUNT];
