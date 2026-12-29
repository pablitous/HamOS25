// Arranque en la radio. Reparte el trabajo: pantalla, toques y perilla en un núcleo; chips de radio y audio en el otro.
#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <memory>
#include <esp_sntp.h>
#include <si5351.h>
#include <sys/time.h>
#include BOARD_FILE
#include "device/adc_audio.h"
#include "device/rtc.h"
#include "device/shot.h"
#include "device/solar.h"
#include "device/web_page.h"
#include "radio/chip_radio.h"
#include "radio/ssb_patch.h"
#include "ui/live.h"
#include "ui/ui.h"

static board::Lcd lcd;
// Los objetos grandes se crean en setup(): la memoria fija no alcanza, y antes de setup() no está toda habilitada.
static AdcAudio* adc;
static ChipRadio* radio;
static WebServer server(80);
static volatile int32_t encoder = 0;

// ---------- chips ----------

struct Bus : ChipBus {
  Si5351 pll;
  bool found = false;
  bool write(uint8_t a, const uint8_t* d, int n) override { Wire.beginTransmission(a); Wire.write(d, n); return Wire.endTransmission() == 0; }
  bool read(uint8_t a, uint8_t* d, int n) override {
    if (Wire.requestFrom(a, (uint8_t)n) != n) return false;
    for (int i = 0; i < n; i++) d[i] = Wire.read();
    return true;
  }
  void reset(bool active) override { pinMode(board::SI4732_RESET, OUTPUT); digitalWrite(board::SI4732_RESET, active ? LOW : HIGH); }
  void lo(int out, int64_t f) override {
    si5351_clock c = (si5351_clock)out;
    if (!found) {
      found = pll.init(SI5351_CRYSTAL_LOAD_8PF, board::XTAL_5351, 0);
      if (!found) return;
      pll.set_ms_source(SI5351_CLK0, SI5351_PLLA);     // cada salida con su propio generador: mover una no toca la otra
      pll.set_ms_source(SI5351_CLK1, SI5351_PLLB);
      pll.drive_strength(SI5351_CLK0, SI5351_DRIVE_8MA);
      pll.drive_strength(SI5351_CLK1, SI5351_DRIVE_2MA);
    }
    if (f) pll.set_freq(f, c);
    pll.output_enable(c, f != 0);
  }
  void lna(bool on) override { pinMode(board::LNA, OUTPUT); digitalWrite(board::LNA, on == (bool)board::LNA_ON); }
  void wait(int ms) override { delay(ms); }
  uint32_t now() override { return millis(); }
  const uint8_t* ssbPatch(int& n) override { return ssbPatchData(n); }
};
static Bus bus;
static RtcChip rtc(bus);

// ---------- propagación ----------

static Solar solar;
static volatile bool solarBusy = false, solarReady = false;
static Solar solarNew;

static volatile int solarError = 0;

static int solarGet(HTTPClient& http) {
  http.setTimeout(8000);
  http.setConnectTimeout(8000);
  http.setUserAgent("HamOS25");
  int c = http.GET();
  if (c == 200 && http.getSize() < 12000) c = solarNew.parse(http.getString().c_str()) ? 200 : -100;
  http.end();
  return c;
}
static void solarTask(void*) {   // en una tarea aparte: la conexión puede tardar varios segundos
  int c;
  {                              // primero sin cifrar, que necesita mucha menos memoria: son datos públicos
    HTTPClient http;
    c = http.begin("http://www.hamqsl.com/solarxml.php") ? solarGet(http) : -101;
  }
  if (c != 200) {
    NetworkClientSecure net;
    HTTPClient http;
    net.setInsecure();           // no se manda nada propio, y lo que llega se revisa al leerlo
    c = http.begin(net, "https://www.hamqsl.com/solarxml.php") ? solarGet(http) : -101;
  }
  Serial.printf("propagacion: %d, memoria libre %u, minima %u\n", c, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap());
  solarError = c == 200 ? 0 : c;
  solarReady = c == 200;
  solarBusy = false;
  vTaskDelete(nullptr);
}
static void solarAsk() {         // como mucho una vez por hora, o cada 20 segundos si falló
  static uint32_t next = 0;
  if (solarReady) { solar = solarNew; solarReady = false; next = millis() + 3600000; }
  if (solarBusy || WiFi.status() != WL_CONNECTED || (next && (int32_t)(millis() - next) < 0)) return;
  next = millis() + 20000;
  solarBusy = true;
  if (xTaskCreatePinnedToCore(solarTask, "solar", 12288, nullptr, 1, nullptr, 0) != pdPASS) { solarBusy = false; solarError = -102; }
}

