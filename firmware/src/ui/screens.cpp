// Entradas (toques, perilla, teclado) y las pantallas que se abren encima de la principal.
#include <new>
#include <math.h>
#include <stdlib.h>
#include "../radio/stations.h"
#include "common.h"

static const char* const TEXT_KEYS[2][4] = {{"1234567890", "qwertyuiop", "asdfghjkl/", "zxcvbnm+=*"}, {"1234567890", "!\"#$%&'()*", ":;<>?[]{}|", "~^`\\+=/.,-"}};
static const char* const TEXT_ROW[10] = {"Aa", "#+", "", "-", "_", "@", ".", ",", "‹", "OK"};
static constexpr int DEC_STEP = 10;

// ---------- abrir y cerrar ----------

void Ui::open(Pop p) {
  if (p == P_MODE) sel_ = v().mode;
  else if (p == P_BAND) sel_ = v().band;
  else if (p == P_FILTER) sel_ = v().filter;
  else if (p == P_LANG) sel_ = lang;
  else if (p == P_DECS) sel_ = dec_ - 1;
  else if (p == P_FTS) sel_ = ftNear();
  else sel_ = 0;
  if (p == P_STEP) for (int i = 0; i < STEP_N; i++) if (STEPS[i] == v().step) sel_ = i;
  pop_ = p;
  scan_ = S_OFF;
  sweeping_ = edit_ = erase_ = sure_ = false;
  msgAt_ = 0;
  typed_[0] = 0;
  page_ = sel_ / perPage();
  sel_ %= perPage();
  if (p == P_DEC) {
    if (v().mode == FM && modeFits(USB, v().hz)) remoteMode(USB);
    setDecoder(dec_);
  }
  if (p == P_NET) host_.wifiScan();
}

void Ui::back() {   // "Cerrar": vuelve al lugar de donde se abrió
  if (pop_ == P_DEC) setDecoder(DEC_OFF);
  Pop p = pop_;
  if (p == P_DECS) return open(P_DEC);
  if (p == P_FTS) { pop_ = P_DEC; return; }   // siguió recibiendo
  Group g = group_;
  if (p == P_SET) { open(g == G_SCAN ? P_SCAN : P_MENU); return; }
  if (p == P_NET || (p == P_TEXT && password_)) { open(P_SET); return; }
  if (bed_ >= 0 && (p == P_TEXT || p == P_KEY)) { open(P_BED); sel_ = bedRow_; return; }
  if (p == P_BED) { int b = bed_; bed_ = -1; open(P_BAND); page_ = b / PAGE; sel_ = b % PAGE; return; }
  if (p == P_TEXT) return open(P_MEM);
  if (fromMenu_ && (p == P_MEM || p == P_DEC)) return open(P_MENU);
  if (p == P_INFO || p == P_SCAN || p == P_STA || p == P_LANG) return open(P_MENU);
  pop_ = NONE;
  msgAt_ = 0;
}

int Ui::memAt(int n) { for (int i = 0; i < MEMS; i++) if (mem_[i].hz && !n--) return i; return -1; }
int Ui::memFree() { for (int i = 0; i < MEMS; i++) if (!mem_[i].hz) return i; return -1; }

int Ui::count() {
  switch (pop_) {
    case P_KEY: return 16;
    case P_BAND: return BAND_COUNT;
    case P_MODE: return MODE_COUNT;
    case P_STEP: return STEP_N;
    case P_FILTER: return filterCount(v().mode);
    case P_MENU: return MENU_N;
    case P_LANG: return LANG_COUNT;
    case P_DECS: return DEC_COUNT - 1;
    case P_FTS: { int n; ftBands(n); return n; }
    case P_SCAN: return 5;
    case P_MEM: { int n = 0; for (Memory& m : mem_) n += m.hz != 0; return n; }
    case P_STA: return STATION_COUNT;
    case P_NET: { int n = host_.wifiFound(-1, nullptr, 0); return n < 0 ? 0 : n; }
    case P_TEXT: return 50;
    case P_SET: { int n = 0; for (const Setting& s : SETTING) n += s.group == group_; return n; }
    case P_INFO: return INFO_N;
    case P_BED: return SET_ROWS;
    default: return 0;
  }
}
int Ui::perPage() {
  switch (pop_) {
    case P_BAND: case P_MEM: case P_STA: case P_NET: return PAGE;
    case P_SET: return SET_ROWS;
    case P_INFO: return 1;
    default: return 60;
  }
}
int Ui::cells() { int p = perPage(), n = count() - page_ * p; return n < 0 ? 0 : n > p ? p : n; }

void Ui::turnPage(int d) {
  int p = pages();
  page_ = (page_ + d + p) % p;
  sel_ = d > 0 || !cells() ? 0 : cells() - 1;
  edit_ = sure_ = false;
}

Ui::Cell Ui::cell(int i) {
  Cell c = {"", "", false, false};
  const char *s = "", *sub = "";
  int n = page_ * perPage() + i;
  auto freq = [&](int32_t hz) { hz % 1000 ? snprintf(c.sub, sizeof c.sub, "%d.%d", (int)(hz / 1000), (int)(hz / 100 % 10)) : snprintf(c.sub, sizeof c.sub, "%d", (int)(hz / 1000)); };
  switch (pop_) {
    case P_KEY: s = i == 3 ? tr(T_DELETE_ONE) : i == 7 ? tr(T_CLEAR) : KEYS[i]; c.on = i == 11 || i == 15; break;
    case P_BAND: s = BANDS[n].name; sub = MODE_NAMES[BANDS[n].mode]; c.on = v().band == n; break;
    case P_MODE: s = MODE_NAMES[i]; c.on = v().mode == i; c.dim = !modeFits((Mode)i, v().hz); break;
    case P_STEP: stepText(c.s, sizeof c.s, STEPS[i]); c.on = v().step == STEPS[i]; return c;
    case P_FILTER: s = FILTERS[v().mode][i]; c.on = v().filter == i; break;
    case P_MENU: s = tr(MENU[i].t); break;
    case P_DECS: s = DEC_NAMES[i + 1]; c.on = dec_ == i + 1; break;
    case P_FTS: {
      int m;
      int32_t hz = ftBands(m)[i];
      snprintf(c.s, sizeof c.s, "%dM", hz < 2000000 ? 160 : hz < 4000000 ? 80 : hz < 6000000 ? 60 : hz < 8000000 ? 40 : hz < 11000000 ? 30 : hz < 15000000 ? 20 : hz < 19000000 ? 17 : hz < 22000000 ? 15 : hz < 25000000 ? 12 : 10);
      freq(hz);
      c.on = v().hz == hz;
      return c;
    }
    case P_LANG: s = LANG_NAMES[i]; c.on = lang == i; break;
    case P_SCAN: s = tr(SCAN_TEXT[i]); break;
    case P_MEM: { int k = memAt(n); if (k < 0) break; s = mem_[k].name; freq(mem_[k].hz); c.on = !erase_ && mem_[k].hz == v().hz; break; }
    case P_STA: s = STATIONS[n].name; freq(STATIONS[n].hz); c.on = STATIONS[n].hz == v().hz; break;
    case P_NET: { char b[33] = ""; host_.wifiFound(n, b, sizeof b); snprintf(c.s, sizeof c.s, "%.12s", b); return c; }
    case P_TEXT: s = textKey(i); c.on = i == 49 || (i == 40 && caps_) || (i == 41 && symbols_); break;
    default: break;
  }
  snprintf(c.s, sizeof c.s, "%s", s);
  if (*sub) snprintf(c.sub, sizeof c.sub, "%s", sub);
  return c;
}

