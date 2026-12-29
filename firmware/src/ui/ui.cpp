#include "ui.h"
#include <math.h>
#include <algorithm>
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../radio/stations.h"
#include "common.h"

#define X(id, g, t, k, f, a, b, s, d, o) {g, t, k, f, a, b, s, d, o},
const Setting SETTING[CFG_COUNT] = {SETTINGS(X)};
#undef X

// ---------- estado ----------

void Ui::palette() {
  static const int ST[4][5][4] = {{{0, 0, 0, 40}, {77, 0, 40, 190}, {140, 20, 190, 230}, {191, 240, 240, 40}, {255, 255, 70, 20}},
                                  {{0, 0, 0, 0}, {77, 90, 0, 20}, {140, 210, 50, 0}, {191, 250, 170, 20}, {255, 255, 255, 220}},
                                  {{0, 0, 0, 0}, {77, 50, 54, 58}, {140, 120, 126, 132}, {191, 190, 196, 200}, {255, 255, 255, 255}},
                                  {{0, 0, 12, 4}, {77, 0, 70, 30}, {140, 10, 160, 60}, {191, 120, 230, 90}, {255, 240, 255, 200}}};
  auto& p = ST[cfg_[C_PALETTE]];
  for (int i = 0, k = 1; i < 256; i++) {
    while (p[k][0] < i) k++;
    const int *a = p[k - 1], *b = p[k];
    auto mix = [&](int j) { return a[j] + (b[j] - a[j]) * (i - a[0]) / (b[0] - a[0]); };
    pal_[i] = rgb(mix(1) << 16 | mix(2) << 8 | mix(3));
  }
}

const int Ui::MEMORY_BYTES = sizeof(Ui::mem_), Ui::STATE_BYTES = sizeof(Ui::Saved), Ui::OLD_STATE_BYTES = sizeof(Ui::OldSaved);

// True if the radio was used before. What versions up to 0.8.4 saved has fewer bands: it is kept and the new ones are added.
bool Ui::loadState(Saved& s) {
  memset(&s, 0, sizeof s);
  if (host_.load("state", &s, sizeof s)) return true;
  memset(&s, 0, sizeof s);
  OldSaved o;
  if (!host_.load("state", &o, sizeof o)) return false;
  if (o.size != sizeof o) return true;
  s.size = sizeof s;
  memcpy(s.vfo, o.vfo, sizeof s.vfo);
  for (int i = 0; i < BAND_COUNT; i++) { s.last[i] = i < OLD_BAND_COUNT ? o.last[i] : firstHz(i); s.mode[i] = i < OLD_BAND_COUNT ? o.mode[i] : BANDS[i].mode; }
  if (s.last[BAND_MARINE] == 163200000) s.last[BAND_MARINE] = firstHz(BAND_MARINE);   // never used: it started off the marine channels
  s.ab = o.ab; s.vol = o.vol; s.sql = o.sql; s.panel = o.panel; s.big = o.big;
  return true;
}

void Ui::begin(uint32_t now) {
  now_ = nextAt_ = inputAt_ = now;
  for (int i = 0; i < CFG_COUNT; i++) cfg_[i] = *SETTING[i].key ? clampi(host_.get(SETTING[i].key, SETTING[i].def), SETTING[i].min, SETTING[i].max) : SETTING[i].def;
  if (!host_.load("bands", BAND_EDITS, sizeof BAND_EDITS)) {
    for (BandEdit& e : BAND_EDITS) e = BandEdit();
    host_.load("bands", BAND_EDITS, OLD_BAND_COUNT * sizeof(BandEdit));   // saved by a version up to 0.8.4
  }
  limits();
  for (int i = 0; i < BAND_COUNT; i++) last_[i] = firstHz(i);
  vfo_[0] = {7237500, 500, 13, LSB, 3, 0};
  vfo_[1] = {95900000, 100000, 0, FM, 0, 0};
  if (!host_.load("mem", mem_, sizeof mem_)) memset(mem_, 0, sizeof mem_);
  for (Memory& m : mem_) if (m.mode >= MODE_COUNT || m.filter >= filterCount(m.mode) || m.step <= 0) m.hz = 0;
  Saved s;
  bool used = loadState(s);
  // Una radio nueva arranca en inglés. Hasta la 0.8.2 era en español y solo se guardaba al cambiarlo: si ya se usó y no hay nada guardado, sigue en español.
  int l = host_.get("lang", -1);
  if (l < 0) host_.set("lang", l = used ? ES : EN);
  lang = (Lang)clampi(l, 0, LANG_COUNT - 1);
  if (used && s.size == sizeof s) {
    bool ok = s.ab < 2 && s.panel < PANELS;
    for (Vfo& f : s.vfo) ok = ok && f.band < BAND_COUNT && f.mode < MODE_COUNT && f.filter < filterCount(f.mode) && f.step > 0;
    for (int i = 0; i < BAND_COUNT; i++) ok = ok && s.mode[i] < MODE_COUNT;
    if (ok) {
      memcpy(vfo_, s.vfo, sizeof vfo_);
      for (Vfo& f : vfo_) f.hz = clampi(f.hz, BANDS[f.band].min, BANDS[f.band].max);
      for (int i = 0; i < BAND_COUNT; i++) last_[i] = clampi(s.last[i], BANDS[i].min, BANDS[i].max);
      ab_ = s.ab; vol_ = clampi(s.vol, 0, MAX_VOL); sql_ = clampi(s.sql, 0, MAX_SQL); panel_ = (Panel)s.panel; big_ = s.big;
    }
  }
  battV_ = host_.get("battv", 0);
  splash_ = cfg_[C_SPLASH];
  splashAt_ = now + SPLASH_MS;
  memset(lines_, 0, sizeof lines_);
  if (cfg_[C_BT] == 2) cfg_[C_BT] = 0;   // como parlante la radio queda muda: no se recuerda al apagar
  mute_ = cfg_[C_MUTEON];
  palette();
  radio_.volume(vol_);
  radio_.squelch(sql_);
  muteNow();
  apply(C_AGC);
  for (Cfg c : {C_BRIGHT, C_FLIP, C_ENCREV, C_BT, C_WIFI, C_TZ}) apply(c);
  reset();
}

// Guarda recién cuando pasan unos segundos sin cambios, para no gastar la memoria.
void Ui::keep() {
  Hash h;
  for (Vfo& f : vfo_) h(f.hz)(f.step)(f.band)(f.mode)(f.filter);
  h(ab_)(vol_)(sql_)(panel_)(big_);
  if (h.h != keepKey_) { keepAt_ = keepKey_ ? now_ + 5000 : 0; keepKey_ = h.h; return; }
  if (!keepAt_ || before(now_, keepAt_) || scan_) return;
  keepAt_ = 0;
  Saved s;
  memset(&s, 0, sizeof s);
  s.size = sizeof s;
  leaveBand();
  memcpy(s.vfo, vfo_, sizeof vfo_);
  memcpy(s.last, last_, sizeof last_);
  for (int i = 0; i < BAND_COUNT; i++) s.mode[i] = BANDS[i].mode;   // ya no se usa: queda para que las versiones anteriores lean lo guardado
  s.ab = ab_; s.vol = vol_; s.sql = sql_; s.panel = panel_; s.big = big_;
  host_.save("state", &s, sizeof s);
}