// ---------- equipo ----------

struct Device : Host {
  Preferences p;
  int wifiMode = 0;
  volatile int clockFrom = 0;             // como FACT_CLOCK
  volatile bool synced = false;           // llegó la hora de internet y falta pasarla al reloj con pila
  int rtcSecond = -1;                     // segundo leído al prender, hasta que cambie
  bool autoClock = true, ntp = false, joining = false, serving = false;
  volatile int encSteps = 4;
  uint32_t restartAt = 0, wifiAt = 0, retryAt = 0;    // wifiAt: desde cuándo intenta conectarse

  int room() override { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
  int get(const char* k, int d) override { return p.getInt(k, d); }
  void set(const char* k, int v) override { p.putInt(k, v); }
  bool load(const char* k, void* d, int n) override { return p.getBytesLength(k) == (size_t)n && p.getBytes(k, d, n) == (size_t)n; }
  void save(const char* k, const void* d, int n) override { p.putBytes(k, d, n); }
  void wipe() override { p.clear(); }

  void fact(Fact f, char* o, int n) override {
    *o = 0;
    bool net = WiFi.status() == WL_CONNECTED;
    uint32_t up = millis() / 60000;
    switch (f) {
      case FACT_MODEL: snprintf(o, n, "%s", board::NAME); break;
      case FACT_MAKER: snprintf(o, n, "%s", board::MAKER); break;
      case FACT_PARTS: snprintf(o, n, "%s", board::PARTS); break;
      case FACT_PANEL: snprintf(o, n, "%s", board::PANEL); break;
      case FACT_SERIAL: { uint64_t m = ESP.getEfuseMac(); snprintf(o, n, "%02X%02X-%02X%02X-%02X%02X", (int)(m & 255), (int)(m >> 8 & 255), (int)(m >> 16 & 255), (int)(m >> 24 & 255), (int)(m >> 32 & 255), (int)(m >> 40 & 255)); break; }
      case FACT_MAC: { uint64_t m = ESP.getEfuseMac(); snprintf(o, n, "%02X:%02X:%02X:%02X:%02X:%02X", (int)(m & 255), (int)(m >> 8 & 255), (int)(m >> 16 & 255), (int)(m >> 24 & 255), (int)(m >> 32 & 255), (int)(m >> 40 & 255)); break; }
      case FACT_BUILD: snprintf(o, n, "%s", __DATE__); break;
      case FACT_CHIP: snprintf(o, n, "%s rev %d", ESP.getChipModel(), (int)ESP.getChipRevision()); break;
      case FACT_SDK: snprintf(o, n, "%s", ESP.getSdkVersion()); break;
      case FACT_CPU: snprintf(o, n, "%d x %d MHz", (int)ESP.getChipCores(), (int)ESP.getCpuFreqMHz()); break;
      case FACT_FLASH: snprintf(o, n, "%d MB", (int)(ESP.getFlashChipSize() >> 20)); break;
      case FACT_TEMP: snprintf(o, n, "%d °C", (int)temperatureRead()); break;
      case FACT_HEAP: snprintf(o, n, "%d / %d KB", (int)(ESP.getFreeHeap() >> 10), (int)(ESP.getMinFreeHeap() >> 10)); break;
      case FACT_UPTIME: snprintf(o, n, "%d h %d min", (int)(up / 60), (int)(up % 60)); break;
      case FACT_WIFI: snprintf(o, n, "%d", !wifiMode ? 0 : wifiMode == 2 ? 3 : net ? 2 : wifiAt && millis() - wifiAt > 20000 ? 4 : 1); break;
      case FACT_SSID: snprintf(o, n, "%s", wifiMode == 2 ? apName() : net ? WiFi.SSID().c_str() : wifiMode ? p.getString("ssid", "").c_str() : ""); break;
      case FACT_IP: if (net || wifiMode == 2) snprintf(o, n, "http://%s", (wifiMode == 2 ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str()); break;
      case FACT_AP_KEY: if (wifiMode == 2) snprintf(o, n, "%s", apPassword().c_str()); break;
      case FACT_SIGNAL: if (net) snprintf(o, n, "%d dBm", (int)WiFi.RSSI()); break;
      case FACT_BATTERY: snprintf(o, n, "%.2f V, %d %%", volts(), percent()); break;
      case FACT_CHARGE: snprintf(o, n, "%d mV", adc->chargeMv()); break;
      case FACT_PIN_I2C: snprintf(o, n, "%d / %d", board::I2C_SDA, board::I2C_SCL); break;
      case FACT_PIN_RESET: snprintf(o, n, "%d", board::SI4732_RESET); break;
      case FACT_PIN_KNOB: snprintf(o, n, "%d / %d / %d", board::ENC_A, board::ENC_B, board::ENC_SW); break;
      case FACT_PIN_BATT: snprintf(o, n, "%d / %d", board::BATTERY, board::CHARGING); break;
      case FACT_PIN_BEEP: snprintf(o, n, "%d", board::BEEPER); break;
      case FACT_PIN_LIGHT: snprintf(o, n, "%d", board::BACKLIGHT); break;
      case FACT_PIN_DEC: snprintf(o, n, "%d", board::DECODER); break;
      case FACT_PIN_SPEC: snprintf(o, n, "%d", board::SCOPE); break;
      case FACT_PIN_LNA: snprintf(o, n, "%d", board::LNA); break;
      case FACT_PIN_BT: snprintf(o, n, "%d / %d", board::BT_POWER, board::BT_RECEIVE); break;
      case FACT_PIN_SPI: snprintf(o, n, "%d / %d / %d", board::LCD_SCLK, board::LCD_MOSI, board::LCD_MISO); break;
      case FACT_PIN_MIXER: snprintf(o, n, "GPO 2, CLK0"); break;
      case FACT_CLOCK: snprintf(o, n, "%d", clockFrom); break;
      case FACT_AUDIO: snprintf(o, n, "%d %d", adc->decoderLevel(), adc->rate()); break;
      case FACT_RTC: snprintf(o, n, "%s", rtc.name()); break;
      case FACT_SFI: solarAsk(); if (solar.flux) snprintf(o, n, "%d", solar.flux); break;
      case FACT_SPOTS: if (solar.flux) snprintf(o, n, "%d", solar.spots); break;
      case FACT_AK: if (solar.flux) snprintf(o, n, "%d / %d", solar.a, solar.k); break;
      case FACT_HF_80: case FACT_HF_30: case FACT_HF_17: case FACT_HF_12: snprintf(o, n, "%s", solar.hf[f - FACT_HF_80]); break;
      case FACT_SOLAR_STATE: if (net) { if (solarError && !solar.flux) snprintf(o, n, "E%d", solarError); else snprintf(o, n, "1"); } break;
      case FACT_SOLAR_DATE: snprintf(o, n, "%s", solar.date); break;
      default: break;
    }
  }
  float volts() { return adc->batteryMv() * board::BATT_DIVIDER / 1000; }
  int percent() {   // una batería de litio no baja pareja
    static const float V[] = {3.3f, 3.6f, 3.7f, 3.8f, 3.9f, 4.0f, 4.12f}, P[] = {0, 10, 25, 50, 65, 80, 100};
    float v = volts();
    if (v <= V[0]) return 0;
    for (int i = 1; i < 7; i++) if (v < V[i]) return P[i - 1] + (P[i] - P[i - 1]) * (v - V[i - 1]) / (V[i] - V[i - 1]);
    return 100;
  }

  void brightness(int pct) override { lcd.setBrightness(pct * 255 / 100); }
  void beep(int ms) override { tone(board::BEEPER, 2200, ms); }
  void rotate(bool u) override { lcd.setRotation(u ? 3 : 1); }
  void knob(bool, int s) override { encSteps = s; }   // el sentido lo resuelve la interfaz
  void bluetooth(int m) override {
    // Un pin enciende el módulo y el otro lo pasa a recibir: como parlante van los dos encendidos.
    pinMode(board::BT_POWER, OUTPUT);
    pinMode(board::BT_RECEIVE, OUTPUT);
    digitalWrite(board::BT_POWER, m ? board::BT_ON : !board::BT_ON);
    digitalWrite(board::BT_RECEIVE, m == 2 ? board::BT_ON : !board::BT_ON);
  }

  const char* apName() { return APP_NAME; }
  void wifi(int m) override {
    if (m == wifiMode && !joining) return;
    wifiMode = m;
    wifiAt = millis();
    joining = ntp = false;
    if (!m) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); return; }
    if (m == 2) {
      // Clave propia de cada radio, que se ve en Información > Red y batería.
      WiFi.mode(WIFI_AP);
      WiFi.softAP(apName(), apPassword().c_str());
      return;
    }
    WiFi.mode(WIFI_STA);
    String s = p.getString("ssid", "");
    if (s.length()) WiFi.begin(s.c_str(), p.getString("pass", "").c_str());
  }
  String apPassword() {   // al azar, una sola vez: el número de serie no sirve porque se ve en el aire
    String k = p.getString("apkey", "");
    if (k.length() < 8) { char b[9]; for (int i = 0; i < 8; i++) b[i] = "abcdefghjkmnpqrstuvwxyz23456789"[esp_random() % 31]; b[8] = 0; k = b; p.putString("apkey", k); }
    return k;
  }
  void wifiJoin(const char* s, const char* k) override { p.putString("ssid", s); p.putString("pass", k); joining = true; wifi(1); }
  void wifiScan() override { if (!wifiMode) WiFi.mode(WIFI_STA); WiFi.scanNetworks(true); }
  int wifiFound(int i, char* o, int n) override {
    int c = WiFi.scanComplete();
    if (c >= 0 && i >= 0 && i < c) snprintf(o, n, "%s", WiFi.SSID(i).c_str());
    return c;
  }

