// Saca con el simulador, en los dos idiomas, las capturas del README que no son de una radio real: docs/img en español y docs/img/en en inglés. Uso: KEEP=1 ./build.sh && node capturas.mjs
import { createRequire } from "node:module";
import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { fileURLToPath } from "node:url";
const here = path.dirname(fileURLToPath(import.meta.url)), img = path.join(here, "../../docs/img");
let out, m, t, utc;
globalThis.localStorage = { getItem(k) { return this[k] ?? null; }, setItem(k, v) { this[k] = String(v); }, removeItem(k) { delete this[k]; } };
globalThis.simEvent = () => {};
const file = process.argv[2] ? path.resolve(process.argv[2]) : path.join(here, "sim.js");
const run = (ms) => { for (const end = t + ms; t < end; t += 20) { utc += 20; m._sim_exact(utc); m._sim_clock(Math.floor(utc / 60000)); m._sim_tick(t); } };
const tap = (x, y) => { m._sim_tap(x, y); run(200); };
const chunk = (name, data) => {
  const b = Buffer.concat([Buffer.from(name), data]), n = Buffer.alloc(4), c = Buffer.alloc(4);
  n.writeUInt32BE(data.length); c.writeUInt32BE(zlib.crc32(b));
  return Buffer.concat([n, b, c]);
};
const shot = (name) => {
  const px = Buffer.from(m.HEAPU8.buffer, m._sim_full(), 480 * 320 * 4), raw = Buffer.alloc(320 * 1441), head = Buffer.alloc(13);
  for (let y = 0; y < 320; y++) for (let x = 0; x < 480; x++) px.copy(raw, y * 1441 + 1 + x * 3, (y * 480 + x) * 4, (y * 480 + x) * 4 + 3);
  head.writeUInt32BE(480, 0); head.writeUInt32BE(320, 4); head[8] = 8; head[9] = 2;
  fs.writeFileSync(path.join(out, name + ".png"), Buffer.concat([Buffer.from("\x89PNG\r\n\x1a\n", "latin1"), chunk("IHDR", head), chunk("IDAT", zlib.deflateSync(raw, { level: 9 })), chunk("IEND", Buffer.alloc(0))]));
};

for (const [lang, dir] of [[0, img], [1, path.join(img, "en")]]) {
  for (const k of Object.keys(localStorage)) if (k.startsWith("ats25.")) delete localStorage[k];
  localStorage.setItem("ats25.lang", lang);
  out = dir; t = 1000; utc = (18 * 60 + 45) * 60000;
  m = await createRequire(import.meta.url)(file)();
  fs.mkdirSync(out, { recursive: true });
  m._sim_begin(t); run(1200); shot("inicio"); run(16000);
  tap(430, 300); tap(420, 85); run(500);
  m._sim_touch(1, 60, 295); run(700); m._sim_touch(0, 0, 0); shot("decodificadores");
  tap(80, 175); run(116000); shot("sstv");
  console.log(out, fs.readdirSync(out).join(" "));
}