void Ui::apply() { shiftFall(); radio_.tune(v().hz, v().mode, v().filter); }

void Ui::apply(Cfg c) {   // un ajuste empieza a valer
  switch (c) {
    case C_BRIGHT: host_.brightness(cfg_[c]); break;
    case C_FLIP: host_.rotate(cfg_[c]); layoutKey_ = 0; break;   // gira el panel: hay que dibujar todo de nuevo
    case C_PALETTE: palette(); break;
    case C_FMLOW: case C_REGION: {
      limits();
      for (int i : {0, 2}) bandChanged(i);
      break;
    }
    case C_ENCREV: case C_ENCSTEP: host_.knob(cfg_[C_ENCREV], cfg_[C_ENCSTEP]); break;
    case C_BT: host_.bluetooth(cfg_[c]); muteNow(); break;
    case C_WIFI: host_.wifi(cfg_[c]); break;
    case C_CLKSRC: case C_TZ: host_.clock(cfg_[C_CLKSRC] == 0); break;
    case C_SLEEP: sleepAt_ = cfg_[c] ? now_ + cfg_[c] * 60000u : 0; break;
    default:
      if (SETTING[c].group != G_RX) return;
      RxConfig r;
      r.agc = cfg_[C_AGC]; r.att = cfg_[C_ATT]; r.lna = cfg_[C_LNA]; r.avc = cfg_[C_AVC]; r.softMute = cfg_[C_SOFT]; r.stereo = cfg_[C_STEREO];
      r.rds = cfg_[C_RDS]; r.deemph75 = cfg_[C_DEEMPH]; r.antCap = cfg_[C_ANTCAP]; r.bfoCal = cfg_[C_BFO]; r.cwPitch = cfg_[C_PITCH];
      radio_.config(r);
  }
}

void Ui::limits() { buildBands(!cfg_[C_FMLOW], cfg_[C_REGION]); }

void Ui::bandChanged(int i) {
  const Band& b = BANDS[i];
  auto fit = [&](int32_t hz) { return clampi(b.min + (hz - b.min + b.step / 2) / b.step * b.step, b.min, b.max); };
  last_[i] = fit(last_[i]);
  for (Vfo& f : vfo_) if (f.band == i) { f.hz = fit(f.hz); f.step = b.step; }
  if (v().band == i) reset();
}

void Ui::reset() {   // cambió la banda o el modo: el dibujo anterior ya no vale
  memset(spec_, 0, sizeof spec_);
  memset(fall_, 0, sizeof fall_);
  liveFallOk_ = false;
  memset(bspec_, 0, sizeof bspec_);
  memset(bpeak_, 0, sizeof bpeak_);
  memset(bfall_, 0, sizeof bfall_);
  center_ = fallHz_ = v().hz;
  fallRest_ = 0;
  floor_ = -1;
  sweeping_ = swept_ = false;
  si_ = 0;
  shown_[0] = 0;
  statusAt_ = 0;
  frame_++;
  apply();
}

void Ui::leaveBand() { last_[v().band] = v().hz; }

void Ui::setBand(int i) {   // vuelve a la última frecuencia, en el modo propio de la banda
  leaveBand();
  Mode m = BANDS[i].mode;
  v() = {last_[i], BANDS[i].step, (uint8_t)i, m, (uint8_t)defaultFilter(m), 0};
  reset();
}

void Ui::nextBand(int d) { setBand((v().band + d + BAND_COUNT) % BAND_COUNT); }

// Va a una frecuencia. Elige sola la banda más angosta que la contiene, salvo que ya sirva la actual.
bool Ui::recall(int32_t hz, Mode m, bool force) {
  auto in = [&](int i) { return hz >= BANDS[i].min && hz <= BANDS[i].max; };
  if (!in(v().band)) {
    int best = -1;
    for (int i = 0; i < BAND_COUNT; i++)
      if (in(i) && (best < 0 || BANDS[i].max - BANDS[i].min < BANDS[best].max - BANDS[best].min)) best = i;
    if (best < 0) return false;
    setBand(best);
  }
  v().hz = hz;
  if (force || !modeFits(v().mode, hz)) {
    Mode w = force && modeFits(m, hz) ? m : modeFits(v().mode, hz) ? v().mode : modeFits(band().mode, hz) ? band().mode : modeFits(FM, hz) ? FM : AM;
    if (w != v().mode) { v().mode = w; v().filter = defaultFilter(w); }
  }
  reset();
  return true;
}

bool Ui::remoteMode(int m) {
  if (m < 0 || m >= MODE_COUNT || !modeFits((Mode)m, v().hz)) return false;
  v().mode = (Mode)m;
  v().filter = defaultFilter(v().mode);
  reset();
  return true;
}

void Ui::tuneTo(int32_t hz) {
  hz = clampi(hz, band().min, band().max);
  sweeping_ = false;
  if (!modeFits(v().mode, hz)) return say(tr(T_BAD_MODE));
  v().hz = hz;
  apply();
}

void Ui::say(const char* s) { snprintf(msg_, sizeof msg_, "%s", s); msgAt_ = now_ + 2200; if (!msgAt_) msgAt_ = 1; msgId_++; }

void Ui::toggleAgc() {
  cfg_[C_AGC] ^= 1;
  host_.set(SETTING[C_AGC].key, cfg_[C_AGC]);
  apply(C_AGC);
  say(tr(cfg_[C_AGC] ? T_AGC_ON : T_AGC_OFF));
}

void Ui::swapVfo() { ab_ ^= 1; reset(); }

// Primer toque volumen, segundo squelch, tercero mute, cuarto normal.
void Ui::volumeTap() {
  knobAt_ = now_ + 6000;
  if (mute_) mute_ = false;
  else if (knob_ == TUNE) { knob_ = VOL; return; }
  else if (knob_ == VOL) { knob_ = SQL; return; }
  else mute_ = true;
  knob_ = TUNE;
  muteNow();
}

void Ui::muteNow() { radio_.mute(mute_ || cfg_[C_BT] == 2); }

void Ui::localTime(int& h, int& m) {
  int t = utc_ < 0 ? -1 : (utc_ + cfg_[C_TZ] * 30 + 2880) % 1440;
  h = t < 0 ? -1 : t / 60;
  m = t < 0 ? -1 : t % 60;
}

bool Ui::wake() {
  inputAt_ = now_;
  if (splash_) { splash_ = false; return true; }
  if (ringing_) { ringing_ = false; msgAt_ = 0; return true; }
  if (!dark_) return false;
  dark_ = false;
  host_.brightness(cfg_[C_BRIGHT]);
  return true;
}

