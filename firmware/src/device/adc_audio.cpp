#include "adc_audio.h"
#include <esp_timer.h>
#include <math.h>
#include "../dsp/fft.h"

bool AdcAudio::begin(int scopePin, int decoderPin, int battPin, int chargePin) {
  int pins[4] = {scopePin, decoderPin, battPin, chargePin};
  memset(map_, 255, sizeof map_);
  adc_continuous_handle_cfg_t hc = {};
  hc.max_store_buf_size = 8192;
  hc.conv_frame_size = 1024;
  if (adc_continuous_new_handle(&hc, &h_) != ESP_OK) return false;
  adc_digi_pattern_config_t p[4] = {};
  for (int i = 0; i < 4; i++) {
    adc_unit_t u;
    adc_channel_t c;
    if (adc_continuous_io_to_channel(pins[i], &u, &c) != ESP_OK || u != ADC_UNIT_1) return false;
    map_[c] = i;
    p[i].atten = ADC_ATTEN_DB_12;
    p[i].channel = c;
    p[i].unit = ADC_UNIT_1;
    p[i].bit_width = 12;
  }
  adc_cali_line_fitting_config_t k = {};
  k.unit_id = ADC_UNIT_1;
  k.atten = ADC_ATTEN_DB_12;
  k.bitwidth = ADC_BITWIDTH_12;
  k.default_vref = 1100;                                // para los ESP32 que no traen el valor de fábrica
  if (adc_cali_create_scheme_line_fitting(&k, &cal_) != ESP_OK) cal_ = nullptr;
  adc_continuous_config_t c = {};
  c.pattern_num = 4;
  c.adc_pattern = p;
  c.sample_freq_hz = RATE * 4;
  c.conv_mode = ADC_CONV_SINGLE_UNIT_1;
  c.format = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
  return adc_continuous_config(h_, &c) == ESP_OK && adc_continuous_start(h_) == ESP_OK;
}

int AdcAudio::mv(float r) const {   // el conversor del ESP32 no arranca en cero: con una regla de tres da medio volt de menos en la batería
  int v = 0;
  if (r < 1) return 0;
  return cal_ && adc_cali_raw_to_voltage(cal_, (int)r, &v) == ESP_OK ? v : (int)(142 + r * 0.806f);
}

void AdcAudio::add(int ch, int v) {
  if (ch >= 2) { raw_[ch] += (v - raw_[ch]) * 0.0005f; return; }
  mean_[ch] += (v - mean_[ch]) * 0.001f;               // saca la tensión continua
  float x = v - mean_[ch];
  power_[ch] += (x * x - power_[ch]) * 0.0001f;
  if (ch == 0) { ring_[w_ % RING] = (int16_t)(x * 8); w_ = w_ + 1; }
  if (recOn_) { if (ch) seen_ = seen_ + 1; if (v < 8 || v > 4087) clip_[ch] = clip_[ch] + 1; }
  float y;
  if (!pace_[ch].add(x, meter_.rate(), y)) return;
  y *= 15;
  int16_t s = y > 32767 ? 32767 : y < -32768 ? -32768 : (int16_t)y;
  if (ch == tap_) { dig_[dw_ % OUT] = s; dw_ = dw_ + 1; }
  if (ch == 0) { other_ = s; return; }
  if (!recOn_) return;
  if (rw_ - rr_ >= REC) { lost_ = lost_ + 1; return; }
  rec_[rw_ % REC * 2] = other_;
  rec_[rw_ % REC * 2 + 1] = s;
  rw_ = rw_ + 1;
}

