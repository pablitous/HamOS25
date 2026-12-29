// Lo que la interfaz necesita de la radio. La implementan el simulador y, más adelante, los chips reales.
// Regla: ninguna función puede esperar. Lo lento se pide y se consulta después.
#pragma once
#include <stdint.h>

enum Mode : uint8_t { FM, AM, LSB, USB, SYNC_L, SYNC_U, CW, MODE_COUNT };   // SYNC: AM recibida como SSB, enganchada a la portadora
extern const char* const MODE_NAMES[MODE_COUNT];
extern const char* const FILTERS[MODE_COUNT][6];   // nullptr al terminar la lista
inline bool isSsb(Mode m) { return m >= LSB; }
int filterCount(Mode m);
inline int defaultFilter(Mode m) { return m == FM ? 0 : m == AM ? 4 : m == CW ? 0 : m >= SYNC_L ? 5 : 3; }
// Narrow FM (NFM): handheld and marine voice. It is FM outside 64 to 108 MHz with the filter on AUTO; any other filter keeps wide FM.
bool narrowFm(Mode m, int32_t hz, int filter);
inline const char* modeName(Mode m, int32_t hz, int filter) { return narrowFm(m, hz, filter) ? "NFM" : MODE_NAMES[m]; }
inline int audioKHz(Mode m, int32_t hz, int filter) { return narrowFm(m, hz, filter) ? 6 : m == FM ? 15 : m == AM ? 6 : 4; }
bool modeFits(Mode m, int32_t hz);                 // si la radio puede recibir ese modo en esa frecuencia

struct Band { const char* name; Mode mode; int32_t min, max, step; bool mixer; };   // Hz
constexpr int BAND_COUNT = 37, OLD_BAND_COUNT = 36;   // new bands go at the end: saved settings use the position. OLD: up to 0.8.4
constexpr int BAND_MARINE = 34, BAND_UHF = 36;
extern Band BANDS[BAND_COUNT];                     // las que se usan: las originales con los cambios de la persona
struct BandEdit { int32_t min = 0, max = 0, step = 0; char name[6] = ""; Mode mode = FM; uint8_t used = 0; };
extern BandEdit BAND_EDITS[BAND_COUNT];            // se guarda tal cual
constexpr int32_t HZ_MIN = 149000, HZ_MAX = 470000000;
void buildBands(bool fm64, bool step9);
int32_t firstHz(int band);                         // where a band starts until it is used

struct RxConfig {   // ajustes de recepción
  bool agc = true, lna = true, stereo = true, rds = true, deemph75 = true;
  uint8_t att = 0, avc = 36, softMute = 8;
  uint16_t antCap = 0;                             // 0 = automático
  int16_t bfoCal = 0, cwPitch = 700;               // Hz
};
struct RadioStatus {
  bool ok = false, stereo = false, mixer = false, rdsTime = false;
  uint8_t rssi = 0, snr = 0, pty = 0, part = 0, fwMajor = 0, fwMinor = 0, compMajor = 0, compMinor = 0, rev = 0, hour = 0, minute = 0;   // hora UTC
  uint16_t patch = 0, antCap = 0;
  int32_t chipHz = 0, loHz = 0;                    // lo que recibe el chip y el oscilador del mezclador
  char ps[9] = "", rt[65] = "";
};
enum Decode : uint8_t { DEC_OFF, DEC_CW, DEC_RTTY, DEC_HELL, DEC_SSTV, DEC_FAX, DEC_FT8, DEC_FT4, DEC_JT65, DEC_COUNT };

struct Radio {
  virtual void tune(int32_t hz, Mode m, int filter) = 0;
  virtual void volume(int v) = 0;             // 0..63
  virtual void mute(bool on) = 0;
  virtual void config(const RxConfig& c) = 0;
  virtual void squelch(int db) = 0;           // 0 = sin squelch
  virtual uint8_t level(uint32_t now) = 0;    // medidor, 0..255
  virtual void spectrum(uint32_t now, uint8_t* out, int n) = 0;   // audio, de 0 a audioKHz()
  virtual void wave(uint32_t now, int8_t* out, int n) = 0;
  virtual void sweepAsk(int32_t hz, uint32_t now) = 0;            // pide medir un punto de la banda
  virtual bool sweepReady(uint32_t now, uint8_t& level) = 0;
  virtual void status(RadioStatus& s) = 0;
  virtual void decoding(Decode d) = 0;                            // prepara el audio para decodificar
  virtual int audio(int16_t* out, int max) = 0;                   // audio a 8000 muestras por segundo
  virtual ~Radio() {}
};
