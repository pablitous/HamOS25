// Lógica de comunicación con el ESP32. Sin DOM.
import { ESPLoader, Transport } from "esptool-js";
import { md5 } from "esptool-js/lib/md5.js";
import { L, locale } from "./i18n.js";

export const BLOCK = 0x10000;
const PT_ADDR = 0x8000;
const hex = (u8) => Array.from(u8, (b) => b.toString(16).padStart(2, "0")).join("");
export const md5hex = (u8) => hex(md5(u8));
export const sha256hex = async (u8) => hex(new Uint8Array(await crypto.subtle.digest("SHA-256", u8)));
const oddBits = (n) => { let c = 0; while (n) { c ^= n & 1; n >>>= 1; } return c === 1; };
const num = (n) => n.toLocaleString(locale.numberLocale);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

export class Cancelled extends Error {}
export class UserError extends Error {}

export class Radio {
  constructor(port, { baud, log }) {
    this.port = port; this.baud = baud; this.log = log; this.lost = false;
    this.whenLost = new Promise((_, reject) => { this.markLost = () => { this.lost = true; reject(new Error("device has been lost")); }; });
    this.whenLost.catch(() => {});
  }

  async connect() {
    this.transport = new Transport(this.port, false);
    this.transport.trace = () => {};
    this.loader = new ESPLoader({
      transport: this.transport, baudrate: this.baud,
      terminal: { clean() {}, writeLine: (s) => this.log(s), write: (s) => this.log(s) },
    });
    try {
      this.loader.FLASH_READ_TIMEOUT = 10000;
      await Promise.race([this.loader.main(), this.whenLost]);
    } catch (e) {
      await this.closePort();
      throw e;
    }
  }

  async closePort() {
    try { await this.transport?.disconnect(); } catch { /* el puerto ya no está */ }
    try { if (this.port.readable) await this.port.close(); } catch { /* idem */ }
  }

  async identify() {
    const l = this.loader;
    if (l.secureDownloadMode) throw new UserError(L("The chip has secure download mode enabled, which prevents reading the memory. A USB backup is not possible with this radio.", "El chip tiene activado el modo de descarga segura, que impide leer la memoria. Con esta radio no se puede hacer un backup por USB."));
    if (!l.IS_STUB) throw new UserError(L("The {chip} chip is not supported by this page yet.", "El chip {chip} todavía no está soportado por esta web.", { chip: l.chip.CHIP_NAME }));
    const info = { chip: await l.chip.getChipDescription(l), family: l.chip.CHIP_NAME, mac: (await l.chip.readMac(l)).toUpperCase() };
    const sizeName = await l.detectFlashSize();
    if (!sizeName) throw new UserError(L("Could not recognize the memory size. Do not continue: copy the technical log and send it to me.", "No pude reconocer el tamaño de la memoria. No sigas: copiá el registro técnico y pasámelo."));
    info.size = l.flashSizeBytes(sizeName);
    info.bootOffset = l.chip.BOOTLOADER_FLASH_OFFSET;
    info.imageChipId = l.chip.IMAGE_CHIP_ID;
    try {
      if (info.family === "ESP32") {
        const w0 = await l.readReg(0x3ff5a000), w6 = await l.readReg(0x3ff5a018);
        info.encrypted = oddBits((w0 >>> 20) & 0x7f);
        info.secureBoot = ((w6 >>> 4) & 3) !== 0;
      } else {
        const s = await l.getSecurityInfo();
        info.encrypted = oddBits(s.flashCryptCnt);
        info.secureBoot = s.parsedFlags.SECURE_BOOT_EN;
      }
      info.protectionKnown = true;
    } catch (e) { this.log(L("Could not read the protections: {message}", "No pude leer las protecciones: {message}", { message: e.message })); info.protectionKnown = false; }
    this.info = info;
    return info;
  }

  // Ejecuta una operación repetible. Si falla, reinicia el chip y prueba de nuevo, cada vez más lento.
  async retry(what, fn) {
    for (let n = 1; ; n++) {
      try { return await Promise.race([fn(), this.whenLost]); } catch (e) {
        if (e instanceof Cancelled || e instanceof UserError || this.lost || n >= 5) throw e;
        this.log(L("{what} failed (attempt {attempt}): {message}. Reconnecting.", "Falló {what} (intento {attempt}): {message}. Reconecto.", { what, attempt: n, message: e.message }));
        if (n >= 2) this.baud = Math.min(this.baud, n === 2 ? 230400 : 115200);
        await this.closePort();
        await sleep(300);
        try {
          await this.connect();
          const mac = (await this.loader.chip.readMac(this.loader)).toUpperCase();
          if (mac !== this.info.mac) throw new UserError(L("A different device is now connected to that port. The operation was stopped.", "Ahora hay otro equipo conectado en ese puerto. Corté la operación."));
        } catch (e2) {
          if (e2 instanceof UserError || this.lost || n >= 4) throw e2;
          this.log(L("Could not reconnect: {message}", "No pude reconectar: {message}", { message: e2.message }));
        }
      }
    }
  }