  void clock(bool a) override { autoClock = a; ntp = false; if (!a && esp_sntp_enabled()) esp_sntp_stop(); }   // sin red todavía, pararlo reinicia la radio
  void setClock(int utc, bool rds) override {
    clockFrom = rds ? 2 : 1;
    time_t day = time(nullptr) / 86400;                  // sin internet la fecha no se sabe: queda la que había
    if (day < 20000) day = 20454;                        // 2026
    timeval t = {day * 86400 + utc * 60, 0}; settimeofday(&t, nullptr);
    if (!rds && rtc.write(t.tv_sec)) p.putInt("rtcnet", 0);
  }
  bool exactTime(uint32_t& ms) override {
    if (clockFrom != 3 && !(clockFrom == 4 && rtcExact)) return false;
    timeval t; gettimeofday(&t, nullptr);
    ms = t.tv_sec % 86400 * 1000 + t.tv_usec / 1000;
    return true;
  }
  // Reloj con pila: da la hora al prender y se corrige con la de internet.
  bool rtcExact = false;                  // la última vez se puso con la hora de internet, no a mano
  void rtcBegin() {
    uint32_t t = rtc.begin();
    if (!t) return;
    timeval v = {(time_t)t, 0}; settimeofday(&v, nullptr);
    clockFrom = 4;
    rtcExact = p.getInt("rtcnet", 0);
    rtcSecond = t % 60;
  }
  void rtcWork() {
    if (synced) {
      timeval t; gettimeofday(&t, nullptr);
      if (t.tv_usec < 50000) { synced = false; rtcSecond = -1; if (rtc.write(t.tv_sec) && !p.getInt("rtcnet", 0)) p.putInt("rtcnet", 1); }   // justo al empezar el segundo
    } else if (rtcSecond >= 0 && clockFrom == 4) {       // al prender: espera el cambio de segundo para no arrancar hasta uno atrás
      uint32_t t = rtc.read();
      if (t && (int)(t % 60) != rtcSecond) { timeval v = {(time_t)t, 0}; settimeofday(&v, nullptr); rtcSecond = -1; }
    }
  }
  void calibrateTouch() override {
    uint16_t c[8];
    lcd.fillScreen(0);
    lcd.calibrateTouch(c, 0xFFFF, 0, 20);
    p.putBytes("touch", c, sizeof c);
  }
  void restart() override { restartAt = millis() + 300; }

