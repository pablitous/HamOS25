// Puente entre el navegador y la misma interfaz que corre en la radio.
#include <emscripten.h>
#include <stdio.h>
#include "../src/radio/sim_radio.h"
#include "../src/ui/ui.h"

EM_JS(int, js_get, (const char* k, int d), { try { const v = localStorage.getItem("ats25." + UTF8ToString(k)); return v === null ? d : +v; } catch (e) { return d; } });
EM_JS(void, js_set, (const char* k, int v), { try { localStorage.setItem("ats25." + UTF8ToString(k), v); } catch (e) {} });
EM_JS(int, js_load, (const char* k, void* p, int n), { try { const v = localStorage.getItem("ats25." + UTF8ToString(k)); if (!v || v.length != n * 2) return 0; for (let i = 0; i < n; i++) HEAPU8[p + i] = parseInt(v.substr(i * 2, 2), 16); return 1; } catch (e) { return 0; } });
EM_JS(void, js_save, (const char* k, const void* p, int n), { try { let v = ""; for (let i = 0; i < n; i++) v += HEAPU8[p + i].toString(16).padStart(2, "0"); localStorage.setItem("ats25." + UTF8ToString(k), v); } catch (e) {} });
EM_JS(void, js_wipe, (), { try { for (const k of Object.keys(localStorage)) if (k.startsWith("ats25.")) localStorage.removeItem(k); } catch (e) {} });
EM_JS(void, js_event, (const char* k, int v), { if (globalThis.simEvent) globalThis.simEvent(UTF8ToString(k), v); });

static int wifiMode = 0, clockFrom = 3;
static int32_t exactMs = -1;
static char net[33] = "";
struct Web : Host {
  int get(const char* k, int d) override { return js_get(k, d); }
  void set(const char* k, int v) override { js_set(k, v); }
  bool load(const char* k, void* p, int n) override { return js_load(k, p, n); }
  void save(const char* k, const void* p, int n) override { js_save(k, p, n); }
  void wipe() override { js_wipe(); }
  void fact(Fact f, char* o, int n) override {
    const char* const sim = lang == EN ? "Simulator" : "Simulador";
    const char* const F[FACT_COUNT] = {"ATS25 Ultra", "BULOTI", "Si4732, Si5351, SA612", sim, __DATE__, "ESP32-D0WD, 240 MHz", sim, "2 x 240 MHz", "4 MB", "", "270 KB", "",
        "ILI9488 IPS, 480x320", nullptr, nullptr, "", "", "", "", "3.95 V, 80 %", "", "21 / 22", "12", "17 / 16 / 33", "35 / 36", "13", "14", "39", "32", "26", "27 / 25", "18 / 23 / 19", "GPO 2, CLK0",
        "142", "98", "7 / 2", "FG", "GG", "GF", "PP", sim, "", "", "3000 32000", ""};
    if (f == FACT_CLOCK) { snprintf(o, n, "%d", clockFrom); return; }
    if (f == FACT_IP && wifiMode) { snprintf(o, n, "http://192.168.0.25"); return; }
    if (f == FACT_SIGNAL && wifiMode == 1) { snprintf(o, n, "-58 dBm"); return; }
    if (f == FACT_AP_KEY && wifiMode == 2) { snprintf(o, n, "k7mw3hpq"); return; }
    snprintf(o, n, "%s", f == FACT_WIFI ? (wifiMode == 1 ? (*net ? "2" : "4") : wifiMode ? "3" : "0") : f == FACT_SSID ? net : F[f]);
  }
  void brightness(int p) override { js_event("light", p); }
  void beep(int ms) override { js_event("beep", ms); }
  void rotate(bool u) override { js_event("flip", u); }
  void knob(bool, int) override {}
  void bluetooth(int) override {}
  void wifi(int m) override { wifiMode = m; }
  void wifiJoin(const char* s, const char*) override { snprintf(net, sizeof net, "%s", s); }
  void wifiScan() override {}
  int wifiFound(int i, char* o, int n) override { static const char* const N[LANG_COUNT][3] = {{"Casa", "Taller", "Vecino 2.4G"}, {"Home", "Workshop", "Neighbor 2.4G"}}; if (i >= 0 && i < 3) snprintf(o, n, "%s", N[lang][i]); return 3; }
  void clock(bool) override {}
  bool exactTime(uint32_t& ms) override { if (exactMs < 0 || clockFrom != 3) return false; ms = exactMs; return true; }
  void setClock(int u, bool rds) override { clockFrom = rds ? 2 : 1; js_event("clock", u); }
  void calibrateTouch() override {}
  void restart() override { js_event("restart", 0); }
};
struct Screen : Sink {
  uint32_t px[Ui::W * Ui::H];
  int sent = 0;
  void push(const Rect& r, const uint16_t* p) override {
    sent += r.w * r.h;
    for (int y = r.y; y < r.y + r.h; y++)
      for (int x = r.x; x < r.x + r.w; x++, p++) {
        uint32_t c = *p, R = c >> 11, G = c >> 5 & 63, B = c & 31;
        px[y * Ui::W + x] = 0xFF000000 | (B << 3 | B >> 2) << 16 | (G << 2 | G >> 4) << 8 | (R << 3 | R >> 2);
      }
  }
};
static SimRadio radio;
static Web store;
static Screen screen, shot, check;
static Ui ui(radio, store);

extern "C" {
EMSCRIPTEN_KEEPALIVE void sim_begin(uint32_t now) { ui.begin(now); }
EMSCRIPTEN_KEEPALIVE int sim_tick(uint32_t now) { screen.sent = 0; ui.tick(now, screen); return screen.sent; }   // puntos enviados
EMSCRIPTEN_KEEPALIVE uint32_t* sim_screen() { return screen.px; }
EMSCRIPTEN_KEEPALIVE uint32_t* sim_shot() { if (!ui.takeShot()) return nullptr; ui.capture(shot); ui.shotSaved(); return shot.px; }
EMSCRIPTEN_KEEPALIVE uint32_t* sim_full() { ui.capture(check); return check.px; }
EMSCRIPTEN_KEEPALIVE void sim_tap(int x, int y) { ui.tap(x, y); }
EMSCRIPTEN_KEEPALIVE void sim_touch(int down, int x, int y) { ui.touch(down, x, y); }
EMSCRIPTEN_KEEPALIVE void sim_turn(int d) { ui.turn(d); }
EMSCRIPTEN_KEEPALIVE void sim_button(int d) { ui.button(d); }
EMSCRIPTEN_KEEPALIVE void sim_type(int c) { ui.type((char)c); }
EMSCRIPTEN_KEEPALIVE void sim_clock(int utcMinutes) { ui.clock(utcMinutes); }
EMSCRIPTEN_KEEPALIVE void sim_lang(int l) { lang = l == EN ? EN : ES; store.set("lang", lang); }
EMSCRIPTEN_KEEPALIVE void sim_exact(int ms) { exactMs = radio.utc = ms; }
EMSCRIPTEN_KEEPALIVE int sim_steady() { return ui.steady(); }
EMSCRIPTEN_KEEPALIVE int sim_overflows() { return ui.cv.overflows; }
EMSCRIPTEN_KEEPALIVE const char* sim_overflow() { return ui.cv.lastOverflow; }
}
