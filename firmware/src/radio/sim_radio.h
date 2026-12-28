// Radio de mentira: inventa señales. La usan el simulador y la prueba de pantalla en el equipo real.
#pragma once
#include "radio.h"

class SimRadio : public Radio {
 public:
  void tune(int32_t hz, Mode m, int filter) override { hz_ = hz; mode_ = m; filter_ = filter; }
  void volume(int) override {}
  void mute(bool) override {}
  void config(const RxConfig& c) override { cfg_ = c; }
  void squelch(int db) override { sql_ = db; }
  uint8_t level(uint32_t now) override;
  void spectrum(uint32_t now, uint8_t* out, int n) override;
  void wave(uint32_t now, int8_t* out, int n) override;
  void sweepAsk(int32_t hz, uint32_t now) override { askHz_ = hz; askAt_ = now; }
  bool sweepReady(uint32_t now, uint8_t& level) override;
  void status(RadioStatus& s) override;
  void decoding(Decode d) override { dec_ = d; pos_ = 0; ftPos_ = 1 << 30; }
  int audio(int16_t* out, int max) override;
  int32_t utc = -1;                      // milisegundos del día, para los turnos de FT8; -1 si no se sabe
 private:
  float tone();
  float signal(int32_t hz, uint32_t now);
  float noise();
  int32_t hz_ = 0, askHz_ = 0;
  uint32_t askAt_ = 0, seed_ = 1;
  float s_ = 0, phase_ = 0;
  RxConfig cfg_;
  float ftAudio();
  uint8_t ftTone_[4][126];
  float ftPhase_[4] = {};
  int ftPos_ = 1 << 30, ftTurn_ = 0;
  Decode dec_ = DEC_OFF;
  uint32_t pos_ = 0;
  Mode mode_ = LSB;
  int filter_ = 3, sql_ = 0;
};
