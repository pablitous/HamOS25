// Reglas de la interfaz que ya fallaron una vez en la radio real: que no vuelvan a fallar.
// uso: rules_test [carpeta]   guarda además una imagen .565 de cada pantalla
#include "test_host.h"
#include "../src/ui/common.h"

static struct TestRadio : SimRadio { int32_t at = 0; void tune(int32_t hz, Mode m, int f) override { at = hz; SimRadio::tune(hz, m, f); }
  bool quiet = false, rds = false;
  Decode dec = DEC_OFF;
  void decoding(Decode d) override { dec = d; SimRadio::decoding(d); }
  void mute(bool q) override { quiet = q; }
  void status(RadioStatus& s) override { SimRadio::status(s); s.rdsTime = rds; s.hour = 5; s.minute = 30; } } radio;
static TestHost host;
static Ui* ui;
static Img lcd;
static uint32_t t = 1000;
static int bad = 0;
static const char* dir = nullptr;

static void run(int ms) { for (int i = 0; i < ms; i += 16) { t += 16; ui->tick(t, lcd); } }
static void tap(int x, int y) { ui->tap(x, y); run(100); }
static void check(bool ok, const char* what) { printf("%s %s\n", ok ? "ok " : "MAL", what); bad += !ok; }
static std::vector<uint16_t> title() { std::vector<uint16_t> v; for (int y = 0; y < 46; y++) v.insert(v.end(), &lcd.p[y * 480], &lcd.p[y * 480 + 380]); return v; }
static void shot(const char* name) { if (!dir) return; FILE* f = fopen((std::string(dir) + "/" + name + ".565").c_str(), "wb"); fwrite(lcd.p.data(), 2, lcd.p.size(), f); fclose(f); }
static void boot() { delete ui; ui = new Ui(radio, host); ui->begin(t); }
static int32_t hz() { return radio.at; }
static void close() { tap(430, 20); }
static void home() { boot(); tap(1, 200); }   // el toque solo saca la pantalla de inicio
static void menu(int col, int row) { home(); tap(430, 300); tap(60 + 120 * col, 85 + 67 * row); }

