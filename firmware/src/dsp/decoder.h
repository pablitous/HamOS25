// Decodificadores de texto. Reciben audio a 8000 muestras por segundo y entregan letras.
#pragma once
#include <stdint.h>

struct TextSink { virtual void put(char c) = 0; virtual ~TextSink() {} };

class CwDecoder {
 public:
  void reset();
  void feed(const int16_t* x, int n, TextSink& out);
  int wpm() const { return dit_ > 0 ? (int)(1200 / dit_ + 0.5f) : 0; }
  int pitch() const { return 400 + best_ * STEP; }
 private:
  static constexpr int TONES = 13, STEP = 50, BLOCK = 64;   // bloques de 8 ms, tonos de 400 a 1000 Hz
  void block(TextSink& out);
  void element(float ms);
  void letter(TextSink& out);
  float s1_[TONES], s2_[TONES], avg_[TONES], peak_, floor_, dit_;
  int n_, best_, run_, len_, code_;
  bool on_, spaced_;
};

class RttyDecoder {   // 45,45 baudios, 170 Hz entre tonos
 public:
  void reset();
  void feed(const int16_t* x, int n, TextSink& out);
  bool inverted = false;
  int center = 2210;
 private:
  static constexpr int BIT = 176;   // muestras por bit a 8000 Hz
  float re_[2], im_[2], hist_[2][2][BIT], ph_[2];
  int pos_, wait_, bit_, code_, idle_;
  bool figs_;
};