// ---------- elegir ----------

void Ui::pick(int i) {
  if (i < 0 || i >= cells()) return;
  sel_ = i;
  sure_ = false;
  int n = page_ * perPage() + i;
  switch (pop_) {
    case P_KEY: return keyPad(i);
    case P_TEXT: return keyText(i);
    case P_MENU: return menuPick(i);
    case P_BAND: if (editBands_) { bed_ = n; return open(P_BED); } setBand(n); break;
    case P_MODE: if (!remoteMode(i)) return say(tr(T_BAD_MODE)); break;
    case P_STEP: v().step = STEPS[i]; break;
    case P_FILTER: v().filter = i; v().mode == FM ? reset() : apply(); break;   // in FM it may switch between narrow and wide
    case P_DECS: dec_ = (Decode)(i + 1); memset(lines_, 0, sizeof lines_); return open(P_DEC);
    case P_FTS: { int m; ftTune(ftBands(m)[i]); pop_ = P_DEC; return; }
    case P_LANG: lang = (Lang)i; host_.set("lang", i); break;
    case P_SCAN:
      if (i == 4) { group_ = G_SCAN; return open(P_SET); }
      if (i == 3) { pop_ = P_MEM; int m = count(); pop_ = P_SCAN; if (!m) return say(tr(T_MEM_EMPTY)); }
      pop_ = NONE;
      return startScan((Scan)(S_UP + i));
    case P_MEM: {
      int k = memAt(n);
      if (erase_) {
        mem_[k].hz = 0;
        host_.save("mem", mem_, sizeof mem_);
        if (page_ >= pages()) page_ = pages() - 1;
        return say(tr(T_ERASED));
      }
      Memory& m = mem_[k];
      if (!recall(m.hz, m.mode, true)) return say(tr(T_NO_BAND));
      v().step = m.step;
      v().filter = m.filter < filterCount(v().mode) ? m.filter : defaultFilter(v().mode);
      apply();
      break;
    }
    case P_STA: if (!recall(STATIONS[n].hz, STATIONS[n].mode, true)) return say(tr(T_NO_BAND)); break;
    case P_NET: host_.wifiFound(n, ssid_, sizeof ssid_); password_ = true; open(P_TEXT); caps_ = symbols_ = false; return;
    default: return;
  }
  pop_ = NONE;
}

void Ui::menuPick(int i) {
  int g = MENU[i].go;
  if (g < G_COUNT) { group_ = (Group)g; return open(P_SET); }
  fromMenu_ = true;
  switch (g) {
    case GO_MEM: return open(P_MEM);
    case GO_STA: return open(P_STA);
    case GO_SCAN: return open(P_SCAN);
    case GO_DEC: return open(P_DEC);
    case GO_LANG: return open(P_LANG);
    case GO_INFO: return open(P_INFO);
    case GO_BATT: open(P_INFO); page_ = INFO_NET; return;
    default: pop_ = NONE; shot_ = true;
  }
}

void Ui::keyPad(int i) {
  size_t n = strlen(typed_);
  if (i == 3) { if (n) typed_[n - 1] = 0; }
  else if (i == 7) typed_[0] = 0;
  else if (i == 11) enter(1000);
  else if (i == 15) enter(1000000);
  else if (n + strlen(KEYS[i]) <= 9 && !(i == 12 && strchr(typed_, '.'))) strcat(typed_, KEYS[i]);
}

void Ui::enter(int mul) {
  double f = atof(typed_) * mul;
  if (f <= 0) return say(tr(T_NEED_FREQ));
  if (bed_ >= 0) {
    if (f < HZ_MIN || f > HZ_MAX) return say(tr(T_OUT_OF_RANGE));
    int32_t hz = (int32_t)(f / 10 + 0.5) * 10;
    if (bedRow_ == 2 ? hz >= BANDS[bed_].max : hz <= BANDS[bed_].min) return say(tr(T_BAND_RANGE));
    BandEdit& e = bandEdit();
    (bedRow_ == 2 ? e.min : e.max) = hz;
    bandSave();
    open(P_BED);
    sel_ = bedRow_;
    return;
  }
  if (f > HZ_MAX || !recall((int32_t)(f / 10 + 0.5) * 10, v().mode, false)) return say(tr(T_OUT_OF_RANGE));
  pop_ = NONE;
}

// ---------- texto ----------

const char* Ui::textKey(int i) {
  static char b[2];
  if (i >= 40) return i == 42 ? tr(T_SPACE) : TEXT_ROW[i - 40];
  char c = TEXT_KEYS[symbols_][i / 10][i % 10];
  if (caps_ && c >= 'a' && c <= 'z') c -= 32;
  b[0] = c == ' ' ? 0 : c;
  b[1] = 0;
  return b;
}

void Ui::keyText(int i) {
  size_t n = strlen(typed_), max = password_ ? 63 : bed_ >= 0 ? sizeof(BandEdit::name) - 1 : sizeof(Memory::name) - 1;
  if (i == 40) { caps_ = !caps_; return; }
  if (i == 41) { symbols_ = !symbols_; return; }
  if (i == 48) { if (n) typed_[n - 1] = 0; return; }
  if (i == 49) return textDone();
  const char* k = i == 42 ? " " : textKey(i);
  if (*k && n < max) { typed_[n] = *k; typed_[n + 1] = 0; }
}

void Ui::textDone() {
  if (password_) {
    host_.wifiJoin(ssid_, typed_);
    cfg_[C_WIFI] = 1;
    host_.set(SETTING[C_WIFI].key, 1);
    group_ = G_WIFI;
    open(P_SET);
    return say(tr(T_JOINING));
  }
  if (bed_ >= 0) {
    if (*typed_) { snprintf(bandEdit().name, sizeof(BandEdit::name), "%.5s", typed_); bandSave(); }
    return open(P_BED);
  }
  int k = memFree();
  if (k < 0) return say(tr(T_MEM_FULL));
  Memory& m = mem_[k];
  memset(&m, 0, sizeof m);
  m.hz = v().hz; m.step = v().step; m.mode = v().mode; m.filter = v().filter;
  snprintf(m.name, sizeof m.name, "%.13s", *typed_ ? typed_ : band().name);
  host_.save("mem", mem_, sizeof mem_);
  open(P_MEM);
  say(tr(T_SAVED));
}

void Ui::saveMem() {
  if (memFree() < 0) return say(tr(T_MEM_FULL));
  password_ = false;
  open(P_TEXT);
  caps_ = true;
  symbols_ = false;
  snprintf(typed_, sizeof(Memory::name), "%s", v().mode == FM && *st_.ps ? st_.ps : band().name);
}

// ---------- bandas ----------

BandEdit& Ui::bandEdit() {
  BandEdit& e = BAND_EDITS[bed_];
  if (!e.used) {
    const Band& b = BANDS[bed_];
    e.min = b.min; e.max = b.max; e.step = b.step; e.mode = b.mode; e.used = 1;
    snprintf(e.name, sizeof e.name, "%.5s", b.name);
  }
  return e;
}

void Ui::bandSave() {
  limits();
  bandChanged(bed_);
  host_.save("bands", BAND_EDITS, sizeof BAND_EDITS);
}