  void work(uint32_t now) {
    rtcWork();
    if (restartAt && now > restartAt) ESP.restart();
    bool up = wifiMode && (wifiMode == 2 || WiFi.status() == WL_CONNECTED);
    if (up) wifiAt = now;
    else if (wifiMode == 1 && now - wifiAt > 20000 && now - retryAt > 30000) { retryAt = now; WiFi.reconnect(); }   // el router pudo volver
    if (up && !serving) { server.begin(); serving = true; }
    if (!up && serving) { server.stop(); serving = false; }
    if (serving) server.handleClient();
    if (up && wifiMode == 1 && autoClock && !ntp) { ntp = true; configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com"); }   // después se corrige sola cada hora
  }
};
static Device host;
static Ui* ui;

struct LcdSink : Sink {
  void push(const Rect& r, const uint16_t* px) override { lcd.pushImage(r.x, r.y, r.w, r.h, reinterpret_cast<const lgfx::rgb565_t*>(px)); }
};
static LcdSink screen;

// ---------- web de la radio ----------

static void webState() {
  char b[256], ps[17];
  const RadioStatus& s = ui->status();
  int n = 0;
  for (const char* c = s.ps; *c && n < 16; c++) if (*c != '"' && *c != '\\') ps[n++] = *c;
  ps[n] = 0;
  snprintf(b, sizeof b, "{\"hz\":%d,\"mode\":%d,\"vol\":%d,\"rssi\":%d,\"snr\":%d,\"name\":\"%s\",\"batt\":%d,\"lang\":%d}", (int)ui->hz(), ui->mode(), ui->volume(), s.rssi, s.snr, ps, host.percent(), lang);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", b);
}
static bool own() {      // que el pedido venga de la página de la radio y no de otro sitio abierto en el navegador
  String ip = (host.wifiMode == 2 ? WiFi.softAPIP() : WiFi.localIP()).toString();
  if (server.header("Host") == ip && (!server.hasHeader("Origin") || server.header("Origin") == "http://" + ip)) return true;
  server.send(403, "text/plain", "no");
  return false;
}
static void webSet() {
  if (!own()) return;
  bool ok = true;
  if (server.hasArg("hz")) ok = ui->remoteTune(server.arg("hz").toInt());
  if (server.hasArg("mode")) ok = ui->remoteMode(server.arg("mode").toInt()) && ok;
  if (server.hasArg("vol")) ui->remoteVolume(server.arg("vol").toInt());
  ok ? webState() : server.send(400, "text/plain", "no");
}
// Ajustes y memorias en un archivo de texto. No lleva las claves de Wi-Fi.
static const struct { const char* key; size_t size, old; } BLOBS[] = {   // old: size in files from versions up to 0.8.4
  {"mem", (size_t)Ui::MEMORY_BYTES, 0}, {"state", (size_t)Ui::STATE_BYTES, (size_t)Ui::OLD_STATE_BYTES}, {"bands", sizeof BAND_EDITS, OLD_BAND_COUNT * sizeof(BandEdit)}, {"touch", 16, 0}};
static void webSave() {
  String s = "HamOS25 1\n";
  for (const Setting& c : SETTING) if (*c.key) s += String(c.key) + "=" + host.p.getInt(c.key, c.def) + "\n";
  s += String("lang=") + (int)lang + "\n";
  for (auto& it : BLOBS) {
    const char* k = it.key;
    size_t n = host.p.getBytesLength(k);
    if (!n || n > 8192) continue;
    std::unique_ptr<uint8_t[]> b(new uint8_t[n]);
    host.p.getBytes(k, b.get(), n);
    s += String(k) + "=";
    for (size_t i = 0; i < n; i++) { char h[3]; snprintf(h, sizeof h, "%02x", b[i]); s += h; }
    s += "\n";
  }
  server.sendHeader("Content-Disposition", lang == ES ? "attachment; filename=HamOS25-ajustes.txt" : "attachment; filename=HamOS25-settings.txt");
  server.send(200, "text/plain", s);
}
static void webLoad() {
  if (!own()) return;
  const String& s = server.arg("plain");
  if ((!s.startsWith("HamOS25 1\n") && !s.startsWith("HamSO25 1\n")) || s.length() > 40000) return server.send(400, "text/plain", lang == ES ? "Ese archivo no es de HamOS 25" : "That is not a HamOS 25 file");
  for (int at = 10; at < (int)s.length();) {
    int end = s.indexOf('\n', at), eq = s.indexOf('=', at);
    if (end < 0) end = s.length();
    if (eq > at && eq < end) {
      String k = s.substring(at, eq), v = s.substring(eq + 1, end);
      if (k == "lang") host.p.putInt("lang", constrain(v.toInt(), 0, LANG_COUNT - 1));
      for (const Setting& c : SETTING) if (*c.key && k == c.key) host.p.putInt(c.key, constrain(v.toInt(), c.min, c.max));
      for (auto& it : BLOBS) {
        const char* b = it.key;
        size_t n = v.length() / 2;
        if (k != b || !n || (n != it.size && n != it.old)) continue;   // de otra versión: se saltea
        std::unique_ptr<uint8_t[]> d(new uint8_t[n]);
        for (size_t i = 0; i < n; i++) { char h[3] = {v[i * 2], v[i * 2 + 1], 0}; d[i] = strtol(h, nullptr, 16); }
        host.p.putBytes(b, d.get(), n);
      }
    }
    at = end + 1;
  }
  server.send(200, "text/plain", "ok");
  delay(300);
  ESP.restart();                                                 // enseguida, para que no se guarde encima lo que había
}
static void webShot() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/octet-stream", "");
  struct Chunk : Print {
    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t* d, size_t n) override { server.sendContent(reinterpret_cast<const char*>(d), n); return n; }
  } out;
  ShotSink s(out);
  ui->capture(s);
  s.end();
  server.sendContent("");
}

