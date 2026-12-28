// FT8 y FT4. Escucha un turno entero (15 o 7,5 segundos), busca las señales y entrega los mensajes.
// El trabajo pesado va de a poco en work(), para no frenar la pantalla.
#pragma once
#include <stdint.h>

struct FtxMessage {
  int32_t ms;        // hora UTC del turno, en milisegundos del día, o -1 si no se sabe
  int16_t snr, hz;
  int16_t dt;        // centésimas de segundo de diferencia con el reloj
  char text[36];
};
struct FtxSink { virtual void message(const FtxMessage& m) = 0; virtual ~FtxSink() {} };

struct SlotDecoder {   // lo que FT8, FT4 y JT65 tienen en común
  virtual void feed(const int16_t* x, int n, uint32_t ms, bool exact) = 0;
  virtual bool work(FtxSink& out) = 0;
  virtual int weight() const = 0;
  virtual int slotMs() const = 0;
  virtual int at() const = 0;
  virtual bool locked() const = 0;
  virtual int decoded() const = 0;
  virtual ~SlotDecoder() {}
};

class FtxDecoder : public SlotDecoder {
 public:
  ~FtxDecoder() override { end(); }
  bool begin(bool ft4, bool small);               // small: la mitad de memoria, con algo menos de alcance
  void feed(const int16_t* x, int n, uint32_t ms, bool exact) override;   // audio a 8000 muestras por segundo. ms: hora UTC del día si es exacta; si no, cualquier reloj que avance
  bool work(FtxSink& out) override;                        // un pedacito de trabajo; true si queda más
  int slotMs() const override { return slot_; }
  int at() const override { return at_; }                  // milisegundos dentro del turno
  int weight() const override { return stage_ == TRY ? 2 : 1; }   // cuánto cuesta el próximo pedacito
  bool busy() const { return stage_ != IDLE; }
  bool locked() const override { return trust_ || found_; }   // si sabe cuándo empieza cada turno
  int decoded() const override { return last_; }           // mensajes del último turno
 private:
  static constexpr int L = 4, TAPS = 24, MAX_ROWS = 270, SPARE = 20, CANDS = 90, SEEN = 48;
  enum Stage : uint8_t { IDLE, SEARCH, TRY };
  struct Cand { int16_t score, t, f; };           // t en medios símbolos, f en subdivisiones de tono
  void end();
  void row();
  void fft(float* x, int n) const;
  float sine(int k) const;                        // sen(2 pi k / fft_)
  int level(int r, int f) const;                  // en medios dB sobre el ruido
  int score(int t, int f) const;
  bool attempt(const Cand& c, FtxSink& out);
  bool solve(uint8_t* bits);
  void finish();
  int memory() const { return rows_ + SPARE; }

  bool ft4_ = false, trust_ = false, taking_ = false, found_ = false;
  int slot_ = 15000, fft_ = 0, hop_ = 0, osr_ = 2, bins_ = 0, first_ = 0, rows_ = 0, tones_ = 8, down_ = 5;
  uint8_t* mag_[MAX_ROWS] = {};
  int16_t* hist_ = nullptr;
  float *work_ = nullptr, *sin_ = nullptr;
  float taps_[L][TAPS], in_[TAPS * 2];
  int inAt_ = 0, phase_ = 0, fill_ = 0, n_ = 0, base_ = 0;   // base_: fila donde empezó el turno que se escucha
  int32_t at_ = 0, corr_ = 0, start_ = -1, slotStart_ = -1;
  float noise_ = 0;
  Stage stage_ = IDLE;
  int read_ = 0, pos_ = 0, done_ = 0, last_ = 0, total_ = 0, miss_ = 0, dts_ = 0, dtSum_ = 0;
  Cand cand_[CANDS];
  int cands_ = 0;
  uint16_t seen_[SEEN];
  Cand hit_[SEEN];
  float llr_[174], tov_[174][3], toc_[83][7];
};
