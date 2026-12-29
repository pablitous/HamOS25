// Interfaz completa. No sabe nada del equipo: recibe toques, perilla y hora, y dibuja en un Sink.
#pragma once
#include "../dsp/decoder.h"
#include "../dsp/ftx_decoder.h"
#include "../dsp/jt65_decoder.h"
#include "../dsp/image_decoder.h"
#include "../radio/radio.h"
#include "canvas.h"
#include "host.h"
#include "lang.h"
#include "settings.h"

#define APP_NAME "HamOS 25"
#define APP_VERSION "0.8.5"
#ifndef APP_URL
#define APP_URL ""                       // dirección del proyecto en la pantalla de inicio: la pone GitHub al compilar
#endif

class Ui : TextSink, FtxSink {
 public:
  static constexpr int W = 480, H = 320;
  Ui(Radio& r, Host& h) : radio_(r), host_(h) {}
  ~Ui() { setDecoder(DEC_OFF); }
  void begin(uint32_t now);
  void tick(uint32_t now, Sink& out);    // actualiza y dibuja solo lo que cambió
  void capture(Sink& out);               // pantalla entera, sin avisos ni destello
  bool live(LiveSink& out);              // manda un pedazo que cambió; false si ya está todo al día
  void liveRefresh() { liveLayout_ = 0; }
  bool capturePart(int i, Sink& out);    // un pedazo por vez; false cuando ya no hay más
  bool takeShot() { bool s = shot_; shot_ = false; return s; }   // hay que guardar una captura
  void shotSaved() { flashAt_ = now_ + 140; say(tr(T_SHOT_OK)); }

  void tap(int x, int y);
  void hold(int x, int y);               // toque largo; donde no significa nada vale como uno corto
  void touch(bool down, int x, int y);   // dedo apoyado o levantado: decide si el toque es corto o largo
  void turn(int d);
  void button(bool down);                // pulsador de la perilla
  void type(char c);                     // teclado de la computadora
  void clock(int utcMinutes) { utc_ = utcMinutes; }   // -1 si no se sabe
  void battery(int pct, int mv) { batt_ = pct; battMv_ = mv; }

  // Control desde la web de la radio
  bool remoteTune(int32_t hz) { wake(); pop_ = NONE; return recall(hz, v().mode, false); }
  bool remoteMode(int m);
  void remoteVolume(int vol) { vol_ = vol < 0 ? 0 : vol > 63 ? 63 : vol; radio_.volume(vol_); }
  void openDecoder(Decode d) { wake(); dec_ = d; open(P_DEC); }
  int32_t hz() const { return vfo_[ab_].hz; }
  Mode mode() const { return vfo_[ab_].mode; }
  bool steady() const { return !splash_ && !ringing_ && !msgAt_ && pop_ != P_INFO; }   // nada en pantalla cambia solo (para las pruebas)
  uint32_t (*millisNow)() = nullptr;     // reloj real, para medir cuánto trabaja el decodificador; sin él trabaja una cantidad fija
  int volume() const { return vol_; }
  const RadioStatus& status() const { return st_; }
  Canvas cv;
  static const int MEMORY_BYTES, STATE_BYTES, OLD_STATE_BYTES;   // tamaño de lo que se guarda

 private:
  enum Pop : uint8_t { NONE, P_KEY, P_BAND, P_MODE, P_STEP, P_FILTER, P_MENU, P_LANG, P_SCAN, P_MEM, P_STA, P_NET, P_TEXT, P_SET, P_INFO, P_DEC, P_BED, P_DECS, P_FTS };
  enum Panel : uint8_t { AUDIO, BAND, SCOPE, NEEDLE, PANELS };
  enum Knob : uint8_t { TUNE, VOL, SQL };
  enum Scan : uint8_t { S_OFF, S_UP, S_DOWN, S_BAND, S_MEM };
  enum Kind : uint8_t { K_FILL, K_MODE, K_FILTER, K_STEP, K_AGC, K_VOL, K_STATUS, K_VFO, K_FREQ, K_SCALE, K_METER, K_TITLE, K_SPEC, K_FALL, K_AXIS, K_WAVE,
                        K_BOTTOM, K_HEAD, K_CELL, K_ROW, K_LINE, K_DECBTN, K_PIC, K_SIDE, K_NEEDLE, K_SPLASH };
  struct Region { Rect r; Kind kind; uint8_t i; };
  struct Vfo { int32_t hz, step; uint8_t band; Mode mode; uint8_t filter, pad; };
  struct Memory { int32_t hz, step; Mode mode; uint8_t filter; char name[14]; };
  struct Cell { char s[24]; char sub[20]; bool on, dim; };
  template <int N> struct SavedFor { uint32_t size; Vfo vfo[2]; int32_t last[N]; Mode mode[N]; uint8_t ab, vol, sql, panel, big; };
  using Saved = SavedFor<BAND_COUNT>;
  using OldSaved = SavedFor<OLD_BAND_COUNT>;
  bool loadState(Saved& s);