void Ui::bandText(int row, char* a, int an, char* o, int n) {
  static const Text T[] = {T_NAME_IT, T_MODE, T_FROM, T_TO, T_STEP, T_RESTORE_ONE};
  const Band& b = BANDS[bed_];
  auto khz = [&](int32_t hz) { hz % 1000 ? snprintf(o, n, "%d.%02d kHz", (int)(hz / 1000), (int)(hz % 1000 / 10)) : snprintf(o, n, "%d kHz", (int)(hz / 1000)); };
  snprintf(a, an, "%s", tr(T[row]));
  switch (row) {
    case 0: snprintf(o, n, "%s", b.name); break;
    case 1: snprintf(o, n, "%s", MODE_NAMES[b.mode]); break;
    case 2: khz(b.min); break;
    case 3: khz(b.max); break;
    case 4: if (b.step > 1000 && b.step % 1000) snprintf(o, n, "%d.%02d k", (int)(b.step / 1000), (int)(b.step % 1000 / 10)); else stepText(o, n, b.step); break;
    default: snprintf(o, n, "%s", tr(T_DO_IT));
  }
}

void Ui::bandChange(int row, int d) {
  d = d > 0 ? 1 : -1;
  if (row == 1) {
    int m = BANDS[bed_].mode;
    do m = (m + d + MODE_COUNT) % MODE_COUNT; while (!modeFits((Mode)m, BANDS[bed_].min) && !modeFits((Mode)m, BANDS[bed_].max));
    bandEdit().mode = (Mode)m;
  } else if (row == 4) {
    static const int32_t S[] = {100, 500, 1000, 5000, 6250, 8330, 9000, 10000, 12500, 25000, 50000, 100000, 200000};
    constexpr int N = sizeof S / sizeof *S;
    int i = 0;
    while (i < N - 1 && S[i] < BANDS[bed_].step) i++;
    bandEdit().step = S[clampi(i + d, 0, N - 1)];
  } else return;
  bandSave();
}

void Ui::bandAct(int row) {
  sel_ = bedRow_ = row;
  if (row == 0) {
    char name[6];
    snprintf(name, sizeof name, "%.5s", BANDS[bed_].name);
    password_ = false;
    open(P_TEXT);
    caps_ = true;
    symbols_ = false;
    strcpy(typed_, name);
  } else if (row == 2 || row == 3) open(P_KEY);
  else if (row == 5) {
    if (!BAND_EDITS[bed_].used) return say(tr(T_ALREADY));
    if (!sure_) { sure_ = true; return say(tr(T_SURE)); }
    sure_ = false;
    BAND_EDITS[bed_] = BandEdit();
    bandSave();
    say(tr(T_RESTORED));
  }
}

// ---------- ajustes ----------

// Debajo de los ajustes de Wi-Fi, del reloj y de Bluetooth: cómo está cada uno y qué hacer.
bool Ui::noteRow(int row, char* a, int an, char* b, int bn) {
  if (pop_ != P_SET || page_ || row >= SET_ROWS || rowCfg(row) >= 0) return false;
  int first = row;
  while (rowCfg(first - 1) < 0) first--;
  int n = row - first;
  char w[4] = "";
  *a = *b = 0;
  if (group_ == G_WIFI) {
    host_.fact(FACT_WIFI, w, sizeof w);
    int k = clampi(*w - '0', 0, 4);
    if (!n) { snprintf(a, an, "%s", tr((Text)(T_W_OFF + k))); if (k) host_.fact(FACT_SSID, b, bn); return true; }
    if (n > 2 || (k != 2 && k != 3)) return true;
    snprintf(a, an, "%s", tr(n == 1 ? T_L_IP : k == 3 ? T_PASSWORD : T_L_SIGNAL));
    host_.fact(n == 1 ? FACT_IP : k == 3 ? FACT_AP_KEY : FACT_SIGNAL, b, bn);
    return true;
  }
  if (group_ == G_CLOCK) {
    host_.fact(FACT_CLOCK, w, sizeof w);
    int k = clampi(*w - '0', 0, 4);
    char chip[12];
    host_.fact(FACT_RTC, chip, sizeof chip);
    if (n && *chip) snprintf(a, an, tr(T_CLK_KEPT), chip);
    else snprintf(a, an, "%s", tr(n ? T_CLK_LOST : (Text)(T_C_NONE + k)));
    return true;
  }
  if (group_ == G_BT && n < 3) { snprintf(a, an, "%s", tr((Text)(T_B_OFF1 + cfg_[C_BT] * 3 + n))); return true; }
  return false;
}

int Ui::rowCfg(int row) {
  int k = page_ * SET_ROWS + row;
  for (int i = 0; i < CFG_COUNT; i++) if (SETTING[i].group == group_ && !k--) return i;
  return -1;
}

void Ui::cfgText(Cfg c, char* o, int n) {
  const Setting& s = SETTING[c];
  int x = cfg_[c], h, m;
  if (c == C_HOUR || c == C_MINUTE) { localTime(h, m); x = c == C_HOUR ? h : m; if (x < 0) { snprintf(o, n, "--"); return; } }
  switch (s.fmt) {
    case F_BOOL: snprintf(o, n, "%s", tr(x ? T_ON : T_OFF)); break;
    case F_PERCENT: snprintf(o, n, "%d %%", x); break;
    case F_MINUTES: x ? snprintf(o, n, "%d min", x) : snprintf(o, n, "%s", tr(T_NEVER)); break;
    case F_SECONDS: snprintf(o, n, "%d s", x); break;
    case F_DB: snprintf(o, n, "%d dB", x); break;
    case F_HZ: snprintf(o, n, "%d Hz", x); break;
    case F_UNIT: snprintf(o, n, "S%d", x); break;
    case F_TZ: snprintf(o, n, "UTC%s%d:%02d", x < 0 ? "−" : "+", abs(x) / 2, abs(x) % 2 * 30); break;
    case F_TWO: snprintf(o, n, "%02d", x); break;
    case F_OPTIONS: snprintf(o, n, "%s", tr((Text)(s.options + x))); break;
    case F_ACTION: snprintf(o, n, "%s", tr(T_DO_IT)); break;
    default: c == C_ANTCAP && !x ? snprintf(o, n, "%s", tr(T_AUTO)) : snprintf(o, n, "%d", x);
  }
}

void Ui::change(int row, int d) {
  int i = rowCfg(row);
  if (i < 0) return;
  const Setting& s = SETTING[i];
  if (s.fmt == F_ACTION) return;
  if (i == C_HOUR || i == C_MINUTE) {
    int t = utc_ < 0 ? (720 - cfg_[C_TZ] * 30 + 2880) % 1440 : utc_;
    if (i == C_HOUR) t += d * 60;
    else t += ((t + d + 60) / 60 - (t + 60) / 60) * -60 + d;   // los minutos no arrastran la hora
    utc_ = (t + 2880) % 1440;
    host_.setClock(utc_, false);
    return;
  }
  int x = cfg_[i] + d * s.step;
  if (s.fmt == F_OPTIONS || s.fmt == F_BOOL || s.fmt == F_TWO) x = x > s.max ? s.min : x < s.min ? s.max : x;
  if (i == C_ENCSTEP) x = d > 0 ? (cfg_[i] == 1 ? 2 : 4) : (cfg_[i] == 4 ? 2 : 1);   // 1, 2 o 4
  x = clampi(x, s.min, s.max);
  if (x == cfg_[i]) return;
  cfg_[i] = x;
  if (*s.key) host_.set(s.key, x);
  apply((Cfg)i);
}

void Ui::act(Cfg c) {
  if (c == C_WIFINET) return open(P_NET);
  if (c == C_TOUCH) { host_.calibrateTouch(); layoutKey_ = 0; return; }
  if (!sure_) { sure_ = true; return say(tr(T_SURE)); }
  sure_ = false;
  if (c == C_RESET) { host_.wipe(); host_.set("lang", EN); }
  host_.restart();
}

// ---------- entradas ----------

