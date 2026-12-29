#include "radio.h"

const char* const MODE_NAMES[MODE_COUNT] = {"FM", "AM", "LSB", "USB", "SYL", "SYU", "CW"};
#define SSB_FILTERS {"0.5k", "1.0k", "1.2k", "2.2k", "3.0k", "4.0k"}
const char* const FILTERS[MODE_COUNT][6] = {{"AUTO", "110k", "84k", "60k", "40k", nullptr},
                                            {"1.0k", "2.0k", "2.5k", "3.0k", "4.0k", "6.0k"},
                                            SSB_FILTERS, SSB_FILTERS, SSB_FILTERS, SSB_FILTERS, SSB_FILTERS};
int filterCount(Mode m) { return m == FM ? 5 : 6; }
bool modeFits(Mode m, int32_t hz) {   // de 64 a 108 MHz el chip recibe directo y solo en FM
  bool fmRange = hz >= 64000000 && hz <= 108000000;
  return m == FM ? hz > 30000000 : !fmRange;
}
bool narrowFm(Mode m, int32_t hz, int filter) {
  return m == FM && !filter && (hz < 64000000 || hz > 108000000) && hz / 1000000 != 137;   // satellites at 137 MHz are wider
}

#define K *1000
static const Band ORIGINAL[BAND_COUNT] = {
    {"FM", FM, 87900 K, 107900 K, 100 K, false},   {"LW", AM, 153 K, 279 K, 9 K, false},
    {"MW", AM, 530 K, 1700 K, 10 K, false},        {"NDB", AM, 280 K, 470 K, 1 K, false},
    {"630M", LSB, 472 K, 479 K, 1 K, false},       {"160M", LSB, 1800 K, 2000 K, 1 K, false},
    {"120M", AM, 2300 K, 2495 K, 5 K, false},      {"90M", AM, 3200 K, 3400 K, 5 K, false},
    {"80M", LSB, 3500 K, 4000 K, 1 K, false},      {"75M", AM, 3900 K, 4000 K, 5 K, false},
    {"60M", AM, 4750 K, 5060 K, 5 K, false},       {"60M", USB, 5250 K, 5450 K, 1 K, false},
    {"49M", AM, 5900 K, 6200 K, 5 K, false},       {"40M", LSB, 7000 K, 7300 K, 1 K, false},
    {"41M", AM, 7200 K, 7600 K, 5 K, false},       {"31M", AM, 9400 K, 9900 K, 5 K, false},
    {"30M", USB, 10100 K, 10150 K, 1 K, false},    {"25M", AM, 11600 K, 12200 K, 5 K, false},
    {"22M", AM, 13570 K, 13870 K, 5 K, false},     {"20M", USB, 14000 K, 14350 K, 1 K, false},
    {"19M", AM, 15100 K, 15800 K, 5 K, false},     {"16M", AM, 17480 K, 17900 K, 5 K, false},
    {"17M", USB, 18068 K, 18168 K, 1 K, false},    {"15M", AM, 18900 K, 19020 K, 5 K, false},
    {"15M", USB, 21000 K, 21450 K, 1 K, false},    {"13M", AM, 21450 K, 21850 K, 5 K, false},
    {"12M", USB, 24890 K, 24990 K, 1 K, false},    {"11M", AM, 25600 K, 26100 K, 5 K, false},
    {"CB", AM, 26105 K, 27985 K, 10 K, false},     {"10M", USB, 28000 K, 29700 K, 1 K, false},
    {"HF", AM, 149 K, 30000 K, 5 K, false},        {"6M", USB, 50000 K, 54000 K, 1 K, true},
    {"AIR", AM, 118000 K, 137000 K, 25 K, true},   {"2M", FM, 144000 K, 148000 K, 12500, true},
    {"MAR", FM, 156000 K, 174000 K, 25 K, true},   {"VHF", AM, 30000 K, 280000 K, 25 K, true},
    {"UHF", FM, 400000 K, 470000 K, 12500, true}};

Band BANDS[BAND_COUNT];
BandEdit BAND_EDITS[BAND_COUNT];

void buildBands(bool fm64, bool step9) {
  for (int i = 0; i < BAND_COUNT; i++) {
    Band& b = BANDS[i] = ORIGINAL[i];
    if (i == 0 && fm64) b.min = 64000000;
    if (i == 2 && step9) { b.min = 531000; b.max = 1701000; b.step = 9000; }
    BandEdit& e = BAND_EDITS[i];
    e.name[sizeof e.name - 1] = 0;
    bool ok = e.used == 1 && *e.name && e.mode < MODE_COUNT && e.step > 0 && e.min >= HZ_MIN && e.max <= HZ_MAX && e.min < e.max;
    if (!ok) { e = BandEdit(); continue; }
    b.name = e.name; b.mode = e.mode; b.min = e.min; b.max = e.max; b.step = e.step;
  }
}

int32_t firstHz(int i) {
  const Band& b = BANDS[i];
  int32_t hz = i == BAND_MARINE ? 156800000 : i == BAND_UHF ? 435000000 : 0;   // marine channel 16; middle of 70 cm
  return hz >= b.min && hz <= b.max ? hz : b.min + (int32_t)((b.max - b.min) * 0.4f / b.step + 0.5f) * b.step;
}
