#include "chip_radio.h"
#include <stdlib.h>
#include <string.h>

static constexpr int CLK_LO = 0, CLK_REF = 1;            // salidas del Si5351 en esta radio
static constexpr int32_t FM_IF = 80000;                  // kHz: en VHF en FM, el chip escucha acá
static constexpr int32_t BFO_MAX = 6000;                 // cuánto se corre en SSB sin volver a sintonizar el chip
static constexpr int32_t LO_MAX = 220000000;
// The chip expects the 75 kHz deviation of a broadcast station and a handheld uses 2.5 to 5: in FM its voice is almost silent, even at full volume.
// It is received in AM, shifted to the edge of the 6 kHz filter, where changes in frequency become changes in amplitude.
// H-RADIO does the same on this radio, at 8 kHz. 9 gave the clearest voice.
static constexpr int32_t NFM_SHIFT = 9000;
static constexpr uint8_t NFM_FILTER = 5;

static bool needsMixer(Mode m, int32_t hz) { return m == FM ? hz < 64000000 || hz > 108000000 : hz > 30000000; }

uint8_t ChipRadio::toLevel(int r, Mode m) const {        // dBµV a la escala del medidor: S9 queda en 140
  int s9 = m == FM ? 44 : 34, v = r <= s9 ? 140 * (r + 14) / (s9 + 14) : 140 + (r - s9) * 115 / 60;
  if (r <= 0) v = 0;
  return v > 255 ? 255 : v;
}

int ChipRadio::waitTuned(int ms) {
  uint32_t t = bus_.now();
  while (bus_.now() - t < (uint32_t)ms) { bus_.wait(4); if (chip_.tuned()) break; }
  return bus_.now() - t;
}

void ChipRadio::silence(bool on) {
  if (silent_ == on) return;
  silent_ = on;
  chip_.property(0x4001, on ? 3 : 0);
}

bool ChipRadio::powerFor(const Want& w) {
  Power p = w.mode == FM ? P_FM : w.mode == AM ? P_AM : P_SSB;
  if (p == power_) return true;
  if (power_ != P_NONE) { chip_.property(0x4000, 0); chip_.off(); bus_.wait(10); }
  power_ = P_NONE;
  if (!(p == P_SSB ? chip_.powerSsb() : chip_.power(p == P_FM))) return false;
  power_ = p;
  chip_.property(0x4000, 0);                             // en silencio hasta que esté sintonizado
  chip_.gpo(p != P_FM, mixer_);
  silent_ = false;
  chipK_ = 0;
  bfo_ = 99999;
  return true;
}

void ChipRadio::setFilter(const Want& w) {
  static const uint8_t AM_BW[6] = {4, 3, 6, 2, 1, 0}, SSB_BW[6] = {4, 5, 0, 1, 2, 3};
  if (w.mode == FM) return chip_.property(0x1102, w.filter);
  if (w.mode == AM) return chip_.property(0x3102, 0x0100 | AM_BW[w.filter]);
  bool sync = w.mode == SYNC_L || w.mode == SYNC_U;
  uint16_t v = SSB_BW[w.filter] | (w.filter >= 3) << 4 | (sync ? 3 : 0) << 8 | 1 << 12 | (sync ? 0 : 1) << 15;
  chip_.property(0x0101, v);
}

void ChipRadio::setConfig(const Want& w) {
  const RxConfig& c = w.cfg;
  bus_.lna(c.lna);
  if (w.mode == FM) {
    chip_.property(0x1100, c.deemph75 ? 2 : 1);
    chip_.property(0x1302, c.softMute);
    static const uint16_t P[6] = {0x1800, 0x1801, 0x1804, 0x1805, 0x1808, 0x1809}, ST[6] = {49, 30, 27, 14, 20, 60}, MONO[6] = {127, 127, 127, 127, 0, 0};
    for (int i = 0; i < 6; i++) chip_.property(P[i], c.stereo ? ST[i] : MONO[i]);
    chip_.property(0x1500, 1);
    chip_.property(0x1502, c.rds ? 0xAA01 : 0);
  } else {
    chip_.property(0x3103, c.avc * 340);
    chip_.property(0x3302, c.softMute);
  }
  setAgc(w);
}

// Con el volumen en cero o en mute el AGC queda quieto: sus cambios de ganancia se oyen aunque el chip esté en silencio.
void ChipRadio::setAgc(const Want& w) {
  const RxConfig& c = w.cfg;
  bool automatic = c.agc && !c.att && !muted(w);
  chip_.agc(automatic, w.mode == FM && c.att > 26 ? 26 : c.att);
}