// ---------- pantalla en vivo por cable ----------
// Órdenes que llegan por USB: S captura, L sigo mirando (cada segundo), F mandar todo, + y - perilla, K apretar, Px,y; toque.

struct SerialOut : ByteOut { void write(const uint8_t* d, int n) override { Serial.write(d, n); } };
static SerialOut serialOut;
static LiveEncoder liveOut(serialOut);
static uint32_t liveAt = 0;
static bool liveOn = false, shotAsked = false;

// Graba por USB el audio que llega a las dos patas, para estudiarlo en la computadora. Con volumen, lo cambia mientras graba.
static uint32_t recTo = 0;
static int recVol = -1;
static void recStart(int secs, int vol) {
  if (recTo || liveOn || secs < 1 || secs > 120) return;
  if (vol >= 0) { recVol = ui->volume(); ui->remoteVolume(vol); delay(300); }
  if (!adc->record()) { Serial.print("\nsin memoria para grabar\n"); if (recVol >= 0) ui->remoteVolume(recVol); recVol = -1; return; }
  const RadioStatus& s = ui->status();
  time_t t = time(nullptr);
  Serial.printf("\n@AUDIO 8000 seg %d hz %d modo %d vol %d rssi %d snr %d hora %ld por_segundo %d\n", secs, (int)ui->hz(), ui->mode(), ui->volume(), s.rssi, s.snr, (long)t, adc->rate());
  recTo = millis() + secs * 1000;
}
static void recWork(uint32_t now) {
  static int16_t b[512];
  if (!recTo) return;
  for (int n; Serial.availableForWrite() > (int)sizeof b && (n = adc->recorded(b, 256)) > 0; ) Serial.write((uint8_t*)b, n * 4);
  if ((int32_t)(now - recTo) < 0) return;
  Serial.printf("\n@FIN perdidas %d tope32 %d tope39 %d nivel32 %d nivel39 %d\n", adc->lost(), adc->clipped(0), adc->clipped(1), adc->level(0), adc->level(1));
  adc->recordEnd();
  if (recVol >= 0) ui->remoteVolume(recVol);
  recVol = -1;
  recTo = 0;
}