void Ui::type(char c) {
  if (wake()) return;
  if (pop_ == P_TEXT) {
    size_t n = strlen(typed_);
    if (c == '\b') return keyText(48);
    if (n < (password_ ? 63 : bed_ >= 0 ? sizeof(BandEdit::name) - 1 : sizeof(Memory::name) - 1) && c >= 32 && c < 127) { typed_[n] = c; typed_[n + 1] = 0; }
    return;
  }
  if (pop_ != P_KEY) return;
  if (c == '\b') return keyPad(3);
  for (int i = 0; i < 16; i++) if (KEYS[i] && KEYS[i][0] == c && !KEYS[i][1]) return keyPad(i);
}

void Ui::turn(int d) {
  if (!d || wake()) return;
  if (cfg_[C_ENCREV]) d = -d;
  if (scan_) { scan_ = S_OFF; reset(); return; }
  if (pop_ == P_DEC && isFt()) {   // la frecuencia es fija: la perilla recorre los mensajes
    int most = (ftCount_ < Ftx::KEEP ? ftCount_ : Ftx::KEEP) - LINES;
    ftScroll_ = clampi(ftScroll_ - d, 0, most > 0 ? most : 0);
    return;
  }
  if (pop_ == P_DEC) { v().hz = clampi(v().hz + d * DEC_STEP, band().min, band().max); return apply(); }
  if (pop_ == P_INFO) return turnPage(d > 0 ? 1 : -1);
  if (pop_ == P_SET && edit_) return change(sel_, d);
  if (pop_ == P_BED && edit_) return bandChange(sel_, d);
  if (pop_ != NONE) {
    int n = cells();
    sel_ += d;
    sure_ = false;
    if (sel_ >= 0 && sel_ < n) return;
    if (pages() > 1) return turnPage(d > 0 ? 1 : -1);
    sel_ = n ? ((sel_ % n) + n) % n : 0;
  } else if (knob_ == VOL) {
    vol_ = clampi(vol_ + d, 0, MAX_VOL);
    knobAt_ = now_ + 6000;
    radio_.volume(vol_);
  } else if (knob_ == SQL) {
    sql_ = clampi(sql_ + d, 0, MAX_SQL);
    knobAt_ = now_ + 6000;
    radio_.squelch(sql_);
  } else {
    // Con pasos grandes cae siempre en frecuencias redondas.
    int32_t st = v().step, f = v().hz, off = f % st;
    f += off && st >= 1000 ? (d > 0 ? st - off + (d - 1) * st : -off + (d + 1) * st) : d * st;
    tuneTo(f);
  }
}

void Ui::press() {
  if (pop_ == P_SET) {
    int c = rowCfg(sel_);
    if (c < 0) return;
    if (SETTING[c].fmt == F_ACTION) return act((Cfg)c);
    if (SETTING[c].fmt == F_BOOL) return change(sel_, 1);
    edit_ = !edit_;
    return;
  }
  if (pop_ == P_BED) { if (sel_ == 1 || sel_ == 4) edit_ = !edit_; else bandAct(sel_); return; }
  if (pop_ == P_DEC || pop_ == P_INFO) return back();
  if (pop_ != NONE) return pick(sel_);
  knob_ = knob_ == TUNE ? VOL : TUNE;
  knobAt_ = now_ + 6000;
}

void Ui::button(bool down) {   // corto: elegir o volumen. Largo: captura.
  if (down && !down_) {
    downAt_ = now_ + 700;
    if (!downAt_) downAt_ = 1;
    if (wake()) downAt_ = 0;
    else if (scan_) { scan_ = S_OFF; reset(); downAt_ = 0; }
  }
  if (!down && down_ && downAt_) { if (cfg_[C_BEEP]) host_.beep(15); press(); }
  down_ = down;
}

void Ui::hold(int x, int y) {
  if (dark_ || splash_ || !holdable(x, y)) return tap(x, y);
  wake();
  if (cfg_[C_BEEP]) host_.beep(15);
  if (x >= 120) return open(P_FTS);
  setDecoder(DEC_OFF);                   // la lista no necesita la memoria del decodificador
  open(P_DECS);
}

void Ui::touch(bool down, int x, int y) {
  if (down && !dark_ && !ringing_ && holdable(x, y)) { pressAt_ = now_ + 500; pressX_ = x; inputAt_ = now_; }
  else if (down) tap(x, y);
  else if (pressAt_) { pressAt_ = 0; tap(pressX_, 295); }
}

void Ui::tap(int x, int y) {
  if (wake()) return;
  msgAt_ = 0;   // un toque también cierra el aviso
  if (cfg_[C_BEEP]) host_.beep(15);
  if (scan_) { scan_ = S_OFF; reset(); return; }
  if (pop_ != NONE) {
    if (y < 50) {
      if (x >= 382) return back();
      if (pop_ == P_MEM) {
        if (x >= 112 && x < 204) return saveMem();
        if (x >= 204 && x < 292) erase_ = !erase_;
      }
      if (pop_ == P_BAND) {
        if (x >= 112 && x < 204) { sure_ = false; editBands_ = !editBands_; if (editBands_) say(tr(T_PICK_BAND)); return; }
        if (x >= 204 && x < 292) {
          if (!sure_) { sure_ = true; return say(tr(T_SURE)); }
          sure_ = false;
          for (BandEdit& e : BAND_EDITS) e = BandEdit();
          limits();
          for (int i = 0; i < BAND_COUNT; i++) bandChanged(i);
          host_.save("bands", BAND_EDITS, sizeof BAND_EDITS);
          return say(tr(T_RESTORED));
        }
      }
      if (pages() > 1 && x >= 292) turnPage(x < 337 ? -1 : 1);
      return;
    }
    if (pop_ == P_INFO) return;
    if (pop_ == P_DEC) {
      if (y < 272) { if (fax_ && x > 0 && x < pic_.w) fax_->align(x); return; }
      if (x < 120) { setDecoder(dec_ + 1 < DEC_COUNT ? (Decode)(dec_ + 1) : DEC_CW); put('\n'); }
      else if (x < 240) { if (isFt()) ftBand(true); else if (fax_) fax_->busy() ? fax_->stop() : fax_->start(); else rtty_.inverted ^= dec_ == DEC_RTTY; }
      else if (x < 360) { ftCount_ = ftScroll_ = 0; pic_.clear(); memset(lines_, 0, sizeof lines_); }
      else back();
      return;
    }
    if (pop_ == P_BED) {
      int row = (y - 50) / 45;
      sure_ = sure_ && sel_ == row;
      edit_ = false;
      if (row != 1 && row != 4) return x >= 230 && row < SET_ROWS ? bandAct(row) : (void)0;
      sel_ = row;
      if (x >= 280) bandChange(row, x < 380 ? -1 : 1);
      return;
    }
    if (pop_ == P_SET) {
      int row = (y - 50) / 45, c = rowCfg(row);
      if (c < 0) return;
      sure_ = sure_ && sel_ == row;
      sel_ = row;
      edit_ = false;
      Fmt f = SETTING[c].fmt;
      if (f == F_ACTION) return act((Cfg)c);
      if (f == F_BOOL || f == F_OPTIONS) return x >= 230 ? change(row, 1) : (void)0;
      if (x >= 280) change(row, x < 380 ? -1 : 1);
      return;
    }
    int c, r, h;
    listGrid(cells(), c, r, h);
    int row = (y - 50) / h;
    if (row < r) pick(row * c + x * c / W);
    return;
  }
  if (y >= 272) {
    int i = clampi(x / 96, 0, 4);
    if (i == 0) { editBands_ = false; return open(P_BAND); }
    fromMenu_ = false;
    if (i == 4) return open(P_MENU);
    if (panel_ != BAND) return i == 3 ? open(P_MEM) : nextBand(i == 1 ? -1 : 1);
    if (i == 1) { spanI_ = (spanI_ + 1) % 4; reset(); }
    if (i == 2) {
      bool on = !sweeping_;
      if (on) { reset(); radio_.sweepAsk(center_ - span(), now_); }
      else apply();
      sweeping_ = on;
    }
    if (i == 3) reset();
    return;
  }
  int top = big_ ? 78 : 156;
  if (y >= top - 4 && y < top + 28) {
    if (x >= 348) big_ = !big_;
    else { panel_ = (Panel)((panel_ + 1) % PANELS); if (sweeping_) { sweeping_ = false; apply(); } }
    return;
  }
  if (y >= top) {
    if (panel_ == BAND) tuneTo((int32_t)((center_ + (x - 240) / 230.0 * span()) / v().step + 0.5) * v().step);
    return;
  }
  if (y < 44) {
    if (x < 76) return open(P_MODE);
    if (x < 162) return open(P_FILTER);
    if (x < 248) return open(P_STEP);
    if (big_) return x >= 436 ? swapVfo() : open(P_KEY);
    if (x < 302) return toggleAgc();
    if (x < 374) return volumeTap();
    if (x < 420) { battV_ = !battV_; return host_.set("battv", battV_); }   // porcentaje o voltaje
    group_ = G_CLOCK;
    return open(P_SET);
  }
  if (big_) { if (x >= 314) x < 378 ? toggleAgc() : volumeTap(); return; }
  if (y < 112) x < 92 ? swapVfo() : open(P_KEY);
}