  // `partial` guarda lo leído, para poder seguir si se corta.
  async backup(partial, onProgress, isCancelled) {
    const { size } = this.info;
    const readBlock = (at) => this.retry(L("Reading at 0x{address}", "la lectura en 0x{address}", { address: at.toString(16) }), async () => {
      const len = Math.min(BLOCK, size - at);
      partial.data.set(await this.loader.readFlash(at, len, (p, got) => onProgress("leer", at + got, size, p)), at);
    });
    while (partial.done < size) {
      if (isCancelled()) throw new Cancelled();
      await readBlock(partial.done);
      partial.done = Math.min(size, partial.done + BLOCK);
    }
    // Segunda lectura, hecha por el propio chip, comparada con lo que recibimos.
    for (let pass = 0; ; pass++) {
      onProgress("verificar", size, size);
      const chipSum = await this.retry(L("Verification", "la verificación"), () => this.loader.flashMd5sum(0, size));
      if (chipSum === md5hex(partial.data)) break;
      if (pass === 2) throw new UserError(L("The copy does not match the radio's memory after three passes. It was not saved. Try another cable or another USB port.", "La copia no coincide con la memoria de la radio después de tres pasadas. No la guardé. Probá con otro cable u otro puerto USB."));
      this.log(L("The copy does not match. Finding the blocks that differ and reading them again.", "La copia no coincide. Busco los bloques distintos y los vuelvo a leer."));
      for (let at = 0; at < size; at += BLOCK) {
        const end = Math.min(size, at + BLOCK);
        const s = await this.retry(L("Verification", "la verificación"), () => this.loader.flashMd5sum(at, end - at));
        if (s !== md5hex(partial.data.subarray(at, end))) await readBlock(at);
      }
    }
    return partial.data;
  }

  async read(at, len) { return this.retry(L("Reading at 0x{address}", "la lectura en 0x{address}", { address: at.toString(16) }), () => this.loader.readFlash(at, len)); }

  // Escribe solo los bloques distintos y verifica todo al final.
  async write(image, onProgress) {
    const total = image.length;
    let written = 0;
    for (let at = 0; at < total; at += BLOCK) {
      const part = image.slice(at, Math.min(total, at + BLOCK));
      await this.retry(L("Writing at 0x{address}", "la escritura en 0x{address}", { address: at.toString(16) }), async () => {
        if ((await this.loader.flashMd5sum(at, part.length)) === md5hex(part)) return;
        await this.loader.writeFlash({
          fileArray: [{ data: part, address: at }],
          flashSize: "keep", flashMode: "keep", flashFreq: "keep", eraseAll: false, compress: true,
          reportProgress: (_f, sent, all) => { const n = Math.floor((part.length * sent) / all); onProgress("escribir", at + n, total, part.subarray(Math.max(0, n - 4096), n)); },
        });
        written++;
      });
      onProgress("escribir", at + part.length, total, part.subarray(-4096));
    }
    onProgress("verificar", total, total);
    const sum = await this.retry(L("Verification", "la verificación"), () => this.loader.flashMd5sum(0, total));
    if (sum !== md5hex(image)) throw new UserError(L("What is on the radio does not match the file. Do not disconnect it, and write again.", "Lo que quedó en la radio no coincide con el archivo. No la desconectes y volvé a escribir."));
    return written;
  }

  async restart() {
    try { await this.loader.after("hard_reset"); } finally { await this.closePort(); }
  }
}

const str = (u8) => { const z = u8.indexOf(0); return new TextDecoder().decode(z < 0 ? u8 : u8.subarray(0, z)).trim(); };

export function partitions(img) {
  const dv = new DataView(img.buffer, img.byteOffset, img.byteLength), out = [];
  for (let p = PT_ADDR; p + 32 <= Math.min(img.length, PT_ADDR + 0xc00); p += 32) {
    if (dv.getUint16(p, true) !== 0x50aa) break;
    out.push({ type: img[p + 2], subtype: img[p + 3], offset: dv.getUint32(p + 4, true), size: dv.getUint32(p + 8, true), name: str(img.subarray(p + 12, p + 28)) });
  }
  return out;
}

