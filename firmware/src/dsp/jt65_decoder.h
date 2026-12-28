// JT65. De cada instante guarda solo los picos más fuertes, así entra en la memoria, y busca las señales
// a medida que llegan: no necesita saber la hora.
#pragma once
#include "ftx_decoder.h"

class Jt65Decoder : public SlotDecoder {
 public:
  ~Jt65Decoder() override { end(); }
  bool begin(int spacing = 1);                    // separación de tonos: 1 = JT65A, el de HF; 2 = JT65B
  void feed(const int16_t* x, int n, uint32_t ms, bool exact) override;
  bool work(FtxSink& out) override;
  int weight() const override { return 4; }
  int slotMs() const override { return 60000; }
  int at() const override { return at_; }         // -1 si no se sabe la hora
  bool locked() const override { return true; }
  int decoded() const override { return count_; }

  static void encode(const char* text, uint8_t tones[126]);   // para el simulador y las pruebas: "CQ LU1ABC GF05" o texto libre
  static void unpack(const uint8_t dat[12], char* text, int n);
  static int solve(uint8_t cw[63], const uint8_t* erased, int n);   // Reed-Solomon; símbolos corregidos, o -1

 private:
  static constexpr int N = 2048, FIRST = 148, SEGS = 12, SEG = 156, BINS = SEGS * SEG, PEAKS = 6, ROWS = 252, CHUNK = 36, SPAN = 251, PH = 32, TAPS = 24, CANDS = 24, OLD = 32;
  struct Peak { uint8_t bin, level; };            // nivel en medios dB sobre el ruido; 0 = nada
  struct Cand {
    int16_t f, score;
    uint8_t age, tries;                           // tries: 0 si todavía puede mejorar
    uint32_t row;
    uint8_t sym[63], level[63], margin[63];
  };
  struct Done { uint32_t row; int16_t f, score; char text[24]; };
  void end();
  void row();
  void search();
  void grab(Cand& c, uint32_t start, int f, int score);
  bool attempt(Cand& c, FtxSink& out);
  Peak* peaks(uint32_t r) { r %= ROWS; return mem_[r / CHUNK] + r % CHUNK * SEGS * PEAKS; }

  int spacing_ = 1;
  Peak* mem_[ROWS / CHUNK] = {};                  // en partes: es más fácil encontrar lugar
  int16_t *hist_ = nullptr, *score_ = nullptr;    // score_ usa el lugar de work_, que queda libre después de cada renglón
  float *work_ = nullptr, *sin_ = nullptr, *taps_ = nullptr;
  float in_[TAPS * 2], noise_[SEGS];
  int inAt_ = 0, fill_ = 0, phase_ = 0, at_ = -1, count_ = 0;
  uint32_t rows_ = 0, seed_ = 1, now_ = 0;
  bool exact_ = false;
  Cand* cand_ = nullptr;
  Done done_[OLD];
  int dones_ = 0;
};