static void serialWork(uint32_t now) {
  static char arg[12], what = 0;
  static int argN = -1;
  while (Serial.available()) {
    char c = Serial.read();
    if (argN >= 0) {
      if (c == ';') {
        int x, y;
        arg[argN] = 0;
        argN = -1;
        if (what == 'A') { int n = sscanf(arg, "%d,%d", &x, &y); if (n > 0) recStart(x, n == 2 ? y : -1); }
        else if (sscanf(arg, "%d,%d", &x, &y) == 2 && x >= 0 && x < Ui::W && y >= 0 && y < Ui::H) what == 'H' ? ui->hold(x, y) : ui->tap(x, y);
      } else if (argN < (int)sizeof arg - 1 && (isdigit(c) || c == ',')) arg[argN++] = c;
      else argN = -1;
      continue;
    }
    switch (c) {
      case 'S': shotAsked = true; break;
      case 'L': if (!liveOn) ui->liveRefresh(); liveOn = true; liveAt = now; break;
      case 'F': ui->liveRefresh(); break;
      case '+': ui->turn(1); break;
      case '-': ui->turn(-1); break;
      case 'K': ui->button(true); ui->button(false); break;
      case 'D': ui->openDecoder(DEC_FT8); break;
      case 'A': case 'H': case 'P': what = c; argN = 0; break;   // Asegundos,volumen;  Px,y;  Hx,y; toque largo
    }
  }
  if (liveOn && now - liveAt > 3500) liveOn = false;          // se cerró la web o se desenchufó
  // Solo si hay lugar en la cola: así nunca frena a la radio.
  for (int i = 0; liveOn && i < 6 && Serial.availableForWrite() > 5000 && ui->live(liveOut); i++) {}
}

