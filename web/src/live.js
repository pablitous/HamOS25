// Pantalla en vivo de HamOS 25 por USB. El formato está explicado en firmware/src/ui/live.h.
import { L } from "./i18n.js";
const W = 480, H = 320;

export class LiveReader {
  constructor() { this.px = new Uint32Array(W * H).fill(0xff000000); this.buf = new Uint8Array(0); this.packets = 0; this.bad = 0; this.shots = 0; }

  // Agrega bytes. Devuelve true si cambió la imagen.
  feed(more) {
    const b = new Uint8Array(this.buf.length + more.length); b.set(this.buf); b.set(more, this.buf.length);
    let p = 0, changed = false;
    for (;;) {
      while (p + 1 < b.length && !(b[p] === 0xa5 && b[p + 1] === 0x5a)) p++;
      if (p + 17 > b.length) break;
      const u = (i) => b[i] | (b[i + 1] << 8), q = p + 2, type = String.fromCharCode(b[q]), [x, y, w, h, d, len] = [1, 3, 5, 7, 9, 11].map((o) => u(q + o)), end = q + 13 + len;
      if (!"RVS".includes(type) || x + w > W || y + h > H || len > 40000) { p++; continue; }
      if (end + 2 > b.length) break;
      let c = 0xffff;
      for (let i = q; i < end; i++) { c ^= b[i] << 8; for (let k = 0; k < 8; k++) c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1; c &= 0xffff; }
      if (c !== u(end)) { this.bad++; p++; continue; }
      if (type === "R") { this.draw(b, q + 13, x, y, w, h, d); changed = true; }
      if (type === "V") { for (let r = h - 1; r >= d; r--) this.px.copyWithin((y + r) * W + x, (y + r - d) * W + x, (y + r - d) * W + x + w); changed = true; }
      if (type === "S") this.shots++;
      this.packets++;
      p = end + 2;
    }
    this.buf = b.slice(p);
    return changed;
  }

  draw(b, q, x, y, w, h, cols) {
    const n = cols ? h : w, count = cols ? w : h, st = cols ? W : 1, nx = cols ? 1 : W, px = this.px;
    const color = (i) => { const c = b[i] | (b[i + 1] << 8); return (0xff000000 | (Math.round(((c & 31) * 255) / 31) << 16) | (Math.round((((c >> 5) & 63) * 255) / 63) << 8) | Math.round(((c >> 11) * 255) / 31)) >>> 0; };
    for (let l = 0; l < count; l++) {
      const o = y * W + x + l * nx;
      if (!b[q]) { q++; for (let i = 0; i < n; i++) px[o + i * st] = px[o + i * st - nx]; continue; }
      for (let i = 0; i < n;) {
        const k = b[q++];
        if (k < 128) for (let j = 0; j < k; j++, q += 2) px[o + i++ * st] = color(q);
        else { const c = color(q); q += 2; for (let j = 0; j < k - 126; j++) px[o + i++ * st] = c; }
      }
    }
  }
}

export class LiveLink {
  constructor(port, { onFrame, onShot, onEnd }) { Object.assign(this, { port, onFrame, onShot, onEnd }); this.reader = new LiveReader(); this.stopping = false; }

  async start() {
    await this.port.open({ baudRate: 460800, bufferSize: 65536 });
    await this.port.setSignals({ dataTerminalReady: false, requestToSend: false });   // que abrir el puerto no la deje reiniciada
    this.queue = Promise.resolve();
    this.send("L");
    this.beat = setInterval(() => this.send("L"), 1000);
    this.done = this.loop();
  }

  send(text) {
    const data = new TextEncoder().encode(text);
    this.queue = this.queue.then(async () => { const w = this.port.writable.getWriter(); try { await w.write(data); } finally { w.releaseLock(); } }).catch(() => {});
  }

  async loop() {
    let error = null;
    const r = this.reader;
    try {
      this.rd = this.port.readable.getReader();
      for (;;) {
        const { value, done } = await this.rd.read();
        if (done) break;
        const bad = r.bad, shots = r.shots;
        if (r.feed(value)) this.onFrame(r.px);
        if (r.bad > bad) this.send("F");                                              // se perdió algo: que mande todo de nuevo
        if (r.shots > shots) this.onShot();
      }
    } catch (e) { error = e; }
    clearInterval(this.beat);
    try { this.rd?.releaseLock(); } catch { /* ya estaba suelto */ }
    await this.queue;
    await this.port.close().catch(() => {});
    this.onEnd(this.stopping ? null : error ?? new Error(L("The connection was lost", "Se cortó la conexión")));
  }

  async stop() { this.stopping = true; await this.rd?.cancel().catch(() => {}); await this.done; }
}