// ---------- búsqueda ----------

void Ui::startScan(Scan s) {
  scan_ = s;
  scanFrom_ = v().hz;
  scanI_ = 0;
  holdAt_ = 0;
  if (s == S_MEM) scanI_ = -1;
  nextPoint();
}

void Ui::nextPoint() {
  holdAt_ = 0;
  if (scan_ == S_MEM) {
    int k = memAt(++scanI_);
    if (k < 0) k = memAt(scanI_ = 0);
    if (k < 0) { scan_ = S_OFF; return; }
    recall(mem_[k].hz, mem_[k].mode, true);
    holdAt_ = now_ + 500;   // tiempo para que se estabilice la medición
    if (!holdAt_) holdAt_ = 1;
    return;
  }
  const Band& b = band();
  int32_t st = v().step < 1000 ? 1000 : v().step, f = v().hz + (scan_ == S_DOWN ? -st : st);
  f = f > b.max ? b.min : f < b.min ? b.max : f;
  if (!modeFits(v().mode, f)) f = scan_ == S_DOWN ? 30000000 : 108000000 + st;
  v().hz = f;
  scanI_++;
  if (scan_ != S_BAND && scanI_ > (b.max - b.min) / st + 1) {
    scan_ = S_OFF;
    tuneTo(scanFrom_);
    return say(tr(T_NOTHING));
  }
  radio_.sweepAsk(f, now_);
}

void Ui::scan() {
  if (!scan_) return;
  int need = cfg_[C_THRESH] * 0.55f / 9 * 255;
  if (holdAt_) {
    if (before(now_, holdAt_)) return;
    if (scan_ == S_MEM && scanI_ >= 0 && level_ >= need && holdAt_ != knobAt_) {   // hay señal: se queda el tiempo elegido
      knobAt_ = holdAt_ = now_ + cfg_[C_DWELL] * 1000;
      return;
    }
    return nextPoint();
  }
  uint8_t l;
  if (!radio_.sweepReady(now_, l)) return;
  if (l < need) return nextPoint();
  bool seek = scan_ == S_UP || scan_ == S_DOWN;
  reset();
  if (seek) { scan_ = S_OFF; return; }
  holdAt_ = now_ + cfg_[C_DWELL] * 1000;
  if (!holdAt_) holdAt_ = 1;
}

// ---------- decodificador ----------

void Ui::put(char c) {
  char* l = lines_[line_];
  size_t n = strlen(l);
  bool full = n + 2 >= LINE || (Canvas::width(R19, l) > 440);
  if (c == '\n' || full) {
    if (c == '\n' && !n) return;
    line_ = (line_ + 1) % LINES;
    l = lines_[line_];
    *l = 0;
    n = 0;
    if (c == '\n' || c == ' ') return;
  }
  l[n] = c;
  l[n + 1] = 0;
}

void Ui::decode() {
  if (pop_ != P_DEC && pop_ != P_FTS) return;   // con la lista de bandas abierta sigue recibiendo
  if (ftx_ && !ftCount_ && now_ - ftAt_ >= 1000) {
    ftAt_ = now_;
    if (ftAudio(ftLevel_, ftRate_)) ftLevel_ /= 10; else ftRate_ = 0;
  }
  uint32_t due = now_ - decAt_;
  decAt_ = now_;
  int n = (due > 450 ? 450 : due) * 8;
  int16_t b[256];
  uint32_t ms = now_;
  bool exact = ftx_ && host_.exactTime(ms);
  while (n > 0) {
    int k = radio_.audio(b, n > 256 ? 256 : n);
    if (k <= 0) break;
    if (dec_ == DEC_CW) cw_.feed(b, k, *this);
    else if (dec_ == DEC_RTTY) rtty_.feed(b, k, *this);
    else if (sstv_) sstv_->feed(b, k);
    else if (fax_) fax_->feed(b, k);
    else if (hell_) hell_->feed(b, k);
    else if (ftx_) ftx_->d->feed(b, k, ms, exact);
    n -= k;
    ms += k / 8;
  }
}

void Ui::setDecoder(Decode d) {
  delete sstv_;
  delete fax_;
  delete hell_;
  delete ftx_;
  ftx_ = nullptr;
  sstv_ = nullptr;
  fax_ = nullptr;
  hell_ = nullptr;
  pic_.release();
  cw_.reset();
  rtty_.reset();
  radio_.decoding(d);
  decAt_ = now_;
  if (d == DEC_OFF) return;                                   // dec_ queda, para volver al mismo
  dec_ = d;
  // Siempre tiene que quedar memoria libre: sin ella, cualquier otra parte de la radio puede reiniciarla.
  auto fits = [&](int bytes) { return host_.room() >= bytes + 20000; };
  if (d == DEC_SSTV && fits(73000) && pic_.begin(SstvDecoder::W, SstvDecoder::H, true) && (sstv_ = new (std::nothrow) SstvDecoder(pic_))) sstv_->reset();
  if (d == DEC_FAX && fits(60000) && pic_.begin(FaxDecoder::W, FaxDecoder::H, false) && (fax_ = new (std::nothrow) FaxDecoder(pic_))) fax_->reset();
  if (d == DEC_HELL && fits(57000) && pic_.begin(HellDecoder::W, HellDecoder::H, false) && (hell_ = new (std::nothrow) HellDecoder(pic_))) hell_->reset();
  if (isFt()) {
    ftCount_ = ftScroll_ = 0;
    ftBand(false);
    ftx_ = new (std::nothrow) Ftx;
    if (ftx_ && !(ftx_->d = slotDecoder())) { delete ftx_; ftx_ = nullptr; }
  }
  if (d >= DEC_SSTV && (v().mode == LSB || v().mode == USB) && v().filter < 4) { v().filter = 4; apply(); }   // la imagen llega hasta 2300 Hz
}