// ---------- tareas ----------

static void IRAM_ATTR onEncoder() {   // por interrupción: no se pierden giros aunque se esté dibujando
  static const DRAM_ATTR int8_t T[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  static uint8_t s = 0;
  s = (s << 2 | digitalRead(board::ENC_A) << 1 | digitalRead(board::ENC_B)) & 15;
  encoder = encoder + T[s];
}
static void radioTask(void*) { for (;;) { radio->work(); delay(2); } }
static void audioTask(void*) { for (;;) adc->work(); }

void setup() {
  Serial.setTxBufferSize(8192);
  Serial.begin(460800);
  adc = new AdcAudio;
  radio = new ChipRadio(bus, *adc);
  ui = new Ui(*radio, host);
  ui->millisNow = [] { return (uint32_t)millis(); };
  host.p.begin("hamso25", false);                       // nombre anterior: si se cambia, se pierden los ajustes de quienes ya lo usan
  if (time(nullptr) > 86400 * 300) host.clockFrom = 1;   // sobrevivió a un reinicio
  sntp_set_time_sync_notification_cb([](timeval*) { host.clockFrom = 3; host.synced = true; });
  pinMode(board::ENC_A, INPUT_PULLUP);
  pinMode(board::ENC_B, INPUT_PULLUP);
  pinMode(board::ENC_SW, INPUT_PULLUP);
  attachInterrupt(board::ENC_A, onEncoder, CHANGE);
  attachInterrupt(board::ENC_B, onEncoder, CHANGE);
  lcd.init();
  lcd.setRotation(1);
  uint16_t cal[8];
  if (host.p.getBytes("touch", cal, sizeof cal) == sizeof cal) lcd.setTouchCalibrate(cal);
  bool audio = adc->begin(board::SCOPE, board::DECODER, board::BATTERY, board::CHARGING);
  Wire.begin(board::I2C_SDA, board::I2C_SCL, 400000);
  Wire.setTimeOut(20);
  host.rtcBegin();
  ui->begin(millis());
  xTaskCreatePinnedToCore(radioTask, "radio", 6144, nullptr, 2, nullptr, 0);
  if (audio) xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 3, nullptr, 0);
  static const char* H[] = {"Origin", "Host"};
  server.collectHeaders(H, 2);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/state", HTTP_GET, webState);
  server.on("/set", HTTP_POST, webSet);
  server.on("/shot", HTTP_GET, webShot);
  server.on("/config", HTTP_GET, webSave);
  server.on("/config", HTTP_POST, webLoad);
  Serial.printf(APP_NAME " " APP_VERSION ", %s, memoria libre %u, audio %d\n", board::NAME, (unsigned)ESP.getFreeHeap(), audio);
}

