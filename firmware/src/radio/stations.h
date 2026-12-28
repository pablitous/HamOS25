// Frecuencias útiles para tener a mano. No son horarios: algunas emiten solo parte del día.
#pragma once
#include "radio.h"
struct Station { const char* name; int32_t hz; Mode mode; };
constexpr int STATION_COUNT = 48;
extern const Station STATIONS[STATION_COUNT];
