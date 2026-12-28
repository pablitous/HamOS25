// Prueba la interfaz sin pantalla: miles de toques y giros al azar. Después de cada uno, lo dibujado por partes
// tiene que ser igual a la pantalla dibujada entera, y ningún texto puede salirse de su lugar.
// Uso: node ui_test.mjs sim.js [semilla] [pasos] [dec]     con "dec" vuelve siempre a los decodificadores
import { createRequire } from "node:module";
import path from "node:path";
const [file, seed = "1", steps = "4000", where = ""] = process.argv.slice(2);
globalThis.localStorage = { getItem(k) { return this[k] ?? null; }, setItem(k, v) { this[k] = String(v); }, removeItem(k) { delete this[k]; } };
let restarts = 0;
globalThis.simEvent = k => { if (k == "restart") restarts++; };
const m = await createRequire(import.meta.url)(path.resolve(file))();
let r = +seed, t = 0xFFFF0000, bad = 0, compared = 0, worst = 0, long = 0;   // arranca cerca de la vuelta del reloj
const rnd = n => { r = (Math.imul(r, 1103515245) + 12345) & 0x7fffffff; return (r >> 8) % n; };
const tick = d => { t = (t + d) >>> 0; worst = Math.max(worst, m._sim_tick(t)); };
const view = p => new Uint32Array(m.HEAPU8.buffer.slice(p, p + 480 * 320 * 4));
m._sim_begin(t); tick(0);
for (let i = 0; i < +steps; i++) {
  if (where == "dec" && i % 12 == 0) { for (let j = 0; j < 4; j++) m._sim_tap(430, 20), tick(16); m._sim_tap(430, 300); tick(16); m._sim_tap(420, 80); tick(16); for (let j = rnd(5); j--;) m._sim_tap(60, 300), tick(16); for (let j = rnd(200); j--;) tick(250); }
  const k = rnd(20);
  let what;
  if (k < 11) { const x = rnd(480), y = rnd(320); what = `toque ${x},${y}`; m._sim_tap(x, y); }
  else if (k < 16) { const d = rnd(9) - 4; what = `giro ${d}`; m._sim_turn(d); }
  else if (k < 18) { what = "perilla"; m._sim_button(1); tick(rnd(3) ? 30 : 900); m._sim_button(0); }
  else if (k < 19) { what = "tecla"; m._sim_type(32 + rnd(95)); }
  else { what = "hora"; m._sim_clock(rnd(1441) - 1); }
  tick(16);
  if (where == "dec") for (let j = 0; j < 8; j++) tick(200);
  if (rnd(4) == 0) for (let j = 0; j < 60; j++) tick(50);
  if (m._sim_shot()) { long++; tick(16); }
  // sin aviso ni destello en pantalla se puede comparar
  if (rnd(3) == 0) {
    tick(2300); tick(16);
    if (!m._sim_steady()) continue;
    const a = view(m._sim_screen()), b = view(m._sim_full());
    compared++;
    const at = a.findIndex((v, j) => v !== b[j]);
    if (at >= 0 && bad++ < 5) console.log(`Paso ${i} (${what}): distinto en ${at % 480},${at / 480 | 0}`);
  }
}
const over = m._sim_overflows();
if (over) console.log("Texto que no entra:", over, m.UTF8ToString(m._sim_overflow()));
console.log(`${restarts} reinicios, semilla ${seed}: ${steps} pasos, ${compared} comparaciones, ${bad} distintas, ${over} textos fuera de lugar, ${long} capturas, idioma final ${localStorage["ats25.lang"] ?? 0}, dibujo más grande ${worst} puntos`);
process.exit(bad || over || !compared ? 1 : 0);