// Donde se juntan todos, en USB. Los mensajes están entre 200 y 2900 Hz por encima.
static const int32_t FT8_HZ[] = {1840000, 3573000, 5357000, 7074000, 10136000, 14074000, 18100000, 21074000, 24915000, 28074000},
                     FT4_HZ[] = {3575000, 7047500, 10140000, 14080000, 18104000, 21140000, 24919000, 28180000},
                     JT65_HZ[] = {1838000, 3576000, 7076000, 10138000, 14076000, 18102000, 21076000, 24917000, 28076000};
SlotDecoder* Ui::slotDecoder() {
  if (dec_ == DEC_JT65) {
    Jt65Decoder* j = new (std::nothrow) Jt65Decoder;
    if (j && j->begin() && host_.room() > 12000) return j;
    delete j;
    return nullptr;
  }
  FtxDecoder* f = new (std::nothrow) FtxDecoder;
  for (int small = 0; f && small < 2; small++) if (f->begin(dec_ == DEC_FT4, small) && host_.room() > 12000) return f;
  delete f;
  return nullptr;
}
const int32_t* Ui::ftBands(int& n) const {
  n = dec_ == DEC_JT65 ? 9 : dec_ == DEC_FT4 ? 8 : 10;
  return dec_ == DEC_JT65 ? JT65_HZ : dec_ == DEC_FT4 ? FT4_HZ : FT8_HZ;
}

int Ui::ftNear() {
  int n, best = 0;
  const int32_t* f = ftBands(n);
  for (int i = 1; i < n; i++) if (abs(f[i] - v().hz) < abs(f[best] - v().hz)) best = i;
  return best;
}

void Ui::ftBand(bool next) {
  int n;
  const int32_t* f = ftBands(n);
  ftTune(f[(ftNear() + next) % n]);
}

void Ui::ftTune(int32_t hz) {
  recall(hz, USB, true);
  if (v().filter < 4) { v().filter = 4; apply(); }
}

void Ui::message(const FtxMessage& m) {
  ftx_->list[ftCount_++ % Ftx::KEEP] = m;
  if (ftScroll_ && ftScroll_ < Ftx::KEEP - LINES) ftScroll_++;   // si está mirando los viejos, no se le mueven
}

const FtxMessage* Ui::ftLine(int i) const {
  int back = ftScroll_ + LINES - 1 - i;
  return ftx_ && back < ftCount_ && back < Ftx::KEEP ? &ftx_->list[(ftCount_ - 1 - back) % Ftx::KEEP] : nullptr;
}

bool Ui::ftAudio(int& level, int& rate) {
  char s[24];
  host_.fact(FACT_AUDIO, s, sizeof s);
  return sscanf(s, "%d %d", &level, &rate) == 2;
}

void Ui::drawFtLine(const Rect& r, int i) {
  const FtxMessage* m = ftLine(i);
  int y = r.y + 12;
  if (!m) {
    if (!ftCount_ && i == 2) cv.text(R19, tr(!ftx_ ? noMemory() : ftx_->d->locked() ? T_FT_HINT : T_FT_HINT2), 240, y, ftx_ ? DIM : ORANGE, CENTER, 460);
    if (!ftCount_ && ftx_ && ftRate_ && (i == 4 || i == 5)) {   // para saber si el problema es el audio
      char a[56];
      bool low = ftLevel_ < 190, high = ftLevel_ > 1000;   // con el volumen en cero ya hay 140 de ruido propio; el tope es 2048
      if (i == 5) { if (low || high) cv.text(R16, tr(low ? T_FT_LOW : T_FT_HIGH), 240, y, ORANGE, CENTER, 460); return; }
      snprintf(a, sizeof a, tr(T_FT_AUDIO), ftLevel_, ftRate_);
      cv.text(R16, a, 240, y, low || high ? ORANGE : DIM, CENTER, 460);
    }
    return;
  }
  char s[16];
  if (m->ms >= 0) { int t = m->ms / 1000; snprintf(s, sizeof s, "%02d:%02d:%02d", t / 3600 % 24, t / 60 % 60, t % 60); cv.text(R14, s, 8, y, DIM); }
  snprintf(s, sizeof s, "%d", m->snr);
  cv.text(R14, s, 98, y, SOFT, RIGHT);
  snprintf(s, sizeof s, "%d", m->hz);
  cv.text(R14, s, 142, y, DIM, RIGHT);
  cv.text(R19, m->text, 154, y, !strncmp(m->text, "CQ ", 3) ? GREEN : WHITE, LEFT, 322);
}

void Ui::drawPicture(const Rect& r) {
  for (int y = 0; y < r.h; y++) {
    int py = r.y - 50 + y;
    if (py >= pic_.h) return;
    uint16_t* o = cv.row(r.y + y);
    if (pic_.color) for (int x = 0; x < pic_.w; x++) o[x] = pic_.get(x, py);
    else for (int x = 0; x < pic_.w; x++) { int g = pic_.gray(x, py); o[x] = g << 12 | g >> 3 << 11 | g << 7 | g >> 2 << 5 | g << 1 | g >> 3; }
  }
}

void Ui::drawSide(const Rect& r) {   // al costado de la imagen de SSTV
  char s[32];
  int x = r.x + 16;
  if (!sstv_) return cv.text(R16, tr(noMemory()), 240, r.y + 90, ORANGE, CENTER, 460);
  bool any = *sstv_->mode();
  cv.text(B22, any ? sstv_->mode() : "SSTV", x, r.y + 30, WHITE, LEFT, r.w - 20);
  cv.text(R16, tr(sstv_->busy() ? T_RECEIVING : any ? T_COMPLETE : T_WAITING), x, r.y + 62, sstv_->busy() ? ORANGE : DIM, LEFT, r.w - 20);
  if (!any) return;
  cv.fill(x, r.y + 84, 200, 6, GREY);
  cv.fill(x, r.y + 84, sstv_->percent() * 2, 6, ORANGE);
  snprintf(s, sizeof s, "%d %%", sstv_->percent());
  cv.text(R16, s, x, r.y + 110, WHITE);
  snprintf(s, sizeof s, "%+d Hz", sstv_->offset());
  cv.text(R16, s, x + 200, r.y + 110, DIM, RIGHT);
}

// ---------- información ----------