void loop() {
  static int32_t used = 0;
  static uint32_t swAt = 0, touchAt = 0, slow = 0, report = 0, second = 0;
  static bool sw = false, touched = false;
  static ShotSink* shot = nullptr;
  static int part = 0;
  uint32_t now = millis();

  int steps = host.encSteps, d = (encoder - used) / steps;
  if (d) { used += d * steps; ui->turn(board::ENC_REVERSED ? -d : d); }

  bool down = digitalRead(board::ENC_SW) == LOW;
  if (down != sw && now - swAt > 25) { sw = down; swAt = now; ui->button(down); }

  if (now - touchAt >= 15) {
    touchAt = now;
    int32_t x, y;
    bool t = lcd.getTouch(&x, &y);
    static int lifted = 0;                               // un corte de un instante no es levantar el dedo
    lifted = t ? 0 : lifted + 1;
    if (t && !touched) { touched = true; ui->touch(true, x, y); }
    else if (touched && lifted > 2) { touched = false; ui->touch(false, 0, 0); }
  }

  if (now - second >= 1000) {
    second = now;
    time_t t = time(nullptr);
    ui->clock(t > 86400 * 300 ? (int)(t / 60 % 1440) : -1);
    ui->battery(host.percent(), (int)(host.volts() * 1000));
  }

  uint32_t t0 = millis();
  lcd.startWrite();
  ui->tick(now, screen);
  lcd.endWrite();
  uint32_t took = millis() - t0;
  if (took > slow) slow = took;

  // Captura por USB: un pedazo por vuelta, para que la radio siga respondiendo.
  serialWork(now);
  recWork(now);
  bool wanted = !recTo && ui->takeShot();
  if (wanted && liveOn) { liveOut.shot(); ui->shotSaved(); wanted = false; }   // la guarda la web, que ya tiene la imagen
  if ((wanted || shotAsked) && !shot && !recTo) { shotAsked = false; shot = new ShotSink(Serial); part = 0; Serial.print("\n@SHOT\n"); }
  if (shot && !ui->capturePart(part++, *shot)) { shot->end(); delete shot; shot = nullptr; ui->shotSaved(); }

  host.work(now);
  if (!shot && !recTo && !liveOn && now - report > 10000) { report = now; Serial.printf("dibujo mas largo %u ms, memoria libre %u, minima %u, para datos %u, bloque mayor %u, audio %d por segundo, nivel %d, pata %d\n", (unsigned)slow, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), adc->rate(), adc->decoderLevel(), adc->onScope() ? board::SCOPE : board::DECODER); slow = 0; }
  delay(1);
}
