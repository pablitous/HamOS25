// Toma el audio del chip por las patas analógicas, sin parar y sin ocupar el procesador (DMA).
#pragma once
#include <Arduino.h>
#include <esp_adc/adc_cali_scheme.h>
#include <esp_adc/adc_continuous.h>
#include "../dsp/pace.h"
#include "../radio/chip_radio.h"

class AdcAudio : public AudioTap {
 public:
  bool begin(int scopePin, int decoderPin, int battPin, int chargePin);
  void work();                                        // en una tarea propia
  void spectrum(uint8_t* out, int n, int topKHz) override;
  void wave(int8_t* out, int n) override;
  int decoder(int16_t* out, int max) override;
  int rate() const { return meter_.sure() ? (int)(meter_.rate() + .5f) : 0; }   // muestras por segundo medidas, 0 si todavía no se sabe
  int decoderLevel() const { return (int)(sqrtf(power_[tap_]) * 10); }          // décimas de paso del conversor
  // Grabación de las dos patas a la vez, para mandarla por USB: pares espectro, decodificador a 8000 por segundo.
  bool record();                                      // false si no hay memoria
  int recorded(int16_t* pairs, int max);
  int lost() const { return lost_; }
  int clipped(int ch) const { return seen_ ? (int)(clip_[ch] * 10000LL / seen_) : 0; }   // centésimas de % contra el tope
  int level(int ch) const { return (int)(sqrtf(power_[ch]) * 10); }
  void recordEnd();
  bool onScope() const { return tap_ == 0; }                                   // usa la pata del espectro
  int batteryMv() const { return mv(raw_[2]); }       // en la pata, antes del divisor
  int chargeMv() const { return mv(raw_[3]); }
 private:
  static constexpr int RATE = 32000, RING = 2048, OUT = 4096, REC = 4096;
  int mv(float r) const;
  void add(int ch, int v);
  adc_continuous_handle_t h_ = nullptr;
  adc_cali_handle_t cal_ = nullptr;
  uint8_t map_[10];
  float raw_[4] = {}, mean_[2] = {2048, 2048}, power_[2] = {};
  RateMeter meter_{RATE};
  To8000 pace_[2];
  int16_t* volatile rec_ = nullptr;
  volatile bool recOn_ = false;
  volatile uint32_t rw_ = 0, rr_ = 0;
  volatile int lost_ = 0, clip_[2] = {}, seen_ = 0;
  int16_t other_ = 0;
  volatile int tap_ = 0;
  int16_t ring_[RING], dig_[OUT];
  volatile uint32_t w_ = 0, dw_ = 0;
  uint32_t dr_ = 0;
  float re_[512], im_[512], top_ = 200;
};