void Ui::alarm() {   // alarma, apagado del audio y de la pantalla
  int h, m;
  localTime(h, m);
  if (h * 60 + m != rang_) rang_ = -1;
  if (cfg_[C_ALARM] && h >= 0 && rang_ < 0 && h == cfg_[C_ALARMH] && m == cfg_[C_ALARMM]) {
    rang_ = h * 60 + m;
    wake();
    if (cfg_[C_ALARMDO]) { mute_ = false; muteNow(); }
    else { ringing_ = true; ringAt_ = now_; }
    say(tr(T_RINGING));
  }
  if (ringing_ && !before(now_, ringAt_)) {
    host_.beep(250);
    say(tr(T_RINGING));
    ringAt_ = now_ + 1000;
    if (now_ - inputAt_ > 300000) ringing_ = false;
  }
  if (sleepAt_ && !before(now_, sleepAt_)) {
    sleepAt_ = 0;
    cfg_[C_SLEEP] = 0;
    mute_ = true;
    muteNow();
    say(tr(T_SLEEPING));
  }
  if (cfg_[C_SAVER] && !dark_ && !ringing_ && now_ - inputAt_ > cfg_[C_SAVER] * 60000u) { dark_ = true; host_.brightness(0); }
}

// ---------- mediciones ----------

int Ui::points() const { return 2 * SPANS[spanI_][0] / SPANS[spanI_][1]; }
int32_t Ui::span() { return SPANS[spanI_][0] * 1000 * (v().mode == FM && !band().mixer ? 8 : 1); }

void Ui::sweep() {
  uint8_t l;
  if (!sweeping_ || !radio_.sweepReady(now_, l)) return;
  bspec_[si_] = l;
  int p = bpeak_[si_] * 245 / 256;
  bpeak_[si_] = l > p ? l : p;
  si_++;
  sweepRange();
  if (si_ >= points()) {
    si_ = 0;
    swept_ = true;
    sweptAt_ = now_;
    bhead_ = (bhead_ + BROWS - 1) % BROWS;
    memcpy(bfall_[bhead_], bspec_, BCOLS);
  }
  radio_.sweepAsk(center_ - span() + (int64_t)2 * span() * si_ / points(), now_);
}

// Con mucho ruido todos los puntos miden parecido: se dibuja desde el ruido de fondo y no desde cero.
void Ui::sweepRange() {
  uint8_t s[BCOLS];
  int n = swept_ ? points() : si_;
  if (n < 5) return;
  memcpy(s, bspec_, n);
  std::sort(s, s + n);
  sweepLo_ = s[n / 4] - 10;
  sweepHi_ = s[n - 1] > sweepLo_ + 60 ? s[n - 1] : sweepLo_ + 60;   // unos 20 dB como mínimo, para no agrandar el ruido
}

void Ui::autoLevel() {
  float kHz = audioKHz(v().mode, v().hz, v().filter), cut = v().mode == FM ? kHz : atof(FILTERS[v().mode][v().filter]);
  int a = COLS * .3f / kHz, b = COLS * (cut < kHz ? cut : kHz) / kHz;
  if (b - a < 8) return;
  uint8_t s[COLS];
  memcpy(s, spec_ + a, b - a);
  std::nth_element(s, s + (b - a) / 2, s + (b - a));
  float m = s[(b - a) / 2];
  floor_ = floor_ < 0 ? m : floor_ + (m - floor_) * (m < floor_ ? .1f : .02f);   // baja rápido y sube despacio: la voz no lo arrastra
  if (floor_ <= 45) return;
  for (int i = 0; i < COLS; i++) { int x = (spec_[i] - floor_ + 45) * 1.2f; spec_[i] = x < 0 ? 0 : x > 255 ? 255 : x; }
}

// En banda lateral y CW el tono de una señal cambia lo mismo que la frecuencia: lo ya dibujado se corre para que siga alineado.
void Ui::shiftFall() {
  int32_t d = v().hz - fallHz_;
  fallHz_ = v().hz;
  int side = v().mode == USB || v().mode == CW ? -1 : v().mode == LSB ? 1 : 0;
  if (!d || !side) return;
  int32_t w = audioKHz(v().mode, v().hz, v().filter) * 1000;
  if (labs(d) >= w) { memset(fall_, 0, sizeof fall_); fallRest_ = 0; }
  else {
    int32_t t = d * side * COLS + fallRest_;             // el resto se guarda: pasos chicos también terminan corriéndola
    int n = t / w, k = abs(n);
    fallRest_ = t - n * w;
    if (!n) return;
    if (k > COLS) k = COLS;
    for (auto& row : fall_) {
      if (n > 0) { memmove(row + k, row, COLS - k); memset(row, 0, k); }
      else { memmove(row, row + k, COLS - k); memset(row + COLS - k, 0, k); }
    }
  }
  liveFallOk_ = false;
  frame_++;
}

void Ui::sample() {
  level_ = radio_.level(now_);
  held_ = level_ > held_ ? level_ : fmaxf(level_, held_ - 1.5f);
  if (!statusAt_ || !before(now_, statusAt_)) {
    statusAt_ = now_ + 500;
    radio_.status(st_);
    if (st_.rdsTime && cfg_[C_CLKSRC] == 0) {   // muchas emisoras mandan mal la hora: solo si no hay otra
      char from[4] = "";
      host_.fact(FACT_CLOCK, from, sizeof from);
      if (*from == '0' || *from == '2') host_.setClock(st_.hour * 60 + st_.minute, true);
    }
    const char* n = v().mode == FM ? st_.ps : "";
    if (!*n) for (Memory& m : mem_) if (m.hz == v().hz) { n = m.name; break; }
    if (!*n) for (const Station& t : STATIONS) if (t.hz == v().hz) { n = t.name; break; }
    snprintf(label_, sizeof label_, "%s%s", n, st_.stereo ? "  ST" : "");
  }
  if (sweeping_) return;
  if (pop_ == NONE && panel_ == SCOPE) radio_.wave(now_, wave_, COLS);
  if (pop_ == P_DEC || panel_ == AUDIO) {
    radio_.spectrum(now_, spec_, COLS);
    autoLevel();
    head_ = (head_ + ROWS - 1) % ROWS;
    falls_++;
    for (int i = 0; i < COLS; i++) fall_[head_][i] = spec_[i] > 204 ? 255 : spec_[i] * 5 / 4;
  }
}

// ---------- dibujo ----------

