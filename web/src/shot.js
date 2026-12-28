// Capturas de pantalla de HamOS 25 por USB. El formato está explicado en firmware/src/device/shot.h.
import { L } from "./i18n.js";
export class ShotError extends Error {}
const damaged = () => new ShotError(L("The screenshot arrived damaged. Try again.", "La captura llegó dañada. Probá de nuevo."));
const crc = (u8, n) => { let c = ~0; for (let i = 0; i < n; i++) { c ^= u8[i]; for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (0xedb88320 & -(c & 1)); } return ~c >>> 0; };

// Devuelve { rgba, end } o null si todavía faltan datos. Lanza un error si llegó dañada.
export function decodeShot(b, w = 480, h = 320) {
  const rgba = new Uint8ClampedArray(w * h * 4).fill(255), dv = new DataView(b.buffer, b.byteOffset, b.length);
  let p = 0;
  while (p < b.length && b[p] === 84) {
    if (p + 9 > b.length) return null;
    const [x, y, rw, rh] = [1, 3, 5, 7].map((o) => dv.getUint16(p + o, true)), total = rw * rh;
    if (x + rw > w || y + rh > h) throw damaged();
    p += 9;
    for (let i = 0; i < total;) {
      if (p >= b.length) return null;
      const n = b[p++], run = n >= 128, count = run ? n - 126 : n + 1, bytes = run ? 2 : count * 2;
      if (p + bytes > b.length) return null;
      for (let k = 0; k < count && i < total; k++, i++) {
        const c = dv.getUint16(p + (run ? 0 : k * 2), true), at = ((y + ((i / rw) | 0)) * w + x + (i % rw)) * 4;
        rgba[at] = ((c >> 11) * 255) / 31; rgba[at + 1] = (((c >> 5) & 63) * 255) / 63; rgba[at + 2] = ((c & 31) * 255) / 31;
      }
      p += bytes;
    }
  }
  if (p >= b.length) return null;
  if (b[p] !== 69) throw damaged();
  if (p + 5 > b.length) return null;
  if (dv.getUint32(p + 1, true) !== crc(b, p)) throw damaged();
  return { rgba, end: p + 5 };
}

export async function takeShot(port, ms = 12000) {
  await port.open({ baudRate: 460800, bufferSize: 65536 });
  let reader, timer;
  try {
    await port.setSignals({ dataTerminalReady: false, requestToSend: false });   // que abrir el puerto no la deje reiniciada
    reader = port.readable.getReader();
    timer = setTimeout(() => reader.cancel().catch(() => {}), ms);
    const ask = async () => { const w = port.writable.getWriter(); await w.write(new Uint8Array([83])); w.releaseLock(); };
    let buf = new Uint8Array(0), start = -1, asked = 0;
    const t0 = performance.now(), mark = [...new TextEncoder().encode("@SHOT\n")];
    await ask();
    for (;;) {
      const { value, done } = await reader.read();
      if (done) throw new ShotError(L("The radio did not send the screenshot. Check that HamOS 25 is installed and that the radio is on.", "La radio no mandó la captura. Fijate que tenga cargado HamOS 25 y que esté prendida."));
      const next = new Uint8Array(buf.length + value.length); next.set(buf); next.set(value, buf.length); buf = next;
      if (start < 0) for (let i = 0; i + 6 <= buf.length; i++) if (mark.every((c, k) => buf[i + k] === c)) { start = i + 6; break; }
      if (start >= 0) { const r = decodeShot(buf.subarray(start)); if (r) return r.rgba; }
      else if (!asked && performance.now() - t0 > 3000) { asked = 1; await ask(); }   // por si se reinició al abrir el puerto
    }
  } finally {
    clearTimeout(timer);
    try { reader?.releaseLock(); } catch { /* ya estaba suelto */ }
    await port.close().catch(() => {});
  }
}
