// Equipo y pantalla de mentira para las pruebas de la interfaz.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../src/radio/sim_radio.h"
#include "../src/ui/ui.h"
struct TestHost : Host {
  std::string wifiCode = "2", clockCode = "0";
  int utc = -1, bt = 0, bytes = 1 << 30;
  int room() override { return bytes; }
  std::map<std::string, int> i; std::map<std::string, std::string> b;
  int get(const char* k, int d) override { return i.count(k) ? i[k] : d; }
  void set(const char* k, int v) override { i[k] = v; }
  bool load(const char* k, void* p, int n) override { if (!b.count(k) || (int)b[k].size() != n) return false; memcpy(p, b[k].data(), n); return true; }
  void save(const char* k, const void* p, int n) override { b[k] = std::string((const char*)p, n); }
  void wipe() override {}
  void fact(Fact f, char* o, int n) override { snprintf(o, n, "%s", f == FACT_CLOCK ? clockCode.c_str() : f == FACT_WIFI ? wifiCode.c_str() : f == FACT_SFI || f == FACT_RTC ? "" : "dato"); }
  void brightness(int) override {} void beep(int) override {} void rotate(bool) override {} void knob(bool, int) override {} void bluetooth(int m) override { bt = m; } void wifi(int) override {}
  void wifiJoin(const char*, const char*) override {} void wifiScan() override {} int wifiFound(int, char*, int) override { return 0; }
  void clock(bool) override {} void setClock(int u, bool) override { utc = u; } void calibrateTouch() override {} void restart() override {}
};
struct Img : Sink { size_t sent = 0; std::vector<uint16_t> p = std::vector<uint16_t>(480 * 320); void push(const Rect& r, const uint16_t* s) override { sent += r.w * r.h; for (int y = 0; y < r.h; y++) memcpy(&p[(r.y + y) * 480 + r.x], s + y * r.w, r.w * 2); } };