void Ui::layout() {   // la pantalla queda dividida en pedazos que no se pisan
  nReg_ = 0;
  shown_[0] = 0;
  if (splash_) {
    add(0, 0, W, 128, K_SPLASH, 0);
    add(0, 128, W, 56, K_SPLASH, 1);
    for (int i = 0; i < 4; i++) add(0, 184 + i * 24, W, 24, K_SPLASH, 2 + i);
    add(0, 280, W, 40, K_SPLASH, 6);
    return;
  }
  if (pop_ != NONE) {
    add(0, 0, W, 50, K_HEAD);
    int c, r, h, n = cells();
    if (pop_ == P_SET || pop_ == P_INFO || pop_ == P_BED) {
      h = pop_ != P_INFO ? 45 : 20;
      n = pop_ != P_INFO ? SET_ROWS : INFO_ROWS;
      for (int i = 0; i < n; i++) add(0, 50 + i * h, W, h, K_ROW, i);
      if (pop_ == P_INFO) add(0, 50 + n * h, W, H - 50 - n * h, K_FILL);
      return;
    }
    if (pop_ == P_DEC && drawsPicture()) {
      int w = dec_ == DEC_SSTV && sstv_ ? SstvDecoder::W : dec_ == DEC_SSTV ? 0 : W;
      if (w) for (int i = 0; i < Picture::STRIPS; i++) add(0, 50 + i * Picture::STRIP, w, Picture::STRIP, K_PIC, i);
      if (w < W) { add(w, 50, W - w, 126, K_SIDE); add(w, 176, W - w, 72, K_SPEC); add(w, 248, W - w, 18, K_AXIS); }
      add(0, 266, W, 6, K_FILL);
      for (int i = 0; i < 4; i++) add(i * 120, 272, 120, 48, K_DECBTN, i);
      return;
    }
    if (pop_ == P_DEC) {
      add(0, 50, W, 30, K_SPEC);
      add(0, 80, W, 18, K_AXIS);
      add(0, 98, W, 6, K_FILL);
      for (int i = 0; i < LINES; i++) add(0, 104 + i * 24, W, 24, K_LINE, i);
      for (int i = 0; i < 4; i++) add(i * 120, 272, 120, 48, K_DECBTN, i);
      return;
    }
    listGrid(n, c, r, h);
    for (int i = 0; i < r * c; i++) {
      int a = (i % c) * W / c, b = (i % c + 1) * W / c;
      add(a, 50 + i / c * h, b - a, h, i < n ? K_CELL : K_FILL, i);
    }
    if (50 + r * h < H) add(0, 50 + r * h, W, H - 50 - r * h, K_FILL);
    return;
  }
  add(0, 0, 76, 44, K_MODE);
  add(76, 0, 86, 44, K_FILTER);
  add(162, 0, 86, 44, K_STEP);
  int y;
  if (big_) {
    add(248, 0, 232, 44, K_FREQ);
    add(0, 44, 314, 18, K_SCALE);
    add(0, 62, 314, 16, K_METER);
    add(314, 44, 64, 34, K_AGC);
    add(378, 44, 102, 34, K_VOL);
    y = 78;
  } else {
    add(248, 0, 54, 44, K_AGC);
    add(302, 0, 72, 44, K_VOL);
    add(374, 0, 106, 44, K_STATUS);
    add(0, 44, 92, 68, K_VFO);
    add(92, 44, 388, 68, K_FREQ);
    add(0, 112, W, 18, K_SCALE);
    add(0, 130, W, 26, K_METER);
    y = 156;
  }
  add(0, y, W, 25, K_TITLE);
  int t = y + 25, b = 254;
  if (panel_ == SCOPE) add(0, t, W, 272 - t, K_WAVE);
  else if (panel_ == NEEDLE) add(0, t, W, 272 - t, K_NEEDLE);
  else {
    int s = big_ ? 53 : 31;
    add(0, t, W, s, K_SPEC);
    add(0, t + s, W, b - t - s, K_FALL);
    add(0, b, W, 18, K_AXIS);
  }
  for (int i = 0; i < 5; i++) add(i * 96, 272, 96, 48, K_BOTTOM, i);
}

uint32_t Ui::key(const Region& g) {
  Hash h;
  if (!clean_) {
    const Rect &a = g.r, &b = TOAST;
    if (msgAt_ && a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) h(msgId_)(78);
  }
  switch (g.kind) {
    case K_FILL: break;
    case K_MODE: h(modeName(v().mode, v().hz, v().filter)); break;
    case K_FILTER: h(v().mode)(v().filter); break;
    case K_STEP: h(v().step); break;
    case K_AGC: h(cfg_[C_AGC]); break;
    case K_VOL: h(mute_)(knob_)(vol_)(sql_); break;
    case K_STATUS: { int a, b; localTime(a, b); h(a)(b)(batt_)(battV_ ? battMv_ / 10 : -1)(cfg_[C_ALARM])(sleepAt_ != 0); break; }
    case K_VFO: h(ab_)(v().band); break;
    case K_FREQ: h(v().hz)(v().mode)(ab_)(v().band)(cfg_[C_DIGITS]); break;
    case K_SCALE: break;
    case K_METER: { int n = big_ ? 34 : 60; h(level_ * n / 255)((int)held_ * n / 255)(sql_); break; }
    case K_TITLE: if (panel_ == NEEDLE) h(st_.rssi); h(sweeping_)(swept_ ? (now_ - sweptAt_) / 1000 : 9999)(audioKHz(v().mode, v().hz, v().filter))(label_)(scan_ != S_OFF); break;
    case K_SPEC: pop_ == P_DEC || panel_ == AUDIO ? h(frame_) : h(si_)(center_)(v().hz)(sweeping_)(spanI_); break;
    case K_FALL: h(cfg_[C_PALETTE]); panel_ == AUDIO ? h(frame_) : h(bhead_)(center_)(v().hz)(spanI_)(swept_ || sweeping_)(swept_ ? sweepLo_ * 256 + sweepHi_ : 0); break;
    case K_AXIS: h(audioKHz(v().mode, v().hz, v().filter))(spanI_)(v().hz != center_); break;
    case K_WAVE: h(frame_); break;
    case K_SPLASH:
      if (g.i == 1) h(splashAt_ - now_ > (uint32_t)SPLASH_MS ? 0 : (splashAt_ - now_) / 40);
      else if (g.i > 1 && g.i < 6 && (frame_ % 8 == 0 || !last_key_[&g - reg_])) { char a[48], b[72]; splashRow(g.i - 2, a, sizeof a, b, sizeof b); h(a)(b); }
      else if (g.i > 1 && g.i < 6) return last_key_[&g - reg_];
      break;
    case K_NEEDLE: h(level_)((int)held_ / 4); break;
    case K_BOTTOM: h(panel_ == BAND)(span())(sweeping_); break;
    case K_HEAD:
      h(page_)(editBands_)(bed_)(sure_)(typed_)(pop_ == P_KEY || pop_ == P_TEXT ? now_ / 500 % 2 : 0)(erase_)(pages())(group_);
      if (pop_ == P_DEC) h(v().hz)(cw_.wpm())(cw_.pitch())(dec_)(hell_ ? hell_->pitch() : 0)(fax_ ? fax_->ioc() + fax_->busy() : 0)(ftx_ ? ftx_->d->at() / 1000 : -1)(ftx_ ? ftx_->d->locked() + 2 * ftx_->d->decoded() : 0)(ftScroll_);
      break;
    case K_ROW: {
      char a[48], b[72];
      if (pop_ == P_INFO) { if (infoRow(page_, g.i, a, sizeof a, b, sizeof b)) h(a)(b); break; }
      if (pop_ == P_BED) { bandText(g.i, a, sizeof a, b, sizeof b); h(a)(b)(sel_ == g.i)(edit_)(sure_); break; }
      if (noteRow(g.i, a, sizeof a, b, sizeof b)) { h(a)(b); break; }
      int c = rowCfg(g.i);
      if (c >= 0) { cfgText((Cfg)c, a, sizeof a); h(a)(c)(sel_ == g.i)(edit_)(sure_); }
      break;
    }
    case K_LINE:
      if (isFt()) { const FtxMessage* m = ftLine(g.i); h(g.i)(m != nullptr)(ftx_ == nullptr); if (m) h(m->text)(m->ms)(m->hz)(m->snr); else if (g.i == 2) h(ftCount_ != 0)(ftx_ && ftx_->d->locked()); else if (g.i == 4 || g.i == 5) h(ftCount_ != 0)(ftLevel_)(ftRate_); break; }
      h(lines_[(line_ + 1 + g.i) % LINES])(g.i); if (g.i == 2) for (auto& l : lines_) h(*l != 0); if (g.i == LINES - 1) h(now_ / 500 % 2); break;
    case K_DECBTN: h(dec_)(rtty_.inverted)(fax_ && fax_->busy()); break;
    case K_PIC: h(pic_.version[g.i])(pic_.w)(pic_.h); if (g.i == 4) h(pic_.blank); break;
    case K_SIDE: if (sstv_) h(sstv_->mode())(sstv_->busy())(sstv_->percent())(sstv_->offset()); break;
    case K_CELL: { Cell c = cell(g.i); h(c.s)(c.sub)(c.on)(c.dim)(sel_ == g.i); break; }
  }
  return h.h;
}