int Ui::infoRow(int page, int row, char* l, int ln, char* o, int n) {
  struct F { Text t; Fact f; };
  static const F DEVICE[] = {{T_L_MODEL, FACT_MODEL}, {T_L_MAKER, FACT_MAKER}, {T_L_PARTS, FACT_PARTS}, {T_L_SERIAL, FACT_SERIAL}, {T_L_CPU, FACT_CHIP}, {T_L_FLASH, FACT_FLASH}, {T_L_PANEL, FACT_PANEL}};
  static const F PINS[] = {{T_DISPLAY_SET, FACT_PIN_SPI}, {T_L_LIGHT, FACT_PIN_LIGHT}, {T_L_KNOB, FACT_PIN_KNOB}, {T_L_RESET, FACT_PIN_RESET}, {T_L_MIXER, FACT_PIN_MIXER}, {T_LNA, FACT_PIN_LNA}, {T_L_BATT_PIN, FACT_PIN_BATT},
                           {T_BLUETOOTH, FACT_PIN_BT}, {T_L_DEC, FACT_PIN_DEC}, {T_L_SPEC, FACT_PIN_SPEC}, {T_SOUND, FACT_PIN_BEEP}};
  static const F SOFT_F[] = {{T_L_BUILD, FACT_BUILD}, {T_COUNT, FACT_SDK}, {T_L_CPU, FACT_CPU}, {T_L_HEAP, FACT_HEAP}, {T_L_TEMP, FACT_TEMP}, {T_L_UPTIME, FACT_UPTIME}};
  static const F NET[] = {{T_BATTERY, FACT_BATTERY}, {T_L_CHARGE, FACT_CHARGE}, {T_WIFI, FACT_WIFI}, {T_L_NET, FACT_SSID}, {T_PASSWORD, FACT_AP_KEY}, {T_L_IP, FACT_IP}, {T_L_SIGNAL, FACT_SIGNAL}, {T_COUNT, FACT_MAC}};
  auto name = [&](Text t) { snprintf(l, ln, "%s", tr(t)); };
  auto facts = [&](const F* f, int count, int i) {
    if (i >= count) return 0;
    if (f[i].t == T_COUNT) snprintf(l, ln, "%s", f[i].f == FACT_MAC ? "MAC" : "ESP-IDF"); else name(f[i].t);
    host_.fact(f[i].f, o, n);
    if (f[i].f == FACT_WIFI) snprintf(o, n, "%s", tr((Text)(T_W_OFF + clampi(*o - '0', 0, 4))));
    if (!*o) snprintf(o, n, "-");
    return 1;
  };
  auto khz = [&](int32_t hz) { snprintf(o, n, "%d.%02d kHz", (int)(hz / 1000), (int)(hz / 10 % 100)); };
  *l = *o = 0;
  switch (page) {
    case 0: return facts(DEVICE, 7, row);
    case 1:
      if (row == 0) { snprintf(l, ln, "I2C SDA/SCL"); host_.fact(FACT_PIN_I2C, o, n); return 1; }
      if (row == 12) { snprintf(l, ln, "Si4732 / Si5351"); snprintf(o, n, "0x63 / 0x60"); return 1; }
      return facts(PINS, 11, row - 1);
    case 2:
      if (row == 0) { name(T_L_VERSION); snprintf(o, n, APP_NAME " " APP_VERSION); return 1; }
      return facts(SOFT_F, 6, row - 1);
    case 3:
      switch (row) {
        case 0: name(T_L_FOUND); snprintf(o, n, "%s", tr(st_.ok ? T_ON : T_OFF)); return 1;
        case 1: name(T_L_PART); st_.ok ? snprintf(o, n, "Si47%02d", st_.part) : snprintf(o, n, "-"); return 1;
        case 2: name(T_I_FIRMWARE); st_.ok ? snprintf(o, n, "%c.%c", st_.fwMajor, st_.fwMinor) : snprintf(o, n, "-"); return 1;
        case 3: name(T_L_COMP); st_.ok ? snprintf(o, n, "%c.%c", st_.compMajor, st_.compMinor) : snprintf(o, n, "-"); return 1;
        case 4: name(T_L_REV); st_.ok ? snprintf(o, n, "%c", st_.rev) : snprintf(o, n, "-"); return 1;
        case 5: name(T_L_PATCH); snprintf(o, n, "%04X", st_.patch); return 1;
        default: return 0;
      }
    case 4:
      switch (row) {
        case 0: name(T_L_FREQ); khz(v().hz); return 1;
        case 1: name(T_L_BANDMODE); snprintf(o, n, "%s, %s, VFO %c", band().name, modeName(v().mode, v().hz, v().filter), 'A' + ab_); return 1;
        case 2: name(T_FILTER); snprintf(o, n, "%s", FILTERS[v().mode][v().filter]); return 1;
        case 3: name(T_STEP); stepText(o, n, v().step); return 1;
        case 4: name(T_L_LEVEL); snprintf(o, n, "%d dBµV / %d dB", st_.rssi, st_.snr); return 1;
        case 5: name(T_STEREO); snprintf(o, n, "%s", tr(st_.stereo ? T_ON : T_OFF)); return 1;
        case 6: name(T_L_GAIN); snprintf(o, n, "%s / %d", tr(cfg_[C_AGC] ? T_ON : T_OFF), cfg_[C_ATT]); return 1;
        case 7: name(T_L_SQL); snprintf(o, n, "%d dB", sql_); return 1;
        case 8: name(T_ANT_CAP); snprintf(o, n, "%d", st_.antCap); return 1;
        case 9: name(T_L_MIXER); snprintf(o, n, "%s", tr(st_.mixer ? T_ON : T_OFF)); return 1;
        case 10: name(T_L_CHIPF); khz(st_.chipHz); return 1;
        case 11: name(T_L_LO); st_.mixer ? khz(st_.loHz) : (void)snprintf(o, n, "-"); return 1;
        default: return 0;
      }
    case 5: {
      auto dash = [&](const char* s) { snprintf(o, n, "%s", *s ? s : "-"); };
      switch (row) {
        case 0: name(T_L_NAME); dash(st_.ps); return 1;
        case 1: name(T_L_TYPE); snprintf(o, n, st_.pty ? "PTY %d" : "-", st_.pty); return 1;
        case 2: name(T_L_TIME); st_.rdsTime ? snprintf(o, n, "%02d:%02d UTC", st_.hour, st_.minute) : snprintf(o, n, "-"); return 1;
        case 3: name(T_L_TEXT); dash(""); if (*st_.rt) snprintf(o, n, "%.36s", st_.rt); return 1;
        case 4: if (strlen(st_.rt) > 36) { snprintf(l, ln, " "); snprintf(o, n, "%s", st_.rt + 36); return 1; } return 0;
        default: return 0;
      }
    }
    case INFO_NET: return facts(NET, 8, row);
    case 7: case 8: case 9: {
      int i = (page - 7) * INFO_ROWS + row;
      if (i >= BAND_COUNT) return 0;
      snprintf(l, ln, "%d. %s  %s", i + 1, BANDS[i].name, MODE_NAMES[BANDS[i].mode]);
      snprintf(o, n, "%d - %d kHz", (int)(BANDS[i].min / 1000), (int)(BANDS[i].max / 1000));
      return 1;
    }
    case INFO_SOLAR: {
      static const F A[] = {{T_L_SFI, FACT_SFI}, {T_L_SPOTS, FACT_SPOTS}, {T_L_AK, FACT_AK}, {T_L_DATED, FACT_SOLAR_DATE}};
      static const char* const B[] = {"80 - 40 m", "30 - 20 m", "17 - 15 m", "12 - 10 m"};
      if (row == 9) { host_.fact(FACT_SFI, o, n); if (*o) return 0;
        char e[24] = "";
        host_.fact(FACT_SOLAR_STATE, e, sizeof e);
        if (*e == 'E') snprintf(o, n, tr(T_SOLAR_FAIL), e + 1); else snprintf(o, n, "%s", tr(*e ? T_SOLAR_ASKING : T_SOLAR_NET));
        return 1;
      }
      if (row < 4) return facts(A, 4, row);
      if (row > 7) return 0;
      snprintf(l, ln, "%s", B[row - 4]);
      char c[4] = "";
      host_.fact((Fact)(FACT_HF_80 + row - 4), c, sizeof c);     // dos letras: día y noche
      auto word = [](char x) { return tr(x == 'G' ? T_COND_GOOD : x == 'F' ? T_COND_FAIR : T_COND_POOR); };
      strlen(c) == 2 ? snprintf(o, n, tr(T_COND_DAY), word(c[0]), word(c[1])) : snprintf(o, n, "-");
      return 1;
    }
    default: {
      static const char* const C[][2] = {{APP_NAME, "GPL 3"}, {"PU2CLR SI4735", "Ricardo Lima Caratti"}, {"SSB", "Vadim Afonkin"}, {"LovyanGFX", "lovyan03"}, {"Etherkit Si5351", "Jason Milldrum"}, {"Barlow", "The Barlow Project"}, {"Arduino-ESP32", "Espressif"}};
      if (row >= 7) return 0;
      snprintf(l, ln, "%s", C[row][0]);
      snprintf(o, n, "%s", C[row][1]);
      return 1;
    }
  }
}