  Vfo& v() { return vfo_[ab_]; }
  const Band& band() { return BANDS[v().band]; }
  void apply();
  void reset();
  void leaveBand();
  void setBand(int i);
  void nextBand(int d);
  bool recall(int32_t hz, Mode m, bool force);
  void tuneTo(int32_t hz);
  void say(const char* s);
  bool wake();                           // true si el toque solo sirvió para despertar la pantalla
  void open(Pop p);
  void back();
  void apply(Cfg c);
  void change(int row, int d);
  void act(Cfg c);
  int rowCfg(int row);                   // ajuste que va en esa fila, -1 si no hay
  void cfgText(Cfg c, char* o, int n);
  int count();                           // cosas de la lista abierta
  int perPage();
  int pages() { int p = perPage(), n = count(); return n <= p ? 1 : (n + p - 1) / p; }
  int cells();                           // las que entran en esta página
  void turnPage(int d);
  Cell cell(int i);
  void pick(int i);
  void menuPick(int i);
  void keyPad(int i);
  void keyText(int i);
  const char* textKey(int i);
  void textDone();
  void enter(int mul);
  void volumeTap();
  void swapVfo();
  void toggleAgc();
  void press();
  void startScan(Scan s);
  void scan();
  void nextPoint();
  void alarm();
  void keep();                           // guarda frecuencia y volumen cuando quedan quietos
  int memFree();
  int memAt(int n);                      // la n-ésima memoria ocupada
  void saveMem();
  void bandChanged(int i);               // la banda i tiene otros límites
  void bandAct(int row);
  void bandChange(int row, int d);
  BandEdit& bandEdit();                  // empieza a editar bed_
  void bandSave();
  void bandText(int row, char* a, int an, char* b, int bn);
  void muteNow();
  bool noteRow(int row, char* a, int an, char* b, int bn);
  void put(char c) override;             // letra decodificada
  void decode();
  void setDecoder(Decode d);             // DEC_OFF libera la memoria
  void message(const FtxMessage& m) override;
  Text noMemory() const { return cfg_[C_WIFI] ? T_NO_MEMORY : T_NO_MEMORY2; }
  bool isFt() const { return dec_ >= DEC_FT8; }
  SlotDecoder* slotDecoder();             // el de dec_, nullptr si no entra en la memoria
  void ftBand(bool next);                // a la frecuencia de FT8, FT4 o JT65 más cercana, o a la siguiente
  void ftTune(int32_t hz);
  const int32_t* ftBands(int& n) const;
  int ftNear();                          // la más cercana a donde está sintonizada
  const FtxMessage* ftLine(int i) const; // el que va en esa fila, nullptr si no hay
  bool ftAudio(int& level, int& rate);
  bool holdable(int x, int y) const { return pop_ == P_DEC && y >= 272 && x < (isFt() ? 240 : 120); }   // el modo y, en FT8 y parecidos, la banda
  int pressX_ = 0;
  uint32_t pressAt_ = 0;                 // cuándo pasa a ser largo el toque que está en curso
  bool battV_ = false;                   // al lado de la hora, voltaje en vez de porcentaje
  int ftLevel_ = 0, ftRate_ = 0;         // audio que llega, para mostrarlo mientras no hay mensajes
  uint32_t ftAt_ = 0;
  void drawFtLine(const Rect& r, int i);
  bool drawsPicture() const { return dec_ >= DEC_HELL && dec_ <= DEC_FAX; }
  void drawPicture(const Rect& r);
  void drawSide(const Rect& r);
  int infoRow(int page, int row, char* label, int ln, char* value, int vn);   // 0 si no hay fila
  void localTime(int& h, int& m);
  int points() const;
  int32_t span();                        // Hz a cada lado en el barrido
  void sample();
  void sweep();
  void autoLevel();                      // el ruido de fondo queda abajo y las señales se destacan
  void shiftFall();                      // corre la cascada de audio lo que se movió la perilla
  void sweepRange();
  uint8_t sweepShade(uint8_t l) const { int s = (l - sweepLo_) * 255 / (sweepHi_ - sweepLo_); return s < 0 ? 0 : s > 255 ? 255 : s; }
  int sweepLo_ = 0, sweepHi_ = 255;      // lo que ocupa todo el alto en la banda por barrido
  float floor_ = -1;                     // ruido de fondo del audio, de 0 a 255
  int32_t fallHz_ = 0, fallRest_ = 0;
  void palette();