void Ui::button(const Rect& g, const char* s, const char* sub, bool on, bool dim, bool focus, const Font* f, uint16_t bg) {
  int x = g.x + 2, y = g.y + 2, w = g.w - 4, h = g.h - 4, cx = g.x + g.w / 2, cy = g.y + g.h / 2;
  uint16_t back = bg ? bg : on ? BLUE : GREY;
  cv.round(x, y, w, h, focus ? ORANGE : back);
  if (focus) cv.round(x + 3, y + 3, w - 6, h - 6, back);
  uint16_t c = dim ? DIM : WHITE;
  if (sub) {
    cv.text(f ? *f : B15, s, cx, cy - (h > 50 ? 11 : 9), c, CENTER, w - 4);
    cv.text(R14, sub, cx, cy + (h > 50 ? 12 : 10), on || bg ? WHITE : DIM, CENTER, w - 4);
  } else cv.text(f ? *f : R19, s, cx, cy, c, CENTER, w - 4);
}

void Ui::freqText(char* o) {
  int32_t hz = v().hz;
  if (v().mode == FM && hz >= 64000000 && hz <= 108000000) snprintf(o, 16, "%d.%02d", (int)(hz / 1000000), (int)(hz / 10000 % 100));
  else if (v().mode == FM) snprintf(o, 16, "%d.%03d", (int)(hz / 1000000), (int)(hz / 1000 % 1000));   // channels are 25 or 12.5 kHz apart
  else if (hz >= 1000000) snprintf(o, 16, "%d.%03d.%02d", (int)(hz / 1000000), (int)(hz / 1000 % 1000), (int)(hz / 10 % 100));
  else snprintf(o, 16, "%d.%02d", (int)(hz / 1000), (int)(hz / 10 % 100));
}
int Ui::freqLeft(const char* s, int& digit, int& dot) {   // cifras de ancho fijo: no bailan al sintonizar
  digit = big_ ? 21 : 36;
  dot = big_ ? 10 : 18;
  int w = 0;
  for (const char* p = s; *p; p++) w += *p == '.' ? dot : digit;
  return (big_ ? 344 : 264) - w / 2;
}
static constexpr uint16_t DIGIT[4] = {WHITE, rgb(0xffb648), rgb(0x6fe3ff), rgb(0x7df08a)};
void Ui::drawFreq() {
  char s[16];
  freqText(s);
  int d, p, x = freqLeft(s, d, p), y = big_ ? 22 : 78;
  for (const char* c = s; *c; c++) {
    char one[2] = {*c, 0};
    int w = *c == '.' ? p : d;
    cv.text(big_ ? N40 : N68, one, x + w / 2, y, DIGIT[cfg_[C_DIGITS]], CENTER);
    x += w;
  }
  cv.text(R16, v().mode == FM ? "MHz" : "kHz", x + 6, y + (big_ ? 9 : 17), DIM);
  if (big_) {
    char t[16];
    snprintf(t, sizeof t, "%c %s", 'A' + ab_, band().name);
    cv.text(B15, t, 476, 10, SOFT, RIGHT);
  }
}

void Ui::drawMeter(const Rect& r) {
  int n = big_ ? 34 : 60, x = big_ ? 10 : 30, w = big_ ? 300 : 420, y = r.y + (big_ ? 2 : 4), h = big_ ? 12 : 15, on = level_ * n / 255, top = (int)held_ * n / 255;
  for (int i = 0; i < n; i++) {
    int a = x + i * w / n, b = x + (i + 1) * w / n;
    cv.fill(a, y, b - a - 1, h, i < on ? i * 100 >= n * 55 ? RED : METER : UNLIT);
    if (i == top && top > 0) cv.fill(a, y, 2, h, WHITE);
  }
  if (sql_) cv.fill(x + w * sql_ / MAX_SQL - 1, r.y, 3, r.h, ORANGE);
  if (!big_) cv.text(R19, "S", 10, y + 7, SOFT);
}

void Ui::splashRow(int i, char* a, int an, char* o, int n) {
  static const Text T[] = {T_I_CHIP, T_MEMORIES, T_BATTERY, T_I_WIFI};
  snprintf(a, an, "%s", tr(T[i]));
  *o = 0;
  switch (i) {
    case 0: st_.ok ? snprintf(o, n, "Si47%02d, %c.%c", st_.part, st_.fwMajor, st_.fwMinor) : snprintf(o, n, "%s", tr(T_S_LOOKING)); break;
    case 1: { int c = 0; for (Memory& m : mem_) c += m.hz != 0; snprintf(o, n, tr(T_S_MEMS), c); break; }
    case 2: host_.fact(FACT_BATTERY, o, n); break;
    default: { char w[4] = ""; host_.fact(FACT_WIFI, w, sizeof w); snprintf(o, n, "%s", tr((Text)(T_W_OFF + clampi(*w - '0', 0, 4)))); }
  }
}

void Ui::drawSplash(const Region& g) {   // se ve mientras el chip de radio arranca; un toque la saltea
  const Rect& r = g.r;
  char a[48], b[72], m[24], k[24];
  if (g.i == 0) {
    cv.text(B48, APP_NAME, 240, 56, WHITE, CENTER, 460);
    host_.fact(FACT_MAKER, m, sizeof m);
    host_.fact(FACT_MODEL, k, sizeof k);
    snprintf(b, sizeof b, tr(T_S_VERSION), APP_VERSION, m, k);
    cv.text(R19, b, 240, 106, SOFT, CENTER, 460);
  } else if (g.i == 1) {                 // un dial que se recorre mientras arranca
    for (int i = 0; i <= 60; i++) { int h = i % 10 ? i % 5 ? 8 : 13 : 20; cv.fill(30 + i * 7, r.y + 36 - h, i % 10 ? 1 : 2, h, i % 10 ? DIM : SOFT); }
    uint32_t left = splashAt_ - now_;
    int x = 30 + (left > (uint32_t)SPLASH_MS ? 0 : (SPLASH_MS - (int)left) * 420 / SPLASH_MS);
    cv.fill(x - 1, r.y + 6, 3, 36, ORANGE);
  } else if (g.i < 6) {
    splashRow(g.i - 2, a, sizeof a, b, sizeof b);
    cv.text(R16, a, 228, r.y + 12, DIM, RIGHT, 200);
    cv.text(R16, b, 252, r.y + 12, WHITE, LEFT, 220);
  } else cv.text(R16, *APP_URL ? APP_URL : tr(T_S_FREE), 240, r.y + 18, SOFT, CENTER, 460);
}