// ---------- dibujo ----------

void Ui::drawHead() {
  char s[40];
  bool cursor = now_ / 500 % 2;
  if (pop_ == P_KEY || pop_ == P_TEXT) {
    cv.round(8, 4, 366, 42, rgb(0x14181b));
    const Font& f = pop_ == P_KEY ? N32 : R19;
    const char* t = typed_;
    while (Canvas::width(f, t) > 340) t++;
    if (*t) cv.text(f, t, 20, 25, WHITE);
    else cv.text(R19, tr(pop_ == P_KEY && bed_ >= 0 ? bedRow_ == 2 ? T_FROM : T_TO : pop_ == P_KEY ? T_TYPE_FREQ : password_ ? T_PASSWORD : T_NAME_IT), 26, 25, DIM, LEFT, 330);
    if (cursor) cv.fill(*t ? 22 + Canvas::width(f, t) : 20, 11, 3, 28, ORANGE);
  } else if (pop_ == P_DEC) {
    freqText(s);
    cv.text(B22, s, 12, 25, WHITE);
    if (dec_ == DEC_CW) snprintf(s, sizeof s, "%d WPM  %d Hz", cw_.wpm(), cw_.pitch());
    else if (dec_ == DEC_RTTY) snprintf(s, sizeof s, "45 Bd  170 Hz");
    else if (hell_) snprintf(s, sizeof s, "%d Hz", hell_->pitch());
    else if (fax_) snprintf(s, sizeof s, "%s  IOC %d", fax_->busy() ? tr(T_RECEIVING) : "", fax_->ioc());
    else if (ftx_ && ftScroll_) snprintf(s, sizeof s, tr(T_FT_OLD), ftScroll_);
    else if (ftx_ && ftx_->d->at() < 0) snprintf(s, sizeof s, tr(T_FT_COUNT), ftCount_);
    else if (ftx_ && ftx_->d->locked()) snprintf(s, sizeof s, tr(T_FT_STATE), ftx_->d->at() / 1000 + 1, ftx_->d->slotMs() / 1000 + (dec_ == DEC_FT4), dec_ == DEC_JT65 ? ftCount_ : ftx_->d->decoded());
    else if (ftx_) snprintf(s, sizeof s, "%s", tr(T_FT_HUNT));
    else *s = 0;
    cv.text(R16, s, 370, 25, DIM, RIGHT, isFt() ? 220 : 190);
  } else {
    static const Text T[] = {T_MENU, T_MENU, T_BAND, T_MODE, T_STEP, T_FILTER, T_MENU, T_LANGUAGE, T_SCAN, T_MEMORIES, T_STATIONS, T_PICK_NET, T_MENU, T_MENU, T_MENU, T_MENU, T_EDIT_BAND, T_DECODE, T_BAND};
    Text t = pop_ == P_SET ? GROUP_NAMES[group_] : pop_ == P_INFO ? INFO_TEXT[page_] : T[pop_];
    bool mem = pop_ == P_MEM || pop_ == P_BAND;
    cv.text(mem ? B18 : B22, tr(t), 12, 25, WHITE, LEFT, mem ? 100 : pages() > 1 ? 215 : 360);
    if (mem) {
      bool b = pop_ == P_BAND;
      button({112, 1, 92, 48}, tr(b ? T_EDIT : T_SAVE), nullptr, b && editBands_, false, false, &B15);
      button({204, 1, 88, 48}, tr(b ? T_ORIGINALS : T_DELETE_ONE), nullptr, false, false, false, &B15, (b ? sure_ : erase_) ? DARKRED : 0);
    }
    if (pages() > 1) {
      if (!mem) { snprintf(s, sizeof s, tr(T_PAGE), page_ + 1, pages()); cv.text(R16, s, 260, 25, DIM, CENTER, 64); }
      button({292, 1, 45, 48}, "‹", nullptr, false, false, false, &B22);
      button({337, 1, 45, 48}, "›", nullptr, false, false, false, &B22);
    }
  }
  button({384, 1, 96, 48}, tr(T_CLOSE), nullptr, false, false, false);
}

void Ui::drawRow(const Region& g) {
  const Rect& r = g.r;
  char a[48], b[72];
  int y = r.y + r.h / 2;
  if (pop_ == P_INFO) {
    if (!infoRow(page_, g.i, a, sizeof a, b, sizeof b)) return;
    if (g.i % 2) cv.fill(0, r.y, W, r.h, BAR);
    cv.text(R16, a, 12, y, DIM, LEFT, 180);
    cv.text(R16, b, 200, y, WHITE, LEFT, 276);
    return;
  }
  if (noteRow(g.i, a, sizeof a, b, sizeof b)) {
    bool top = rowCfg(g.i - 1) >= 0;
    if (top) cv.fill(0, r.y, W, 1, GRID);
    cv.text(R19, a, 14, y, top ? ORANGE : *b ? DIM : WHITE, LEFT, *b ? 200 : 456);
    cv.text(R19, b, 220, y, WHITE, LEFT, 256);
    return;
  }
  if (pop_ == P_BED) {
    bandText(g.i, a, sizeof a, b, sizeof b);
    bool sel = sel_ == g.i;
    cv.fill(12, r.y + r.h - 1, 456, 1, GRID);
    cv.text(R19, a, 14, y, WHITE, LEFT, 262);
    if (g.i != 1 && g.i != 4) return button({300, r.y, 176, r.h}, b, nullptr, false, g.i == 5 && !BAND_EDITS[bed_].used, sel, &B18, g.i == 5 && sure_ && sel ? DARKRED : 0);
    button({280, r.y, 50, r.h}, "−", nullptr, false, false, false, &B22);
    button({426, r.y, 50, r.h}, "+", nullptr, false, false, false, &B22);
    if (sel) { cv.round(332, r.y + 2, 92, r.h - 4, ORANGE); cv.round(334, r.y + 4, 88, r.h - 8, edit_ ? rgb(0x7a430c) : BLACK); }
    return cv.text(B18, b, 378, y, WHITE, CENTER, 86);
  }
  int c = rowCfg(g.i);
  if (c < 0) return;
  const Setting& s = SETTING[c];
  bool sel = sel_ == g.i, wide = s.fmt == F_BOOL || s.fmt == F_OPTIONS || s.fmt == F_ACTION;
  cv.fill(12, r.y + r.h - 1, 456, 1, GRID);
  cv.text(R19, tr(s.name), 14, y, WHITE, LEFT, wide ? 270 : 262);
  cfgText((Cfg)c, a, sizeof a);
  if (wide) {
    button({300, r.y, 176, r.h}, a, nullptr, s.fmt == F_BOOL && cfg_[c], false, sel, &B18, s.fmt == F_ACTION && sure_ && sel ? DARKRED : sel && edit_ ? rgb(0x7a430c) : 0);
    return;
  }
  button({280, r.y, 50, r.h}, "−", nullptr, false, false, false, &B22);
  button({426, r.y, 50, r.h}, "+", nullptr, false, false, false, &B22);
  if (sel) { cv.round(332, r.y + 2, 92, r.h - 4, ORANGE); cv.round(334, r.y + 4, 88, r.h - 8, edit_ ? rgb(0x7a430c) : BLACK); }
  cv.text(B18, a, 378, y, WHITE, CENTER, 86);
}
