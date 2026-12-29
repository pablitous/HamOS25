// La radio de verdad: Si4732, Si5351 y mezclador. La interfaz deja pedidos y sigue; work() los cumple en el otro núcleo.
#pragma once
#include <mutex>
#include "radio.h"
#include "si473x.h"

struct AudioTap {   // audio tomado por las patas analógicas
  virtual void spectrum(uint8_t* out, int n, int topKHz) = 0;
  virtual void wave(int8_t* out, int n) = 0;
  virtual int decoder(int16_t* out, int max) = 0;
  virtual ~AudioTap() {}
};

class ChipRadio : public Radio {
 public:
  ChipRadio(ChipBus& b, AudioTap& a) : bus_(b), chip_(b), audio_(a) {}
  void work();                                          // una vuelta del trabajo lento

  void tune(int32_t hz, Mode m, int filter) override { L l(mx_); want_.hz = hz; want_.mode = m; want_.filter = filter; want_.tunes++; }
  void volume(int v) override { L l(mx_); want_.vol = v; }
  void mute(bool on) override { L l(mx_); want_.mute = on; }
  void config(const RxConfig& c) override { L l(mx_); want_.cfg = c; want_.configs++; }
  void squelch(int db) override { L l(mx_); want_.sql = db; }
  uint8_t level(uint32_t) override { return level_; }
  void spectrum(uint32_t, uint8_t* o, int n) override { audio_.spectrum(o, n, audioKHz(want_.mode, want_.hz, want_.filter)); }
  void wave(uint32_t, int8_t* o, int n) override { audio_.wave(o, n); }
  void sweepAsk(int32_t hz, uint32_t) override { L l(mx_); askHz_ = hz; askTunes_ = want_.tunes; asks_++; sweepDone_ = false; }
  bool sweepReady(uint32_t, uint8_t& l) override { if (!sweepDone_) return false; l = sweepLevel_; return true; }
  void status(RadioStatus& s) override { L l(mx_); s = pub_; }
  void decoding(Decode d) override { L l(mx_); want_.dec = d; }
  int audio(int16_t* o, int max) override { return audio_.decoder(o, max); }

 private:
  typedef std::lock_guard<std::mutex> L;
  enum Power : uint8_t { P_NONE, P_FM, P_AM, P_SSB };
  struct Want { int32_t hz = 7000000; Mode mode = LSB; uint8_t filter = 3, vol = 30, sql = 0; bool mute = false; Decode dec = DEC_OFF; RxConfig cfg; uint32_t tunes = 0, configs = 0; };
  bool powerFor(const Want& w);
  void setFilter(const Want& w);
  void setConfig(const Want& w);
  void setAgc(const Want& w);
  static bool muted(const Want& w) { return w.mute || !w.vol; }
  void setFrequency(const Want& w, int32_t hz, bool probe);
  void pickIf(const Want& w);
  void silence(bool on);
  void measure(const Want& w);
  void readRds();
  uint8_t toLevel(int rssi, Mode m) const;
  int waitTuned(int ms);

  ChipBus& bus_;
  Si473x chip_;
  AudioTap& audio_;
  std::mutex mx_;
  Want want_, have_;                                    // lo pedido y lo que ya tiene el chip
  RadioStatus pub_;
  Power power_ = P_NONE;
  bool started_ = false, silent_ = false, quiet_ = false, mixer_ = false, sweeping_ = false, ps_[4] = {};
  volatile bool sweepDone_ = false;
  volatile uint8_t level_ = 0, sweepLevel_ = 0;
  int32_t askHz_ = 0, chipK_ = 0, bfo_ = 99999, ifK_ = 0;
  int64_t lo_ = 0;
  uint32_t asks_ = 0, askTunes_ = 0, served_ = 0, sweptAt_ = 0, triedAt_ = 0, measuredAt_ = 0, rdsAt_ = 0;
  char psNew_[9] = "", rt_[65] = "";
  int rtAb_ = -1;
};
