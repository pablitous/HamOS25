#include "../src/device/solar.h"
int main() {
  Solar s;
  const char* x = "<?xml version=\"1.0\"?><solar><solardata><updated> 27 Dec 2026 0512 GMT</updated><solarflux>142</solarflux><aindex> 7</aindex><kindex> 2</kindex><sunspots>98</sunspots><calculatedconditions>"
    "<band name=\"80m-40m\" time=\"day\">Fair</band><band name=\"30m-20m\" time=\"day\">Good</band><band name=\"17m-15m\" time=\"day\">Good</band><band name=\"12m-10m\" time=\"day\">Poor</band>"
    "<band name=\"80m-40m\" time=\"night\">Good</band><band name=\"30m-20m\" time=\"night\">Good</band><band name=\"17m-15m\" time=\"night\">Fair</band></calculatedconditions>";
  bool ok = s.parse(x) && s.flux == 142 && s.spots == 98 && s.a == 7 && s.k == 2 && !strcmp(s.date, "27 Dec 2026 0512 GMT") && !strcmp(s.hf[0], "FG") && !strcmp(s.hf[2], "GF") && !*s.hf[3];
  ok = ok && !s.parse("<html>404</html>") && s.flux == 142;   // un error no borra lo que había
  puts(ok ? "ok  propagacion" : "MAL propagacion");
  return !ok;
}