void Ui::drawNeedle(const Rect& r) {   // como los medidores iluminados de antes
  static const char* const L[] = {"1", "3", "5", "7", "9", "+20", "+40", "+60"};
  static constexpr uint16_t PAPER = rgb(0xf2dfae), INK = rgb(0x2a2118), HOT = rgb(0xb3201a);
  cv.fill(r.x, r.y, r.w, r.h, PAPER);
  float sag = r.h * 0.45f, len = (205 * 205 + sag * sag) / (2 * sag), cx = 240, cy = r.y + 26 + len;   // el eje queda por debajo de la pantalla
  float open = asinf(205 / len);
  auto at = [&](float v, float rad, int& x, int& y) { float a = (v * 2 - 1) * open; x = lroundf(cx + sinf(a) * rad); y = lroundf(cy - cosf(a) * rad); };
  int x0, y0, x1, y1;
  for (int k = 0; k < 2; k++) {
    at(0, len + k, x0, y0);
    for (int i = 1; i <= 48; i++) { at(i / 48.f, len + k, x1, y1); cv.line(x0, y0, x1, y1, i * 100 > 48 * 55 ? HOT : INK); x0 = x1; y0 = y1; }
  }
  for (int i = 0; i < 8; i++) {   // mismas marcas que la barra de arriba
    static const float P[] = {.06f, .18f, .30f, .42f, .55f, .69f, .83f, .96f};
    uint16_t c = i > 4 ? HOT : INK;
    at(P[i], len, x0, y0); at(P[i], len + 7, x1, y1);
    cv.line(x0, y0, x1, y1, c); cv.line(x0 + 1, y0, x1 + 1, y1, c);
    at(P[i], len + 15, x1, y1);
    cv.text(R14, L[i], x1, y1, c, CENTER);
  }
  auto hand = [&](float v, int from, int to, uint16_t c) { at(v, len - from, x0, y0); at(v, len - to, x1, y1); for (int k = 0; k < 2; k++) cv.line(x0 + k, y0, x1 + k, y1, c); };
  if (held_ > level_ + 6) hand(held_ / 255, 3, 12, HOT);
  hand(level_ / 255.f, 4, r.h * 2, INK);
  cv.text(B18, "S", 16, r.y + r.h - 16, INK);
  cv.text(R14, "dB", 464, r.y + r.h - 16, HOT, RIGHT);
}

void Ui::drawSpectrum(const Rect& r) {
  const int X = r.x + 10, w = r.w - 20;
  for (int i = 1; i < 4; i++) cv.fill(X, r.y + r.h * i / 4, w, 1, GRID);
  bool a = panel_ == AUDIO || pop_ == P_DEC;
  int n = a ? COLS : points();
  for (int i = 0; i < n; i++) {
    int x = X + i * w / n, e = X + (i + 1) * w / n - (n < COLS), v = (a ? spec_[i] : bspec_[i] ? sweepShade(bspec_[i]) : 0) * r.h / 255;
    if (!a) { int p = (bpeak_[i] ? sweepShade(bpeak_[i]) : 0) * r.h / 255; cv.fill(x, r.y + r.h - p, e - x, p, rgb(0x1f4f78)); }
    cv.fill(x, r.y + r.h - v, e - x, v, rgb(0xb9c9cf));
  }
  if (!a && sweeping_) cv.fill(X + w * si_ / n, r.y, 2, r.h, WHITE);
}

void Ui::drawFall() {
  bool a = panel_ == AUDIO;
  int n = a ? COLS : points(), top = 0;
  for (int i = 0; i < nReg_; i++) if (reg_[i].kind == K_FALL) top = reg_[i].r.y;
  for (int y = cv.r.y; y < cv.r.y + cv.r.h; y++) {
    int k = (y - top) / (a ? 2 : 6);
    uint16_t* p = cv.row(y) + 10;
    if (a) {
      const uint8_t* d = fall_[(head_ + k) % ROWS];
      for (int i = 0; i < COLS; i++, p += 2) p[0] = p[1] = pal_[d[i]];
    } else {
      const uint8_t* d = bfall_[(bhead_ + k) % BROWS];
      for (int x = 0; x < 460; x++) { uint8_t l = d[x * n / 460]; p[x] = pal_[l ? sweepShade(l) : 0]; }
    }
  }
}

void Ui::drawAxis(const Rect& r) {
  char s[24];
  int y = r.y + 10;
  if (panel_ == AUDIO || pop_ == P_DEC) {
    int m = audioKHz(v().mode, v().hz, v().filter), n = m == 15 ? 5 : m;
    for (int i = 0; i <= n; i++) {
      snprintf(s, sizeof s, i == n ? "%d kHz" : "%d", m / n * i);
      cv.text(R14, s, r.x + 10 + (r.w - 20) * i / n, y, SOFT, !i ? LEFT : i == n ? RIGHT : CENTER);
    }
  } else {
    int u = span() / 1000;
    for (int i = -2; i <= 2; i++) {
      int t = u * i * 5;   // décimas de kHz
      if (t % 10) snprintf(s, sizeof s, "%s%d.%d%s", t < 0 ? "−" : "+", abs(t) / 10, abs(t) % 10, i == 2 ? " kHz" : "");
      else snprintf(s, sizeof s, "%s%d%s", t < 0 ? "−" : t ? "+" : "", abs(t) / 10, i == 2 ? " kHz" : "");
      cv.text(R14, s, 10 + 460 * (i + 2) / 4, y, SOFT, i == -2 ? LEFT : i == 2 ? RIGHT : CENTER);
    }
  }
}

void Ui::drawWave(const Rect& r) {
  for (int i = 0; i <= 8; i++) cv.fill(10 + 460 * i / 8 - (i == 8), r.y, 1, r.h, GRID);
  cv.fill(10, r.y + r.h / 2, 460, 1, GRID);
  int c = r.y + r.h / 2, py = 0;
  for (int i = 0; i < COLS; i++) {
    int y = c - wave_[i] * (r.h / 2 - 3) / 127;
    if (i) cv.line(8 + i * 2, py, 10 + i * 2, y, rgb(0x35e06a));
    py = y;
  }
}