void AdcAudio::work() {
  static uint8_t b[1024];
  uint32_t n = 0;
  if (!h_ || adc_continuous_read(h_, b, sizeof b, &n, 100) != ESP_OK) { delay(5); return; }
  int got = 0;
  for (uint32_t i = 0; i + 1 < n; i += 2) {
    auto* s = reinterpret_cast<adc_digi_output_data_t*>(b + i);
    uint8_t ch = s->type1.channel < 10 ? map_[s->type1.channel] : 255;
    if (ch < 4) add(ch, s->type1.data);
    got += ch == 0;
  }
  meter_.add(got, esp_timer_get_time());
  // Medido en una ATS25 Ultra: la pata del decodificador recorta con volumen 42 y es muda con 30, así que sirve para CW
  // pero no para FT8. La del espectro llega limpia. La otra queda para equipos donde la del espectro no traiga nada.
  tap_ = power_[0] < 25 && power_[1] > 2500;
}

bool AdcAudio::record() {
  if (recOn_) return false;
  if (!rec_) rec_ = (int16_t*)malloc(REC * 4);
  if (!rec_) return false;
  rw_ = 0; rr_ = 0; lost_ = 0; seen_ = 0; clip_[0] = 0; clip_[1] = 0;
  recOn_ = true;
  return true;
}

int AdcAudio::recorded(int16_t* o, int max) {
  int n = 0;
  for (; n < max && rr_ != rw_; n++, rr_ = rr_ + 1) memcpy(o + n * 2, rec_ + rr_ % REC * 2, 4);
  return n;
}

void AdcAudio::recordEnd() {
  if (!recOn_) return;
  recOn_ = false;
  delay(20);                                           // que la otra tarea termine con la muestra que tenía
  free(rec_);
  rec_ = nullptr;
}

void AdcAudio::spectrum(uint8_t* out, int n, int topKHz) {
  int k = topKHz > 8 ? 1 : topKHz > 4 ? 2 : 4;         // con menos ancho, más detalle
  int len = k * 512 > RING - 256 ? (RING - 256) / k : 512;
  uint32_t end = w_;
  for (int i = 0; i < 512; i++) {
    float v = 0;
    if (i < len) {
      for (int j = 0; j < k; j++) v += ring_[(end - (uint32_t)((len - i) * k) + j) % RING];
      v = v / k * (0.5f - 0.5f * cosf(2 * (float)M_PI * i / len));
    }
    re_[i] = v;
    im_[i] = 0;
  }
  fft512(re_, im_);
  float bin = meter_.rate() / k / 512, most = 0;
  for (int i = 0; i < n; i++) {
    float f = (i + 0.5f) * topKHz * 1000 / n / bin;
    if (f > 255) f = 255;                              // la última columna caía fuera de lo medido y salía cualquier valor
    int a = f < 254 ? (int)f : 254;
    float m0 = re_[a] * re_[a] + im_[a] * im_[a], m1 = re_[a + 1] * re_[a + 1] + im_[a + 1] * im_[a + 1];
    float db = 10 * log10f(m0 + (m1 - m0) * (f - a) + 1);
    if (db > most) most = db;
    float v = (db - (top_ - 55)) / 55;                 // 55 dB de alto
    out[i] = v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255);
  }
  float want = most > 90 ? most : 90;                  // el tope se acomoda solo
  top_ += (want - top_) * (want > top_ ? 0.5f : 0.02f);
}

void AdcAudio::wave(int8_t* out, int n) {
  uint32_t end = w_;
  int span = RATE * 24 / 1000, big = 200;              // 24 ms en pantalla
  uint32_t at = end - span - 256;
  for (int i = 0; i < 250; i++) if (ring_[(at + i) % RING] < 0 && ring_[(at + i + 1) % RING] >= 0) { at += i; break; }   // arranca en un cruce, para que quede quieto
  for (int i = 0; i < span; i++) { int v = abs(ring_[(at + i) % RING]); if (v > big) big = v; }
  for (int i = 0; i < n; i++) out[i] = ring_[(at + i * span / n) % RING] * 120 / big;
}

int AdcAudio::decoder(int16_t* out, int max) {
  uint32_t w = dw_;
  if (w - dr_ > OUT - 256) dr_ = w - 1024;
  int n = 0;
  while (n < max && dr_ != w) out[n++] = dig_[dr_++ % OUT];
  return n;
}
