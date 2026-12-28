// Manejo directo del Si4732/Si4735 según la guía AN332 de Silicon Labs. Nunca se cuelga: toda espera tiene límite.
#pragma once
#include <stdint.h>
#include <initializer_list>

struct ChipBus {   // lo que hace falta del equipo; en las pruebas lo reemplaza un chip de mentira
  virtual bool write(uint8_t addr, const uint8_t* d, int n) = 0;
  virtual bool read(uint8_t addr, uint8_t* d, int n) = 0;
  virtual void reset(bool active) = 0;                  // pata RESET del chip
  virtual void lo(int out, int64_t centiHz) = 0;        // salida del Si5351, 0 = apagada
  virtual void lna(bool on) = 0;
  virtual void wait(int ms) = 0;
  virtual uint32_t now() = 0;
  virtual const uint8_t* ssbPatch(int& size) = 0;       // nullptr si esta versión no lo trae
  virtual ~ChipBus() {}
};

class Si473x {
 public:
  explicit Si473x(ChipBus& b) : bus_(b) {}
  struct Rev { uint8_t part, fwMajor, fwMinor, compMajor, compMinor, rev; uint16_t patch; };
  struct Quality { uint8_t rssi, snr; bool stereo; uint16_t antCap; };
  bool begin(Rev& r);                                   // reset y lectura de la versión
  bool power(bool fm);                                  // arranca en FM o AM
  bool powerSsb();                                      // arranca en AM con el parche de SSB cargado
  void off() { cmd({0x11}); }
  void property(uint16_t p, uint16_t v) { cmd({0x12, 0, (uint8_t)(p >> 8), (uint8_t)p, (uint8_t)(v >> 8), (uint8_t)v}); }
  void gpo(bool one, bool two) { cmd({0x80, 0x06}); cmd({0x81, (uint8_t)(one << 1 | two << 2)}); }
  void tune(uint16_t f, uint16_t cap, uint8_t sideband);   // FM: 10 kHz, AM y SSB: 1 kHz. Banda lateral: 0, 1 = LSB, 2 = USB
  bool tuned();                                         // terminó de sintonizar
  bool quality(Quality& q);
  void agc(bool automatic, uint8_t index) { cmd({(uint8_t)(fm_ ? 0x28 : 0x48), (uint8_t)!automatic, index}); }
  bool rds(uint16_t block[4], uint8_t& errors);         // un grupo, si hay
  bool alive() const { return alive_; }
 private:
  bool cmd(std::initializer_list<uint8_t> l) { return send(l.begin(), (int)l.size()); }
  bool send(const uint8_t* d, int n);
  bool ready(int ms = 150);
  ChipBus& bus_;
  bool fm_ = true, alive_ = false;
};
