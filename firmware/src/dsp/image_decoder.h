// Decodificadores que dibujan: SSTV, fax meteorológico y Feld Hell. Reciben audio a 8000 muestras por segundo.
#pragma once
#include <stdint.h>
#include "picture.h"

class FmDemod {   // frecuencia del tono, en Hz, muestra por muestra
 public:
  float feed(int16_t x);
 private:
  static constexpr int N = 17;
  float re_[N] = {}, im_[N] = {}, c_ = 1, s_ = 0, lr_ = 0, li_ = 0;
  int p_ = 0;
};

struct SstvMode {
  const char* name;
  uint8_t vis, kind;                       // kind: orden de los colores
  int16_t w, h;
  float syncAt, sync, period;              // ms desde el comienzo de la línea
  float at[4], len[4];                     // dónde empieza y cuánto dura cada componente
};
extern const SstvMode SSTV_MODES[];
extern const int SSTV_COUNT;
enum : uint8_t { SSTV_GBR, SSTV_RGB, SSTV_R36, SSTV_R72, SSTV_PD };

class SstvDecoder {
 public:
  static constexpr int W = 240, H = 192;
  explicit SstvDecoder(Picture& p) : pic_(p) {}
  void reset();
  void feed(const int16_t* x, int n);
  const char* mode() const { return m_ ? m_->name : ""; }   // el que se está recibiendo o el último
  bool busy() const { return on_; }
  int percent() const { return m_ ? line_ * 100 / m_->h : 0; }
  int offset() const { return offset_; }                    // corrimiento de sintonía, en Hz
 private:
  static constexpr int RING = 9216, BLOCK = 20, HIST = 160, MARGIN = 80;
  void block(float hz);
  void begin(const SstvMode& m, float start);
  float mean(float from, float len) const;                  // muestras; devuelve Hz
  uint8_t level(float hz) const { float v = (hz - 1500 - offset_) * 0.31875f; return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)v; }
  bool sync(float at, float len);
  void line();
  void emit(int y, const uint8_t rgb[][3]);
  Picture& pic_;
  FmDemod fm_;
  uint8_t ring_[RING];
  float hist_[HIST], sum_ = 0;
  uint32_t total_ = 0, blocks_ = 0;
  int inBlock_ = 0, line_ = 0, bad_ = 0, offset_ = 0, lastRow_ = -1;
  const SstvMode* m_ = nullptr;
  float start_ = 0, rate_ = 8;                              // comienzo de la línea y muestras por ms
  uint32_t base_ = 0;                                       // desde dónde se cuenta start_
  uint8_t cr_[W], cb_[W];
  bool on_ = false;
};

class FaxDecoder {   // 120 líneas por minuto
 public:
  static constexpr int W = 480, H = 216;
  explicit FaxDecoder(Picture& p) : pic_(p) {}
  void reset();
  void feed(const int16_t* x, int n);
  void start(int ioc = 0);
  void stop() { on_ = false; }
  bool busy() const { return on_; }
  int ioc() const { return ioc_; }
  void align(int x) { shift_ = (shift_ + x) % W; pic_.rotateLeft(x); phased_ = -1; }   // esa columna pasa a ser el borde
 private:
  void line();
  void flush();
  Picture& pic_;
  FmDemod fm_;
  static constexpr int LINE = 4000;                          // muestras por línea
  float goer_[3][2] = {}, first_ = 0;
  uint16_t acc_[W];
  float col_ = 0;
  int cell_ = 0, nCell_ = 0, n_ = 0, ioc_ = 576, shift_ = 0, y_ = 0, tone_ = 0, toneWas_ = 0, whites_ = 0, phased_ = 0, mark_ = 0;
  uint8_t now_[W];
  float rows_ = 0;
  int sums_ = 0;
  bool on_ = false;
};

class HellDecoder {   // Feld Hell: 17,5 columnas por segundo, 14 puntos de alto, cada letra se ve dos veces
 public:
  static constexpr int W = 480, H = 216, ROW = 72, DOTS = 14;
  explicit HellDecoder(Picture& p) : pic_(p) {}
  void reset();
  void feed(const int16_t* x, int n);
  int pitch() const { return 500 + best_ * 50; }
 private:
  static constexpr int TONES = 15;
  Picture& pic_;
  float s1_[TONES], s2_[TONES], avg_[TONES], ph_, re_, im_, peak_, floor_, due_;
  int n_, count_, best_, dot_, x_, y_;
};