// En las bandas del mezclador busca dónde hay menos ruido propio para escuchar.
void ChipRadio::pickIf(const Want& w) {
  if (w.mode == FM || ifK_) return;
  int best = 999;
  ifK_ = 21400;
  for (int32_t k = 13500; k < 29500; k += 1150) {
    chip_.tune(k, 0, w.mode == AM ? 0 : 2);
    waitTuned(80);
    Si473x::Quality q;
    if (chip_.quality(q) && q.rssi < best) { best = q.rssi; ifK_ = k; }
  }
  chipK_ = 0;
}

void ChipRadio::setFrequency(const Want& w, int32_t hz, bool probe) {
  bool ssb = isSsb(w.mode), mix = needsMixer(w.mode, hz);
  uint8_t side = !ssb ? 0 : w.mode == LSB || w.mode == SYNC_L ? 1 : 2;
  if (w.mode == CW) hz -= w.cfg.cwPitch;                 // la portadora se oye con el tono elegido
  if (mix != mixer_) {
    mixer_ = mix;
    chip_.gpo(w.mode != FM, false);
    if (!mix) { bus_.lo(CLK_LO, 0); lo_ = 0; }
  }
  int32_t k, bfo = 0;
  if (mix) {
    if (w.mode != FM) pickIf(w);
    k = w.mode == FM ? FM_IF : ifK_;
    int64_t lo = llabs((int64_t)hz - (int64_t)k * 1000);
    int64_t out = lo > LO_MAX ? lo * 100 / 3 : lo * 100;   // más arriba usa la tercera armónica
    if (out != lo_) { bus_.lo(CLK_LO, out); lo_ = out; }
    chip_.gpo(w.mode != FM, true);
    pub_.loHz = lo;
  } else {
    k = w.mode == FM ? (hz + 5000) / 10000 * 10 : (hz + 500) / 1000;
    if (ssb && !probe && chipK_ && labs(hz - (long)chipK_ * 1000) <= BFO_MAX) k = chipK_;
    pub_.loHz = 0;
  }
  if (ssb) bfo = (mix ? 0 : hz - k * 1000) + w.cfg.bfoCal;
  if (k != chipK_ || probe) {
    chip_.tune(w.mode == FM ? k / 10 : k, w.cfg.antCap ? w.cfg.antCap : !mix && w.mode != FM && k > 1800 ? 1 : 0, side);
    chipK_ = k;
    waitTuned(100);   // sin esperar que termine, mediría la frecuencia anterior
  } else if (mix) bus_.wait(5);
  if (ssb && bfo != bfo_) { chip_.property(0x0100, (uint16_t)(int16_t)-bfo); bfo_ = bfo; }
  pub_.chipHz = k * 1000;
  pub_.mixer = mix;
}

void ChipRadio::measure(const Want& w) {
  Si473x::Quality q;
  if (!chip_.quality(q)) return;
  level_ = toLevel(q.rssi, w.mode);
  if (w.sql && !quiet_ && q.rssi < w.sql) quiet_ = true;
  if (!w.sql || q.rssi >= w.sql + 2) quiet_ = false;
  silence(quiet_ || muted(w));
  L l(mx_);
  pub_.rssi = q.rssi;
  pub_.snr = q.snr;
  pub_.stereo = q.stereo;
  pub_.antCap = q.antCap;
}

void ChipRadio::readRds() {
  uint16_t g[4];
  uint8_t e;
  for (int k = 0; k < 4 && chip_.rds(g, e); k++) {
    if ((e >> 4 & 3) > 1) continue;                      // segundo bloque dudoso
    int type = g[1] >> 11;
    auto ch = [](uint8_t c) { return c < 32 || c > 126 ? ' ' : (char)c; };
    L l(mx_);
    pub_.pty = g[1] >> 5 & 31;
    if (type <= 1 && !(e & 3)) {                         // nombre de la emisora, de a dos letras
      int i = g[1] & 3;
      char a = ch(g[3] >> 8), b = ch(g[3]);
      if (psNew_[i * 2] == a && psNew_[i * 2 + 1] == b) ps_[i] = true;   // vale cuando llega igual dos veces
      else memset(ps_, 0, sizeof ps_);
      psNew_[i * 2] = a;
      psNew_[i * 2 + 1] = b;
      if (ps_[0] && ps_[1] && ps_[2] && ps_[3]) memcpy(pub_.ps, psNew_, 9);
    } else if (type == 4 && !(e & 15)) {                 // texto
      int ab = g[1] >> 4 & 1, i = (g[1] & 15) * 4;
      if (ab != rtAb_) { memset(rt_, ' ', 64); rtAb_ = ab; }
      uint8_t c[4] = {(uint8_t)(g[2] >> 8), (uint8_t)g[2], (uint8_t)(g[3] >> 8), (uint8_t)g[3]};
      for (int j = 0; j < 4; j++) { if (c[j] == 13) { memset(rt_ + i + j, ' ', 64 - i - j); break; } rt_[i + j] = ch(c[j]); }
      memcpy(pub_.rt, rt_, 65);
      for (int n = 63; n >= 0 && pub_.rt[n] == ' '; n--) pub_.rt[n] = 0;
    } else if (type == 8 && !(e & 15)) {                 // fecha y hora, en UTC
      int h = (g[2] & 1) << 4 | g[3] >> 12, m = g[3] >> 6 & 63;
      if (h < 24 && m < 60) { pub_.hour = h; pub_.minute = m; pub_.rdsTime = true; }
    }
  }
}