  void layout();
  void add(int x, int y, int w, int h, Kind k, int i = 0) { if (nReg_ < MAX_REG) reg_[nReg_++] = {{(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h}, k, (uint8_t)i}; }
  uint32_t key(const Region& g);
  void draw(const Region& g);
  void push(const Region& g, Rect r, Sink& out);
  void button(const Rect& b, const char* s, const char* sub, bool on, bool dim, bool focus, const Font* f = nullptr, uint16_t bg = 0);
  void freqText(char* out);
  int freqLeft(const char* s, int& digit, int& dot);
  void drawHead();
  void drawFreq();
  void drawRow(const Region& g);
  void drawSpectrum(const Rect& r);
  void drawFall();
  void drawAxis(const Rect& r);
  void drawWave(const Rect& r);
  void drawMeter(const Rect& r);
  void drawNeedle(const Rect& r);
  void drawSplash(const Region& g);
  void splashRow(int i, char* a, int an, char* b, int bn);
  void limits();                         // FM y onda media según la región

  static constexpr int MAX_REG = 60, COLS = 230, ROWS = 64, BROWS = 24, BCOLS = 100, MEMS = 60, LINES = 7, LINE = 72;
  Radio& radio_;
  Host& host_;
  uint32_t now_ = 0, nextAt_ = 0, msgAt_ = 0, flashAt_ = 0, knobAt_ = 0, downAt_ = 0, sweptAt_ = 0, frame_ = 0, inputAt_ = 0, holdAt_ = 0, keepAt_ = 0,
           sleepAt_ = 0, ringAt_ = 0, statusAt_ = 0, decAt_ = 0;
  Vfo vfo_[2];
  int32_t last_[BAND_COUNT];             // última frecuencia de cada banda
  Memory mem_[MEMS];
  int16_t cfg_[CFG_COUNT];
  uint8_t ab_ = 0;
  Pop pop_ = NONE;
  Panel panel_ = AUDIO;
  Knob knob_ = TUNE;
  Scan scan_ = S_OFF;
  Group group_ = G_RX;
  bool big_ = false, mute_ = false, down_ = false, sweeping_ = false, swept_ = false, shot_ = false, clean_ = false, dark_ = false, ringing_ = false,
       edit_ = false, erase_ = false, caps_ = true, symbols_ = false, password_ = false, sure_ = false;
  static constexpr int SPLASH_MS = 3500;
  uint32_t splashAt_ = 0;                // hasta cuándo se ve la pantalla de inicio
  bool splash_ = false, fromMenu_ = false, editBands_ = false, liveFallOk_ = false;
  int bed_ = -1, bedRow_ = 0, liveI_ = 0;
  uint32_t liveLayout_ = 0, liveFall_ = 0, liveFallKey_ = 0, falls_ = 0, liveKey_[MAX_REG];
  int vol_ = 42, sql_ = 0, sel_ = 0, page_ = 0, spanI_ = 0, utc_ = -1, batt_ = 80, battMv_ = 3960, scanI_ = 0, rang_ = -1;
  int32_t scanFrom_ = 0;
  char typed_[64] = "", msg_[64] = "", ssid_[33] = "", label_[24] = "";
  uint32_t msgId_ = 0, shownMsg_ = 0, keepKey_ = 0;
  RadioStatus st_;

  uint8_t level_ = 0;
  float held_ = 0;
  uint8_t spec_[COLS], fall_[ROWS][COLS];
  uint8_t bspec_[BCOLS], bpeak_[BCOLS], bfall_[BROWS][BCOLS];
  int8_t wave_[COLS];
  int head_ = 0, bhead_ = 0, si_ = 0;
  int32_t center_ = 0;

  CwDecoder cw_;
  RttyDecoder rtty_;
  Picture pic_;
  SstvDecoder* sstv_ = nullptr;          // solo existen mientras se usan
  FaxDecoder* fax_ = nullptr;
  HellDecoder* hell_ = nullptr;
  struct Ftx { SlotDecoder* d = nullptr; ~Ftx() { delete d; } static constexpr int KEEP = 60; FtxMessage list[KEEP]; };
  Ftx* ftx_ = nullptr;
  int ftCount_ = 0, ftScroll_ = 0;       // recibidos en total y cuántos se retrocedió con la perilla
  Decode dec_ = DEC_CW;
  char lines_[LINES][LINE];
  int line_ = 0;

  Region reg_[MAX_REG];
  uint32_t last_key_[MAX_REG];
  int nReg_ = 0;
  uint32_t layoutKey_ = 0, factsAt_ = 0, factsInput_ = 0;
  char shown_[16] = "";
  uint16_t pal_[256];
};
