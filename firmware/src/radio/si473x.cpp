#include "si473x.h"

static constexpr uint8_t ADDR = 0x63, ANALOG = 0x05;

bool Si473x::ready(int ms) {   // espera el permiso del chip para mandar otra orden
  uint32_t t = bus_.now();
  uint8_t s;
  do {
    if (bus_.read(ADDR, &s, 1) && s & 0x80) return true;
    bus_.wait(1);
  } while (bus_.now() - t < (uint32_t)ms);
  alive_ = false;
  return false;
}
bool Si473x::send(const uint8_t* d, int n) { return ready() && bus_.write(ADDR, d, n); }

bool Si473x::begin(Rev& r) {
  bus_.reset(true);
  bus_.wait(10);
  bus_.reset(false);
  bus_.wait(10);
  alive_ = true;
  uint8_t b[9];
  if (!power(true) || !cmd({0x10}) || !ready() || !bus_.read(ADDR, b, 9)) return alive_ = false;
  r = {b[1], b[2], b[3], b[6], b[7], b[8], (uint16_t)(b[4] << 8 | b[5])};
  return true;
}

bool Si473x::power(bool fm) {
  fm_ = fm;
  uint8_t c[] = {0x01, (uint8_t)(fm ? 0 : 1), ANALOG};   // reloj externo de 32768 Hz, sin cristal propio
  return send(c, 3) && ready(600);
}

bool Si473x::powerSsb() {
  int n = 0;
  const uint8_t* p = bus_.ssbPatch(n);
  if (!p) return false;
  fm_ = false;
  uint8_t c[] = {0x01, 0x21, ANALOG};
  if (!send(c, 3)) return false;
  bus_.wait(50);
  for (int i = 0; i + 8 <= n; i += 8) if (!send(p + i, 8)) return false;
  return power(false);
}

void Si473x::tune(uint16_t f, uint16_t cap, uint8_t sideband) {
  uint8_t h = f >> 8, l = f, ch = cap >> 8, cl = cap;
  if (fm_) cmd({0x20, 0, h, l, (uint8_t)(cap > 191 ? 0 : cap)});
  else cmd({0x40, (uint8_t)(sideband << 6 | (sideband ? 1 : 0)), h, l, ch, cl});
}

bool Si473x::tuned() {
  uint8_t s = 0;
  return cmd({0x14}) && ready() && bus_.read(ADDR, &s, 1) && s & 1;
}

bool Si473x::quality(Quality& q) {
  uint8_t b[8];
  if (!cmd({(uint8_t)(fm_ ? 0x22 : 0x42), 1}) || !ready() || !bus_.read(ADDR, b, 8)) return false;
  q.antCap = fm_ ? b[7] : b[6] << 8 | b[7];
  if (!cmd({(uint8_t)(fm_ ? 0x23 : 0x43), 1}) || !ready() || !bus_.read(ADDR, b, 8)) return false;
  q.rssi = b[4];
  q.snr = b[5];
  q.stereo = fm_ && b[3] & 0x80;
  return true;
}

bool Si473x::rds(uint16_t g[4], uint8_t& e) {
  uint8_t b[13];
  if (!cmd({0x24, 1}) || !ready() || !bus_.read(ADDR, b, 13) || !(b[2] & 1) || !b[3]) return false;
  for (int i = 0; i < 4; i++) g[i] = b[4 + i * 2] << 8 | b[5 + i * 2];
  e = b[12];
  return true;
}