void ChipRadio::work() {
  uint32_t now = bus_.now();
  if (!started_) {
    if (triedAt_ && now - triedAt_ < 3000) return;
    triedAt_ = now ? now : 1;
    bus_.lo(CLK_REF, 3276800);
    bus_.lo(CLK_LO, 0);
    lo_ = 0;
    bus_.wait(20);
    Si473x::Rev r;
    if (!chip_.begin(r)) { L l(mx_); pub_.ok = false; return; }
    power_ = P_FM;
    chip_.property(0x4000, 0);
    started_ = true;
    silent_ = mixer_ = false;
    chipK_ = 0;
    bfo_ = 99999;
    have_ = Want();
    have_.tunes = have_.configs = ~0u;
    have_.vol = 255;
    L l(mx_);
    pub_.ok = true;
    pub_.part = r.part; pub_.fwMajor = r.fwMajor; pub_.fwMinor = r.fwMinor; pub_.patch = r.patch; pub_.compMajor = r.compMajor; pub_.compMinor = r.compMinor; pub_.rev = r.rev;
  }
  Want w;
  int32_t ask;
  uint32_t asks, askTunes;
  { L l(mx_); w = want_; ask = askHz_; asks = asks_; askTunes = askTunes_; }
  if (narrowFm(w.mode, w.hz, w.filter)) { w.mode = AM; w.filter = NFM_FILTER; w.hz -= NFM_SHIFT; }   // AM from here on

  if (asks != served_ && w.tunes == have_.tunes) {       // un punto del barrido, en silencio
    served_ = asks;
    silence(true);
    sweeping_ = true;
    sweptAt_ = now;
    setFrequency(w, ask, true);
    Si473x::Quality q = {};
    chip_.quality(q);
    uint8_t lv = toLevel(q.rssi, w.mode);
    sweepLevel_ = lv;
    level_ = lv;
    L l(mx_);
    if (asks == asks_) sweepDone_ = true;
  } else {
    if (sweeping_ && w.tunes == have_.tunes && now - sweptAt_ < 400) return;   // esperando el próximo punto
    if (sweeping_) { sweeping_ = false; chipK_ = 0; have_.tunes = w.tunes - 1; }
    if (w.tunes != have_.tunes || w.configs != have_.configs) {
      if (askTunes != w.tunes) served_ = asks;           // un punto pedido antes de esta sintonía ya no sirve; uno posterior espera su turno
      bool fresh = w.mode != have_.mode || have_.configs == ~0u;
      Power before = power_;
      if (!powerFor(w)) { started_ = false; return; }
      fresh = fresh || before != power_;
      if (fresh || w.configs != have_.configs) setConfig(w);
      if (fresh || w.filter != have_.filter) setFilter(w);
      if (w.cfg.antCap != have_.cfg.antCap || w.mode != have_.mode) chipK_ = 0;
      if (fresh) bfo_ = 99999;
      if (w.hz != have_.hz) {
        L l(mx_);
        memset(pub_.ps, 0, sizeof pub_.ps); memset(pub_.rt, 0, sizeof pub_.rt); memset(psNew_, 0, sizeof psNew_); memset(ps_, 0, sizeof ps_);
        memset(rt_, ' ', 64);
        pub_.pty = 0;
        pub_.rdsTime = false;
        rtAb_ = -1;
      }
      setFrequency(w, w.hz, false);
      if (fresh) have_.vol = 255;
      measuredAt_ = 0;
    }
    if (w.vol != have_.vol) chip_.property(0x4000, w.vol);
    if (muted(w) != muted(have_)) setAgc(w);
    have_ = w;
    if (!measuredAt_ || now - measuredAt_ >= 100) { measuredAt_ = now ? now : 1; measure(w); }
    if (w.mode == FM && w.cfg.rds && !mixer_ && now - rdsAt_ >= 40) { rdsAt_ = now; readRds(); }
  }
  if (!chip_.alive()) { started_ = false; triedAt_ = 0; }
}