export function appInfo(img, offset) {
  if (offset + 288 > img.length || img[offset] !== 0xe9) return null;
  const d = offset + 32;
  if (new DataView(img.buffer, img.byteOffset).getUint32(d, true) !== 0xabcd5432) return { };
  const s = (a, n) => str(img.subarray(d + a, d + a + n));
  return { version: s(16, 32), project: s(48, 32), date: `${s(96, 16)} ${s(80, 16)}`.trim(), idf: s(112, 32) };
}

export const backupName = (info, sha, date) =>
  `ATS25-Ultra_backup_${date}_${info.size / 1048576}MB_mac-${info.mac.replaceAll(":", "")}_sha-${sha.slice(0, 16)}.bin`;

// Devuelve { certified, warnings }. Lanza UserError si el archivo no sirve.
export function checkBackup(name, data, sha, info) {
  const m = name.match(/mac-([0-9A-F]{12})_sha-([0-9a-f]{16})/i);
  if (m && m[2].toLowerCase() !== sha.slice(0, 16)) throw new UserError(L("The file is damaged: its content does not match the fingerprint in its name.", "El archivo está dañado: su contenido no coincide con la huella de su nombre."));
  if (data.length !== info.size && data[info.bootOffset] === 0xe9 && partitions(data).length) throw new UserError(L("This file is firmware, not a backup. Open your backup here first and then use “Install new firmware” in step 3.", "Este archivo es un firmware, no un backup. Abrí primero tu backup acá y después usá “Cargar un firmware nuevo” en el paso 3."));
  if (data.length !== info.size) throw new UserError(L("The file is not a full backup of this radio: it is {size} bytes and the memory has {memory}.", "El archivo no es un backup completo de esta radio: mide {size} bytes y la memoria tiene {memory}.", { size: num(data.length), memory: num(info.size) }));
  if (!info.encrypted && data[info.bootOffset] !== 0xe9) throw new UserError(L("The file does not have a valid bootloader for this chip.", "El archivo no tiene un arranque válido para este chip."));
  if (!m) return { certified: false, warnings: [L("The name does not include the fingerprint this page adds, so there is no way to confirm that it belongs to this radio or that it is intact.", "El nombre no trae la huella que pone esta web, así que no puedo confirmar que sea de esta radio ni que esté intacto.")] };
  if (m[1].toUpperCase() !== info.mac.replaceAll(":", "")) return { certified: false, warnings: [L("This is a backup of another radio. If you write it, the H-RADIO activation could stop working.", "Es el backup de otra radio. Si lo escribís, la activación de H-RADIO podría dejar de funcionar.")] };
  return { certified: true, warnings: [] };
}

// Si la radio ya tiene HamOS 25 (antes HamSO25), devuelve la imagen con los ajustes y memorias que hay ahora en la radio. Si no, null.
// `now` es lo que hay en la radio desde la tabla de particiones hasta el final de los ajustes.
export const KEEP_SIZE = 0x6000;
export function keepSettings(image, now) {
  const table = 0x1000, nvs = partitions(image).find((p) => p.type === 1 && p.subtype === 2);
  if (now.length !== KEEP_SIZE || !nvs || nvs.offset !== PT_ADDR + table || nvs.size !== KEEP_SIZE - table) return null;
  for (let i = 0; i < 0xc00; i++) if (now[i] !== image[PT_ADDR + i]) return null;
  // Los ajustes siguen guardados con el nombre anterior del firmware.
  const name = new TextEncoder().encode("hamso25\0");
  if (!now.some((_, i) => i >= table && name.every((c, k) => now[i + k] === c))) return null;
  const out = image.slice();
  out.set(now.subarray(table), nvs.offset);
  return out;
}

export function checkFirmware(data, info) {
  if (data.length > info.size) throw new UserError(L("The firmware is larger than the radio's memory.", "El firmware es más grande que la memoria de la radio."));
  const b = info.bootOffset, parts = partitions(data);
  if (data[b] !== 0xe9 || !parts.length) throw new UserError(L("This page only accepts a full image: bootloader, partition table and program in a single .bin. This file is missing one of those parts.", "Esta web solo acepta una imagen completa: arranque, tabla de particiones y programa en un único .bin. A este archivo le falta alguna de esas partes."));
  if (new DataView(data.buffer, data.byteOffset).getUint16(b + 12, true) !== info.imageChipId) throw new UserError(L("This firmware is for another chip, not for {chip}.", "Este firmware es para otro chip, no para {chip}.", { chip: info.family }));
  if (parts.some((p) => p.offset + p.size > info.size)) throw new UserError(L("This firmware is built for a larger memory than the one in this radio.", "Este firmware está armado para una memoria más grande que la de esta radio."));
  const apps = parts.filter((p) => p.type === 0);
  if (!apps.some((p) => data[p.offset] === 0xe9)) throw new UserError(L("The image does not contain a program.", "La imagen no contiene ningún programa."));
  return parts;
}
