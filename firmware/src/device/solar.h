// Lee el informe de propagación de hamqsl.com (N0NBH).
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Solar {
  int flux = 0, spots = 0, a = 0, k = 0;
  char date[24] = "", hf[4][3] = {"", "", "", ""};   // por banda, una letra de día y otra de noche: G, F o P

  bool parse(const char* x) {
    Solar s;
    char t[24];
    if (!tag(x, "<solarflux>", t, sizeof t)) return false;
    s.flux = atoi(t);
    if (tag(x, "<sunspots>", t, sizeof t)) s.spots = atoi(t);
    if (tag(x, "<aindex>", t, sizeof t)) s.a = atoi(t);
    if (tag(x, "<kindex>", t, sizeof t)) s.k = atoi(t);
    tag(x, "<updated>", s.date, sizeof s.date);
    static const char* const B[] = {"80m-40m", "30m-20m", "17m-15m", "12m-10m"};
    for (int i = 0; i < 4; i++) {
      char c[3] = "";
      for (int n = 0; n < 2; n++) {
        char key[48];
        snprintf(key, sizeof key, "<band name=\"%s\" time=\"%s\">", B[i], n ? "night" : "day");
        c[n] = tag(x, key, t, sizeof t) ? *t : 0;
        if (c[n] != 'G' && c[n] != 'F' && c[n] != 'P') { c[0] = 0; break; }
      }
      memcpy(s.hf[i], c, sizeof c);
    }
    *this = s;
    return true;
  }
 private:
  static bool tag(const char* x, const char* open, char* o, int n) {   // solo letras comunes, sin espacios al principio
    *o = 0;
    const char* p = strstr(x, open);
    if (!p) return false;
    p += strlen(open);
    while (*p == ' ') p++;
    int i = 0;
    for (; *p && *p != '<' && i < n - 1; p++) if (*p >= 32 && *p < 127) o[i++] = *p;
    o[i] = 0;
    return i > 0;
  }
};