int main(int argc, char** argv) {
  if (argc > 1) dir = argv[1];
  boot();
  run(100);
  auto first = lcd.p;
  shot("inicio");
  run(3600);
  check(lcd.p != first, "la pantalla de inicio se va sola");
  boot(); run(100);
  bool same = lcd.p == first;
  tap(240, 160);
  check(same && lcd.p != first, "la pantalla de inicio se va al tocar");

  tap(430, 300);
  auto menuTitle = title();
  static const char* const NAMES[16] = {"Memorias", "Emisoras", "Busqueda", "Decodificar", "Recepcion", "Sonido", "Pantalla", "Reloj", "Alarmas", "Bluetooth", "Wi-Fi", "Bateria", nullptr, "Idioma", "Equipo", "Informacion"};
  for (int i = 0; i < 16; i++) {
    if (!NAMES[i] || i == 13) continue;      // captura e idioma actúan en el momento
    menu(i % 4, i / 4);
    bool in = title() != menuTitle;
    close();
    char s[80];
    snprintf(s, sizeof s, "cerrar %s vuelve al menu", NAMES[i]);
    check(in && title() == menuTitle, s);
  }
  home();
  auto top = title();
  auto corner = [] { std::vector<uint16_t> v; for (int y = 0; y < 44; y++) v.insert(v.end(), &lcd.p[y * 480 + 376], &lcd.p[y * 480 + 420]); return v; };
  ui->battery(63, 3870); run(100);
  auto pct = corner();
  shot("bateria");
  tap(398, 20); shot("bateria_v");
  check(title() == top && corner() != pct, "tocar la bateria cambia a voltaje sin salir de la pantalla");
  home(); ui->battery(63, 3870); run(100);
  check(corner() != pct, "el voltaje queda elegido al reiniciar");
  tap(398, 20);
  check(corner() == pct, "tocar otra vez vuelve al porcentaje");
  tap(450, 20);
  check(title() != top, "tocar la hora abre el reloj");
  home();

  // Sin memoria de sobra, la imagen no se abre: si la ocupa toda, la radio se reinicia.
  auto open = [](Decode d) { for (int i = 0; i < 8 && radio.dec != d; i++) tap(60, 295); };
  menu(3, 0);
  Decode before = radio.dec;
  open(DEC_HELL); host.bytes = 80000; open(DEC_SSTV);
  auto few = lcd.p;
  shot("sstv_no");
  open(DEC_HELL); host.bytes = 1 << 30; open(DEC_SSTV);
  check(radio.dec == DEC_SSTV && few != lcd.p, "sin memoria de sobra SSTV avisa en vez de abrirse");
  // El boton del modo: corto pasa al siguiente, largo abre la lista.
  Decode sstv = radio.dec;
  ui->touch(true, 60, 295); run(200); bool waits = radio.dec == sstv; ui->touch(false, 0, 0); run(100);
  check(waits && radio.dec == sstv + 1, "toque corto en el modo: pasa al siguiente al soltar");
  ui->touch(true, 60, 295); run(700); shot("decos"); auto list = lcd.p; bool freed = radio.dec == DEC_OFF; ui->touch(false, 0, 0); run(100);
  check(freed && lcd.p == list, "toque largo en el modo: abre la lista y no cambia al soltar");
  tap(240, 175); check(radio.dec == DEC_FAX, "elegir en la lista abre ese decodificador");
  ui->hold(60, 295); run(100); close(); check(radio.dec == DEC_FAX, "cerrar la lista vuelve al mismo");
  open(before);
  home();
  tap(335, 300);
  close();
  check(title() == top, "cerrar Memoria abierta desde la principal vuelve a la principal");

  // Pantalla al reves: se tiene que mandar entera otra vez.
  menu(2, 1); shot("pantalla");
  int flips = 0;
  for (int r = 0; r < 6 && !flips; r++) { size_t b = lcd.sent; tap(388, 72 + 45 * r); if (host.i["flip"]) flips = lcd.sent - b >= 480 * 320 ? 1 : -1; }
  check(flips == 1, "dar vuelta la pantalla la redibuja entera");

  // Invertir perilla: sintonia y menus.
  host.i["flip"] = 0; host.i["encrev"] = 0; boot(); tap(1, 200);
  auto menuTurn = [&] { menu(0, 1); ui->turn(1); run(100); auto v = lcd.p; home(); return v; };
  int32_t h = hz(); ui->turn(1); run(100); int up = hz() - h; auto m0 = menuTurn();
  host.i["encrev"] = 1; boot(); tap(1, 200);
  h = hz(); ui->turn(1); run(100); int down = hz() - h; auto m1 = menuTurn();
  check(up > 0 && down < 0, "invertir perilla da vuelta la sintonia");
  check(m0 != m1, "invertir perilla da vuelta los menus");
  host.i["encrev"] = 0; boot(); tap(1, 200);

  // Wi-Fi: el cambio de estado se ve sin tocar nada.
  host.wifiCode = "1"; menu(2, 2); run(1200); shot("wifi_conectando"); auto w = lcd.p;
  host.wifiCode = "2"; run(1200); shot("wifi"); check(lcd.p != w, "el menu Wi-Fi se actualiza solo");

  // Bluetooth: como parlante la radio calla, y no queda asi al volver a prender.
  menu(1, 2); shot("bt_no"); tap(388, 72); shot("bt_auri");
  bool tx = host.bt == 1 && !radio.quiet;
  tap(388, 72); shot("bt_parlante");
  check(tx && host.bt == 2 && radio.quiet, "bluetooth: auriculares suena, parlante calla la radio");
  boot(); check(host.bt == 0 && !radio.quiet, "parlante no se recuerda al apagar");

  // Hora: el RDS solo si no hay otra mejor.
  radio.rds = true; host.clockCode = "3"; run(1000); bool kept = host.utc < 0;
  host.clockCode = "1"; run(1000); kept = kept && host.utc < 0;
  host.clockCode = "0"; run(1000); check(kept && host.utc == 330, "el RDS no pisa la hora de internet ni la puesta a mano");
  radio.rds = false; menu(3, 1); shot("reloj_no"); host.clockCode = "3"; ui->clock(867); run(1200); shot("reloj");

  // FT8: sin hora exacta busca el turno solo; la lista se recorre con la perilla.
  menu(3, 0); for (int i = 0; i < 5; i++) tap(60, 295);
  shot("ft8_no");
  check(hz() == 7074000, "FT8 va a la frecuencia donde se juntan todos");
  auto empty = lcd.p;
  auto rows = [&] { return std::vector<uint16_t>(&lcd.p[104 * 480], &lcd.p[272 * 480]); };
  auto r0 = std::vector<uint16_t>(&empty[104 * 480], &empty[272 * 480]);
  int secs = 0; while (secs < 200 && rows() == r0) { run(1000); secs++; }
  run(40000); shot("ft8");
  printf("    primer mensaje a los %d s\n", secs);
  check(secs < 200, "FT8 encuentra el turno sin saber la hora");
  ui->turn(1); run(100);   // el primer giro solo despierta la pantalla
  auto r1 = rows(); ui->turn(-3); run(200); shot("ft8_viejos"); check(rows() != r1, "la perilla recorre los mensajes");
  { auto had = rows(); ui->touch(true, 180, 295); run(700); ui->touch(false, 0, 0); shot("ft8_bandas"); bool still = radio.dec == DEC_FT8;
    close(); check(still && rows() == had, "toque largo en Otra banda: abre la lista sin cortar la recepcion ni perder los mensajes");
    ui->turn(9); run(100); had = rows(); ui->hold(180, 295); run(32000); ui->turn(1); run(100); close(); check(rows() != had, "con la lista abierta siguen llegando mensajes");
    ui->turn(1); run(100); ui->hold(180, 295); run(100); tap(180, 175); check(hz() == 14074000 && radio.dec == DEC_FT8, "elegir una banda de la lista va a esa frecuencia");
    ui->hold(180, 295); run(100); tap(420, 85); check(hz() == 7074000, "volver a 40 m desde la lista"); }
  tap(180, 295); check(hz() == 10136000, "Otra banda pasa a la siguiente");
  tap(60, 295); secs = 0; while (secs < 120 && rows() == r0) { run(1000); secs++; }   // también busca el turno
  printf("    primer mensaje de FT4 a los %d s\n", secs);
  run(20000); shot("ft4"); check(hz() == 10140000 && secs < 120, "FT4 recibe mensajes");
  ui->turn(1); run(100);   // la pantalla se pudo haber apagado
  tap(60, 295); shot("jt65_no"); r0 = rows(); secs = 0; while (secs < 200 && rows() == r0) { run(1000); secs++; }
  printf("    primer mensaje de JT65 a los %d s\n", secs);
  run(20000); shot("jt65"); check(hz() == 10138000 && secs < 200, "JT65 recibe mensajes sin saber la hora");
  ui->turn(1); run(100); close();   // la pantalla se había apagado

  // La cascada de audio se corre con la perilla, para que una señal quede en la misma columna.
  home(); tap(50, 300); tap(180, 85); ui->turn(1); run(4000); shot("cascada_antes");
  { auto row = [&] { std::vector<int> p(460); for (int x = 0; x < 460; x++) for (int y = 215; y < 250; y++) { uint16_t c = lcd.p[y * 480 + 10 + x]; p[x] += (c >> 5 & 63) + (c >> 11) * 2; } return p; };
    auto a = row(); int32_t was = hz(); ui->turn(1); run(60); int moved = hz() - was; auto b = row(); shot("cascada_despues");
    int best = 0; double least = 1e18;
    for (int k = -200; k <= 200; k++) { double e = 0; int n = 0; for (int x = 0; x < 460; x++) if (x + k >= 0 && x + k < 460) { double q = a[x] - b[x + k]; e += q * q; n++; } if (e / n < least) least = e / n, best = k; }
    printf("    la perilla movio %d Hz y la cascada %d puntos\n", moved, best);
    check(moved && abs(best - moved * 460 / 4000) <= 4, "la cascada de audio se corre con la perilla"); }

  // Cada banda vuelve a su modo: 40 m en LSB aunque se haya usado en USB.
  home(); tap(50, 300); tap(180, 85); bool lsb = ui->mode() == LSB;
  ui->remoteMode(USB); run(100); int32_t was = hz();
  tap(50, 300); tap(420, 170); bool usb = ui->mode() == USB && hz() >= 14000000 && hz() <= 14350000;
  tap(50, 300); tap(180, 85);
  check(lsb && usb && ui->mode() == LSB && hz() == was, "la banda vuelve a su modo y a la ultima frecuencia");

  // Bandas: editar el paso, reiniciar, volver a la original.
  home(); tap(50, 300); shot("bandas");
  tap(158, 20); shot("bandas_editar"); tap(60, 85); shot("banda");
  int b = 0; while (strcmp(BANDS[b].name, "49M")) b++;      // la primera de la página que se ve
  int32_t step = BANDS[b].step;
  tap(450, 250); run(100);
  int32_t changed = BANDS[b].step;
  check(changed != step && host.b.count("bands"), "se cambia el paso de una banda y se guarda");
  boot(); run(100);
  check(BANDS[b].step == changed, "el cambio sigue despues de reiniciar");
  home(); tap(50, 300); tap(158, 20); tap(60, 85); tap(388, 295); shot("banda_original"); tap(388, 295);
  check(BANDS[b].step == step, "la banda vuelve a la original");
  home(); tap(50, 300); tap(158, 20); tap(60, 85); tap(450, 250); tap(450, 250);
  check(BANDS[b].step != step, "se vuelve a cambiar");
  close(); tap(158, 20); tap(247, 20); tap(247, 20);
  check(BANDS[b].step == step, "Originales devuelve todas las bandas");

  check(!strcmp(modeName(FM, 148000000, 0), "NFM") && !strcmp(modeName(FM, 156800000, 0), "NFM"), "2M and marine are shown as NFM");
  check(!strcmp(modeName(FM, 95900000, 0), "FM") && !strcmp(modeName(FM, 148000000, 4), "FM") && !strcmp(modeName(FM, 137100000, 0), "FM"), "broadcast FM, a chosen filter and satellites stay in FM");
  { char st[16]; stepText(st, sizeof st, 12500); check(!strcmp(st, "12.5 kHz"), "the 12.5 kHz step is shown in full"); }

  {   // new bands: what 0.8.4 saved is kept
    struct { uint32_t size; struct { int32_t hz, step; uint8_t band, mode, filter, pad; } vfo[2]; int32_t last[36]; uint8_t mode[36], ab, vol, sql, panel, big; } o;
    memset(&o, 0, sizeof o);
    o.size = sizeof o; o.vfo[0] = {7100000, 1000, 13, LSB, 3, 0}; o.vfo[1] = {148000000, 12500, 33, FM, 0, 0}; o.ab = 1; o.vol = 41;
    for (int i = 0; i < 36; i++) o.last[i] = BANDS[i].min;
    o.last[33] = 145500000; o.last[34] = 163200000;
    BandEdit e[36]; e[33].min = 140000000; e[33].max = 150000000; e[33].step = 5000; e[33].mode = FM; e[33].used = 1; strcpy(e[33].name, "HAM");
    TestHost up; up.i["lang"] = EN; up.b["state"] = std::string((char*)&o, sizeof o); up.b["bands"] = std::string((char*)e, sizeof e);
    Ui u(radio, up); u.begin(t);
    check((int)sizeof o == Ui::OLD_STATE_BYTES && u.hz() == 148000000 && u.volume() == 41 && !strcmp(BANDS[33].name, "HAM"), "updating from 0.8.4 keeps the frequency, the volume and the edited bands");
    Ui* was = ui; ui = &u;
    tap(1, 200); tap(50, 300); tap(300, 219);   // opens on the page of the current band, which also has MAR
    int32_t marine = u.hz(); u.turn(1); run(100);
    check(marine == 156800000 && u.hz() == 156825000, "the marine band starts on channel 16 and moves by channels");
    shot("marina"); tap(50, 300); tap(360, 20); shot("bandas_uhf"); tap(60, 85); shot("uhf");
    check(u.hz() == 435000000 && u.mode() == FM && !strcmp(modeName(u.mode(), u.hz(), 0), "NFM"), "the UHF band is the last one and opens in NFM");
    check(u.remoteTune(148000000) && !u.remoteTune(350000000) && u.hz() == 148000000 && u.remoteTune(446006250) && u.hz() == 446006250, "typing a UHF frequency goes to its band");
    run(6000); check((int)up.b["state"].size() == Ui::STATE_BYTES, "it is saved in the new format");
    ui = was;
  }

  {   // idioma: al final, porque cambia el de todas las pantallas
    TestHost fresh; Ui a(radio, fresh); a.begin(t);
    check(lang == EN && fresh.i["lang"] == EN, "una radio nueva arranca en ingles y lo guarda");
    fresh.b["state"] = std::string(Ui::STATE_BYTES, 0); Ui b2(radio, fresh); b2.begin(t);
    check(lang == EN, "despues de usarla sigue en ingles");
    TestHost old; old.b["state"] = std::string(Ui::STATE_BYTES, 0); Ui c(radio, old); c.begin(t);
    check(lang == ES && old.i["lang"] == ES, "una radio ya usada que nunca eligio idioma sigue en espanol");
    TestHost chose; chose.b["state"] = std::string(Ui::STATE_BYTES, 0); chose.i["lang"] = EN; Ui d(radio, chose); d.begin(t);
    check(lang == EN && chose.i["lang"] == EN, "el idioma elegido se respeta");
  }
  printf("%d fallas\n", bad);
  return bad != 0;
}
