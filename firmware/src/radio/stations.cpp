#include "stations.h"
#define K *1000
const Station STATIONS[STATION_COUNT] = {
    {"WWV 2.5", 2500 K, AM},      {"WWV 5", 5000 K, AM},        {"WWV 10", 10000 K, AM},      {"WWV 15", 15000 K, AM},
    {"WWV 20", 20000 K, AM},      {"CHU 3.3", 3330 K, USB},     {"CHU 7.8", 7850 K, USB},     {"CHU 14.6", 14670 K, USB},
    {"FT8 80M", 3573 K, USB},     {"FT8 40M", 7074 K, USB},     {"FT8 30M", 10136 K, USB},    {"FT8 20M", 14074 K, USB},
    {"FT8 17M", 18100 K, USB},    {"FT8 15M", 21074 K, USB},    {"FT8 12M", 24915 K, USB},    {"FT8 10M", 28074 K, USB},
    {"WSPR 40M", 7038600, USB},   {"WSPR 20M", 14095600, USB},  {"PSK 20M", 14070 K, USB},    {"SSTV 20M", 14230 K, USB},
    {"SSTV 40M", 7171 K, LSB},    {"BEACON 20", 14100 K, CW},   {"BEACON 17", 18110 K, CW},   {"BEACON 15", 21150 K, CW},
    {"BEACON 12", 24930 K, CW},   {"BEACON 10", 28200 K, CW},   {"LRA36", 15476 K, USB},      {"CB 9", 27065 K, AM},
    {"CB 19", 27185 K, AM},       {"MAR 2182", 2182 K, USB},    {"MAR 4125", 4125 K, USB},    {"MAR 6215", 6215 K, USB},
    {"MAR 8291", 8291 K, USB},    {"MAR 12290", 12290 K, USB},  {"MAR 16420", 16420 K, USB},  {"AIR 121.5", 121500 K, AM},
    {"VOLMET 6", 6604 K, USB},    {"VOLMET 10", 10051 K, USB},  {"VOLMET 13", 13270 K, USB},  {"6M USB", 50110 K, USB},
    {"6M FT8", 50313 K, USB},     {"2M 144.39", 144390 K, FM},  {"ISS 145.8", 145800 K, FM},  {"APT 137.1", 137100 K, FM},
    {"MAR CH16", 156800 K, FM},   {"MAR CH6", 156300 K, FM},    {"AIS 1", 161975 K, FM},      {"AIS 2", 162025 K, FM}};