void Ui::draw(const Region& g) {
  const Rect& r = g.r;
  char s[40];
  cv.fill(r.x, r.y, r.w, r.h, BLACK);
  switch (g.kind) {
    case K_FILL:
      if ((pop_ == P_MEM || pop_ == P_NET) && !count()) cv.text(R19, tr(pop_ == P_MEM ? T_MEM_EMPTY : T_LOOKING), 240, 150, DIM, CENTER, 460);
      break;
    case K_MODE: button(r, modeName(v().mode, v().hz, v().filter), nullptr, true, false, false, &B22); break;
    case K_FILTER: button(r, tr(T_FILTER), FILTERS[v().mode][v().filter], false, false, false); break;
    case K_STEP: stepText(s, sizeof s, v().step); button(r, tr(T_STEP), s, false, false, false); break;
    case K_AGC: button(r, "AGC", big_ ? nullptr : tr(cfg_[C_AGC] ? T_ON : T_OFF), cfg_[C_AGC], !cfg_[C_AGC], false, &B15); break;
    case K_VOL: {
      const char* n = mute_ ? "Mute" : knob_ == SQL ? "SQL" : "Vol";
      char val[16];
      if (mute_) snprintf(val, sizeof val, "%s", tr(T_NO_AUDIO));
      else if (knob_ == SQL && !sql_) snprintf(val, sizeof val, "%s", tr(T_OFF));
      else snprintf(val, sizeof val, knob_ == SQL ? "%d dB" : "%d", knob_ == SQL ? sql_ : vol_);
      snprintf(s, sizeof s, big_ && !mute_ ? "%s %s" : "%s", n, val);
      button(r, s, big_ ? nullptr : val, false, false, knob_ != TUNE, big_ ? &R16 : &B15, mute_ ? DARKRED : 0);
      break;
    }
    case K_STATUS: {
      int a, b;
      localTime(a, b);
      if (a < 0) snprintf(s, sizeof s, "--:--");
      else snprintf(s, sizeof s, "%02d:%02d", a, b);
      if (cfg_[C_ALARM] || sleepAt_) cv.fill(424, 35, 50, 3, ORANGE);
      cv.text(B18, s, 474, 22, WHITE, RIGHT);
      cv.fill(383, 7, 28, 14, SOFT);
      cv.fill(385, 9, 24, 10, BLACK);
      cv.fill(411, 11, 3, 6, SOFT);
      cv.fill(385, 9, 24 * batt_ / 100, 10, batt_ > 15 ? GREEN : RED);
      if (battV_) snprintf(s, sizeof s, "%d.%02d V", battMv_ / 1000, battMv_ / 10 % 100);
      else snprintf(s, sizeof s, "%d %%", batt_);
      cv.text(R14, s, 398, 32, WHITE, CENTER);
      break;
    }
    case K_VFO:
      cv.round(2, 48, 88, 60, GREY);
      snprintf(s, sizeof s, "VFO %c", 'A' + ab_);
      cv.text(B15, s, 11, 65, SOFT);
      cv.text(B22, band().name, 11, 89, WHITE);
      break;
    case K_FREQ: drawFreq(); break;
    case K_SCALE: {
      int x = big_ ? 10 : 30, w = big_ ? 300 : 420;
      cv.fill(x, r.y + 16, w * 55 / 100, 2, DIM);
      cv.fill(x + w * 55 / 100, r.y + 16, w * 45 / 100, 2, RED);
      static const struct { const char* s; uint8_t p; } M[] = {{"1", 6}, {"3", 18}, {"5", 31}, {"7", 43}, {"9", 55}, {"+20", 70}, {"+40", 84}, {"+60", 97}};
      for (auto& m : M) cv.text(R14, m.s, x + w * m.p / 100, r.y + 8, m.p > 55 ? PINK : SOFT, CENTER);
      break;
    }
    case K_METER: drawMeter(r); break;
    case K_TITLE: {
      cv.fill(0, r.y, W, 24, BAR);
      snprintf(s, sizeof s, "‹ › %s", tr(panel_ == AUDIO ? T_AUDIO : panel_ == BAND ? T_BAND_SCOPE : panel_ == SCOPE ? T_SCOPE : T_NEEDLE));
      cv.text(B15, s, 10, r.y + 12, WHITE);
      if (panel_ == NEEDLE) snprintf(s, sizeof s, "%d dBµV", st_.rssi);
      else if (panel_ == SCOPE) snprintf(s, sizeof s, "%s", tr(T_PER_DIV));
      else if (panel_ == AUDIO) snprintf(s, sizeof s, tr(T_SPAN_AUDIO), audioKHz(v().mode, v().hz, v().filter));
      else if (sweeping_) snprintf(s, sizeof s, "%s", tr(T_SWEEPING));
      else if (swept_) snprintf(s, sizeof s, tr(T_AGO), (int)((now_ - sweptAt_) / 1000));
      else snprintf(s, sizeof s, "%s", tr(T_NOT_SWEPT));
      bool name = !scan_ && !sweeping_ && *label_;
      if (scan_) snprintf(s, sizeof s, "%s", tr(T_SCANNING));
      else if (name) snprintf(s, sizeof s, "%s", label_);
      cv.text(name ? B15 : R14, s, 342, r.y + 12, sweeping_ || scan_ ? ORANGE : name ? WHITE : DIM, RIGHT, 188);
      cv.fill(352, r.y, 128, 24, GREY);
      cv.text(R16, tr(big_ ? T_SHRINK : T_EXPAND), 416, r.y + 12, WHITE, CENTER, 120);
      break;
    }
    case K_SPEC: drawSpectrum(r); break;
    case K_FALL: drawFall(); break;
    case K_AXIS: drawAxis(r); break;
    case K_WAVE: drawWave(r); break;
    case K_NEEDLE: drawNeedle(r); break;
    case K_SPLASH: drawSplash(g); break;
    case K_BOTTOM: {
      bool b = panel_ == BAND;
      if (b && g.i == 1) snprintf(s, sizeof s, "±%dk", (int)(span() / 1000));
      const Text t[2][5] = {{T_BANDS, T_BAND_DOWN, T_BAND_UP, T_MEMORY, T_MENU}, {T_BANDS, T_BANDS, sweeping_ ? T_STOP : T_SWEEP, T_CENTER_IT, T_MENU}};
      button(r, b && g.i == 1 ? s : tr(t[b][g.i]), nullptr, b && g.i == 2 && sweeping_, false, false);
      break;
    }
    case K_HEAD: drawHead(); break;
    case K_ROW: drawRow(g); break;
    case K_LINE: {
      if (isFt()) { drawFtLine(r, g.i); break; }
      const char* t = lines_[(line_ + 1 + g.i) % LINES];
      bool any = false;
      for (auto& l : lines_) any |= *l != 0;
      if (!any && g.i == 2) cv.text(R19, tr(T_DEC_HINT), 240, r.y + 12, DIM, CENTER, 460);
      cv.text(R19, t, 10, r.y + 12, WHITE);
      if (g.i == LINES - 1 && now_ / 500 % 2) cv.fill(12 + Canvas::width(R19, t), r.y + 3, 3, 18, ORANGE);
      break;
    }
    case K_DECBTN: {
      const Text t[] = {T_COUNT, isFt() ? T_FT_BAND : dec_ == DEC_FAX ? fax_ && fax_->busy() ? T_STOP : T_BEGIN : T_REVERSE, T_CLEAR, T_CLOSE};
      button(r, g.i ? tr(t[g.i]) : DEC_NAMES[dec_], nullptr, !g.i || (g.i == 1 && dec_ == DEC_RTTY && rtty_.inverted), g.i == 1 && dec_ != DEC_RTTY && !fax_ && !isFt(), false);
      break;
    }
    case K_PIC:
      drawPicture(r);
      if (g.i != 4) break;
      if (!pic_.h) cv.text(R19, tr(noMemory()), 240, r.y + 12, ORANGE, CENTER, 460);
      else if (fax_ && pic_.blank) cv.text(R19, tr(T_ALIGN_HINT), 240, r.y + 12, DIM, CENTER, 460);
      break;
    case K_SIDE: drawSide(r); break;
    case K_CELL: {
      Cell c = cell(g.i);
      const Font* f = pop_ == P_KEY ? (g.i % 4 == 3 ? &B18 : &N32) : pop_ == P_MENU || pop_ == P_MEM || pop_ == P_STA ? &B15 : pop_ == P_SCAN || pop_ == P_NET ? &B18 : pop_ == P_TEXT && !textKey(g.i)[1] ? &B22 : pop_ == P_TEXT ? &B15 : &B22;
      button(r, c.s, *c.sub ? c.sub : nullptr, c.on, c.dim, sel_ == g.i, f);
      break;
    }
  }
  bool blank = g.kind == K_FALL && panel_ == BAND && !swept_ && !sweeping_;
  if (blank) cv.text(R16, tr(T_SWEEP_HINT), 240, r.y + r.h / 2, SOFT, CENTER, 440);
  if (panel_ == BAND && pop_ == NONE && !blank && (g.kind == K_SPEC || g.kind == K_FALL)) {   // dónde está sintonizada la radio
    int32_t o = v().hz - center_;
    if (abs(o) <= span()) {
      int m = 240 + (int)((int64_t)230 * o / span());
      cv.fill(m - 1, r.y, 2, r.h, ORANGE);
      if (g.kind == K_SPEC) for (int i = 0; i < 7; i++) cv.fill(m - 6 + i, r.y + i, 12 - 2 * i, 1, ORANGE);
    }
  }
  if (clean_) return;
  if (flashAt_) cv.fill(r.x, r.y, r.w, r.h, WHITE);
  else if (msgAt_) {
    cv.round(TOAST.x, TOAST.y, TOAST.w, TOAST.h, rgb(0xeef2f4));
    cv.text(B18, msg_, 240, TOAST.y + 26, rgb(0x111111), CENTER, 366);
  }
}

