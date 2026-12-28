// El conversor del ESP32 no entrega exactamente las muestras por segundo que se le piden. Los decodificadores
// necesitan 8000 justas: acá se mide cuántas llegan y se corrige.
#pragma once
#include <stdint.h>

class RateMeter {
 public:
  explicit RateMeter(float asked) : rate_(asked) {}
  float rate() const { return rate_; }
  bool sure() const { return sure_; }
  void add(int samples, int64_t us) {                    // cuántas llegaron desde el último aviso, y la hora
    if (!from_) { from_ = mark_ = us; return; }
    n_ += samples;
    part_ += samples;
    if (us - mark_ < 1000000) return;
    float now = part_ * 1e6f / (us - mark_), all = n_ * 1e6f / (us - from_);
    // Cuanto más mide, más fino. Si una medida no coincide con el promedio se la saltea; dos seguidas, empieza de nuevo.
    if (now < all * .985f || now > all * 1.015f) {
      n_ -= part_;
      from_ += us - mark_;
      if (++odd_ > 1 || n_ <= 0) { from_ = us; n_ = 0; odd_ = 0; }
    } else { odd_ = 0; rate_ = all; sure_ = true; }
    mark_ = us;
    part_ = 0;
  }
 private:
  volatile float rate_;
  volatile bool sure_ = false;
  int64_t from_ = 0, mark_ = 0, n_ = 0;
  int part_ = 0, odd_ = 0;
};

class To8000 {   // promedia las muestras que entran en cada 1/8000 de segundo, repartiendo la que cae en el borde
 public:
  bool add(float x, float rate, float& out) {
    float w = 8000 / rate;
    at_ += w;
    if (at_ < 1) { sum_ += x * w; return false; }
    at_ -= 1;
    out = sum_ + x * (w - at_);
    sum_ = x * at_;
    return true;
  }
 private:
  float at_ = 0, sum_ = 0;
};
