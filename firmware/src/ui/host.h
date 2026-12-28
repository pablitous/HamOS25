// Lo que la interfaz le pide al equipo, aparte de la radio. Ninguna función puede hacer esperar a la pantalla.
#pragma once
#include <stdint.h>

enum Fact : uint8_t { FACT_MODEL, FACT_MAKER, FACT_PARTS, FACT_SERIAL, FACT_BUILD, FACT_CHIP, FACT_SDK, FACT_CPU, FACT_FLASH, FACT_TEMP, FACT_HEAP,
                      FACT_UPTIME, FACT_PANEL, FACT_WIFI, FACT_SSID, FACT_IP, FACT_AP_KEY, FACT_SIGNAL, FACT_MAC, FACT_BATTERY, FACT_CHARGE,
                      FACT_PIN_I2C, FACT_PIN_RESET, FACT_PIN_KNOB, FACT_PIN_BATT, FACT_PIN_BEEP, FACT_PIN_LIGHT, FACT_PIN_DEC, FACT_PIN_SPEC, FACT_PIN_LNA,
                      FACT_PIN_BT, FACT_PIN_SPI, FACT_PIN_MIXER,
                      FACT_SFI, FACT_SPOTS, FACT_AK, FACT_HF_80, FACT_HF_30, FACT_HF_17, FACT_HF_12, FACT_SOLAR_DATE, FACT_SOLAR_STATE, FACT_CLOCK, FACT_RTC, FACT_AUDIO, FACT_COUNT };

// FACT_WIFI: '0' apagado, '1' conectando, '2' conectado, '3' red propia, '4' no se pudo.
// FACT_SOLAR_STATE: vacío si no hay red, '1' pidiendo, 'E' y el motivo si falló.
// FACT_CLOCK: de dónde salió la hora. '0' no hay, '1' a mano, '2' RDS, '3' internet, '4' reloj con pila.
// FACT_AUDIO: nivel que llega al decodificador (décimas) y muestras por segundo medidas; vacío si no se mide.
// FACT_RTC: nombre del reloj con pila, vacío si la radio no tiene.
struct Host {
  // Se recuerda al apagar.
  virtual int room() { return 1 << 30; }                        // bytes libres
  virtual int get(const char* key, int def) = 0;
  virtual void set(const char* key, int v) = 0;
  virtual bool load(const char* key, void* p, int n) = 0;
  virtual void save(const char* key, const void* p, int n) = 0;
  virtual void wipe() = 0;                              // borra todo lo guardado

  virtual void fact(Fact f, char* out, int n) = 0;      // dato para las pantallas de información
  virtual void brightness(int pct) = 0;                 // 0 apaga la luz
  virtual void beep(int ms) = 0;
  virtual void rotate(bool upsideDown) = 0;
  virtual void knob(bool reversed, int steps) = 0;
  virtual void bluetooth(int mode) = 0;                 // 0 apagado, 1 a auriculares, 2 como parlante
  virtual void wifi(int mode) = 0;                      // 0 apagado, 1 a una red, 2 red propia
  virtual void wifiJoin(const char* ssid, const char* pass) = 0;
  virtual void wifiScan() = 0;
  virtual int wifiFound(int i, char* out, int n) = 0;   // cantidad de redes (-1 = buscando) y el nombre de la número i
  virtual void clock(bool automatic) = 0;               // si se pone en hora sola por internet
  virtual bool exactTime(uint32_t& ms) { (void)ms; return false; }   // hora UTC en milisegundos del día, solo si es exacta
  virtual void setClock(int utcMinutes, bool rds) = 0;  // a mano o con el RDS
  virtual void calibrateTouch() = 0;
  virtual void restart() = 0;
  virtual ~Host() {}
};