void Ui::push(const Region& g, Rect r, Sink& out) {   // por franjas, para usar poca memoria
  int rows = Canvas::MAX_PX / r.w;
  for (int y = r.y, end = r.y + r.h; y < end; y += rows) {
    cv.r = {r.x, (int16_t)y, r.w, (int16_t)(end - y < rows ? end - y : rows)};
    draw(g);
    out.push(cv.r, cv.buf);
  }
}

void Ui::tick(uint32_t now, Sink& out) {
  now_ = now;
  alarm();
  scan();
  keep();
  if (msgAt_ && !before(now, msgAt_)) msgAt_ = 0;
  if (flashAt_ && !before(now, flashAt_)) flashAt_ = 0;
  if (knob_ != TUNE && !before(now, knobAt_)) knob_ = TUNE;
  if (down_ && downAt_ && !before(now, downAt_)) { downAt_ = 0; shot_ = true; }
  if (pressAt_ && !before(now, pressAt_)) { pressAt_ = 0; hold(pressX_, 295); }
  sweep();
  if (!before(now, nextAt_)) {
    nextAt_ = now + 60;
    frame_++;
    sample();
    decode();
  }
  if (ftx_) {   // de a poco: la pantalla sigue andando
    uint32_t t0 = millisNow ? millisNow() : 0;
    for (int t = 4; t > 0 || (millisNow && millisNow() - t0 < 14); ) { t -= ftx_->d->weight(); if (!ftx_->d->work(*this)) break; }
  }
  if (splash_ && !before(now, splashAt_)) splash_ = false;
  uint32_t lk = Hash()(splash_)(pop_)(big_)(panel_)(lang)(pop_ != NONE ? cells() : 0)(flashAt_ != 0)(pop_ == P_INFO ? page_ : 0)(pop_ == P_DEC ? dec_ + (sstv_ ? 100 : 0) + (ftx_ ? 200 : 0) : 0).h;
  bool all = lk != layoutKey_;
  if (all) { layoutKey_ = lk; layout(); }
  bool facts = now - factsAt_ >= 1000 || factsInput_ != inputAt_;   // los datos del equipo: una vez por segundo y al tocar algo
  if (facts) { factsAt_ = now; factsInput_ = inputAt_; }
  for (int i = 0; i < nReg_; i++) {
    const Region& g = reg_[i];
    if (!all && (pop_ == P_INFO || (pop_ == P_SET && rowCfg(g.i) < 0)) && g.kind == K_ROW && !facts && !msgAt_ && msgId_ == shownMsg_) continue;
    uint32_t k = key(g);
    if (!all && k == last_key_[i]) continue;
    Rect r = g.r;
    if (g.kind == K_FREQ) {   // al sintonizar, solo las cifras que cambiaron
      char s[16];
      freqText(s);
      size_t n = strlen(s), c = 0;
      while (c < n && s[c] == shown_[c]) c++;
      if (!all && strlen(shown_) == n && c && c < n) {
        int d, p, x = freqLeft(s, d, p);
        for (size_t j = 0; j < c; j++) x += s[j] == '.' ? p : d;
        int e = x;
        for (size_t j = c; j < n; j++) e += s[j] == '.' ? p : d;
        r.x = x - 1;
        r.w = e - x + 2;
      }
      strcpy(shown_, s);
    }
    last_key_[i] = k;
    push(g, r, out);
  }
  if (!msgAt_) shownMsg_ = msgId_;
}

bool Ui::capturePart(int i, Sink& out) {
  if (i >= nReg_) return false;
  clean_ = true;
  push(reg_[i], reg_[i].r, out);
  clean_ = false;
  return true;
}

void Ui::capture(Sink& out) { for (int i = 0; capturePart(i, out); i++) {} }

// Copia en vivo: manda entero cada pedazo que cambió desde la última vez que se mandó.
bool Ui::live(LiveSink& out) {
  if (liveLayout_ != layoutKey_) {
    liveLayout_ = layoutKey_;
    for (int i = 0; i < MAX_REG; i++) liveKey_[i] = ~last_key_[i];
    liveFallOk_ = false;
    liveI_ = 0;
  }
  for (int n = 0; n < nReg_; n++) {
    int i = (liveI_ + n) % nReg_;
    if (liveKey_[i] == last_key_[i]) continue;
    liveKey_[i] = last_key_[i];
    liveI_ = i + 1;
    const Region& g = reg_[i];
    if (g.kind != K_FALL || panel_ != AUDIO) { push(g, g.r, out); return true; }
    uint32_t k = Hash()(cfg_[C_PALETTE])(msgAt_ ? msgId_ + 1 : 0).h, d = (falls_ - liveFall_) * 2;   // la cascada baja dos puntos por vez
    if (liveFallOk_ && k == liveFallKey_ && d < (uint32_t)g.r.h) {
      if (d) { out.scroll(g.r, d); push(g, {g.r.x, g.r.y, g.r.w, (int16_t)d}, out); }
    } else push(g, g.r, out);
    liveFallKey_ = k;
    liveFall_ = falls_;
    liveFallOk_ = true;
    return true;
  }
  return false;
}
