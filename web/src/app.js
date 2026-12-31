import { L, lang, locale, setLang, translatePage } from "./i18n.js";
import { Radio, Cancelled, UserError, partitions, appInfo, backupName, checkBackup, checkFirmware, keepSettings, KEEP_SIZE, sha256hex } from "./core.js";
import { takeShot, ShotError } from "./shot.js";
import { LiveLink } from "./live.js";
import { Fall } from "./fall.js";

translatePage();
const $ = (id) => document.getElementById(id);
const el = (tag, text, cls) => { const e = document.createElement(tag); if (text != null) e.textContent = text; if (cls) e.className = cls; return e; };
const S = { radio: null, busy: null, backup: null, partial: null, cancel: false, live: null, rec: null, port: null, written: false };
let wake = null;
const lines = [];

function log(s, cls = "") {
  const text = String(s).trimEnd(), time = new Date().toLocaleTimeString(locale.timeLocale, { hour12: false }), box = $("log");
  if (!text) return;
  lines.push(`${time}  ${text}`);
  if (lines.length > 3000) lines.shift();
  const end = box.scrollHeight - box.scrollTop - box.clientHeight < 60, row = el("div", null, "new " + (cls || (/^ERROR/.test(text) ? "bad" : /^(Falló|No pude|La copia no|Could not|The copy does not)| failed \(attempt/.test(text) ? "warn" : "")));
  row.append(el("time", time), el("span", text));
  box.append(row);
  if (box.childElementCount > 500) box.firstChild.remove();
  if (end) box.scrollTop = box.scrollHeight;           // si subiste a leer algo, no te lo mueve
}
const num = (n, d) => n.toLocaleString(locale.numberLocale, { maximumFractionDigits: d });
const pc = (n) => locale.percent(n);
const mb = (n) => (n >= 1048576 ? `${num(n / 1048576, 2)} MB` : `${num(n / 1024, n < 10240 ? 1 : 0)} KB`);

// ---- el frente de la radio: estado, cascada y aguja ----
const fall = new Fall($("fall"));
let needle = 0, goal = 0, moving = false, span = 0;      // span: cuánto abarca la escala
function drawDial() {
  const svg = $("scale"), w = svg.clientWidth || 700, size = span || (S.radio?.info?.size ?? 0), n = 32;
  const node = (t, a, txt) => { const e = document.createElementNS("http://www.w3.org/2000/svg", t); for (const k in a) e.setAttribute(k, a[k]); if (txt) e.textContent = txt; svg.append(e); };
  svg.replaceChildren(); svg.setAttribute("viewBox", `0 0 ${w} 46`);
  const x = Math.min(w - 2, Math.max(2, w * needle));
  for (let i = 0; i <= n; i++) {
    const big = i % 8 === 0, at = Math.min(w - 1, Math.max(1, (i / n) * w));
    node("line", { x1: at, x2: at, y1: 4, y2: big ? 24 : 15, stroke: needle > 0 && at <= x ? "var(--sky)" : "var(--soft)", "stroke-width": big ? 2 : 1 });
    if (big && size) node("text", { x: at, y: 41, "text-anchor": i === 0 ? "start" : i === n ? "end" : "middle" }, i === 0 ? "0" : mb((size * i) / n));
  }
  node("line", { x1: x, x2: x, y1: 0, y2: 28, stroke: "var(--needle)", "stroke-width": 4 });
}
// La aguja se desliza hasta su lugar en vez de saltar.
function dial(frac = 0) {
  goal = frac;
  if (moving) return;
  moving = true;
  const step = () => {
    needle += (goal - needle) * 0.18;
    if (fall.still.matches || Math.abs(goal - needle) < 0.0008) needle = goal;
    drawDial();
    if (needle === goal) moving = false; else requestAnimationFrame(step);
  };
  step();
}

function face(state) { const c = $("radio").classList; c.remove("work", "ok", "bad"); if (state) { void $("radio").offsetWidth; c.add(state); } fall.mode = state === "work" ? "wait" : "idle"; }
function stages(names, at) { $("stages").hidden = !names; $("stages").replaceChildren(...(names ?? []).map((n, i) => el("li", n, i < at ? "done" : i === at ? "on" : ""))); }
const say = (text, small) => { $("status").textContent = text; if (small) $("status").append(el("small", small)); };
function status(text, frac, cls) { say(text); $("pct").textContent = ""; dial(frac ?? 0); log(text, cls ?? "step"); }
const go = (id) => (id ? $(id).scrollIntoView({ block: "start" }) : scrollTo({ top: 0 }));

const STAGES = {
  backup: [L("Copy", "Copiar"), L("Verify", "Verificar"), L("Save", "Guardar")],
  write: [L("Write", "Escribir"), L("Verify", "Verificar"), L("Done", "Listo")],
};
function progress(kind) {
  let t0 = 0, first = 0, shown = 0, tenth = 0, checking = false;
  const read = kind === "backup";
  stages(STAGES[kind], 0);
  return (phase, done, total, data) => {
    const now = performance.now(), f = done / total;
    fall.feed(data);
    if (total > 1) span = total;
    if (!t0) { t0 = now; first = done; tenth = Math.floor(f * 10); }
    if (phase === "verificar") {
      if (!checking) { checking = true; log(L("Verifying against the radio", "Verificando contra la radio"), "step"); }
      stages(STAGES[kind], 1); fall.mode = "check";
      say(L("Verifying against the radio", "Verificando contra la radio"), L("This can take a few seconds", "Puede tardar unos segundos")); $("pct").textContent = ""; return dial(1);
    }
    if (checking) { checking = false; stages(STAGES[kind], 0); fall.mode = "wait"; }
    if (Math.floor(f * 10) > tenth) {
      tenth = Math.floor(f * 10);
      log(L("{action} {percent}: {done} of {total}", "{action} {percent}: {done} de {total}", {
        action: read ? L("Copied", "Copiado") : L("Written", "Escrito"),
        percent: pc(tenth * 10), done: mb(done), total: mb(total),
      }));
    }
    if (now - shown < 100 && done < total) return;
    shown = now;
    let left = "";
    if (now - t0 > 4000 && done > first) {
      const rate = (done - first) / ((now - t0) / 1000), s = (total - done) / rate;
      const eta = s > 90 ? `${Math.round(s / 60)} min` : `${Math.max(1, Math.round(s))} s`;
      left = L("{rate} per second, about {eta} left", "{rate} por segundo, faltan unos {eta}", { rate: mb(rate), eta });
    }
    say(read ? L("Copying the memory", "Copiando la memoria") : L("Writing, do not unplug the radio", "Escribiendo, no desenchufes la radio"), left || L("{done} of {total}", "{done} de {total}", { done: mb(done), total: mb(total) }));
    $("pct").textContent = pc(Math.floor(f * 100));
    dial(f);
  };
}

const note = (box, cls, ...texts) => box.replaceChildren(...texts.map((t) => el("p", t, "note " + cls)));
function showError(t) { $("error").hidden = !t; $("error").textContent = t || ""; if (t) face("bad"); }

function explain(e) {
  if (e instanceof UserError) return e.message;
  const m = String(e?.message ?? e);
  if (/Failed to open serial port|already open/i.test(m)) return L("Could not open the port. Close any other programs using it (Arduino, PlatformIO, serial monitors) and try again.", "No pude abrir el puerto. Cerrá otros programas que lo usen (Arduino, PlatformIO, monitores serie) y probá de nuevo.");
  if (S.radio?.lost || /device has been lost|disconnected/i.test(m)) return L("The USB connection was lost. Plug the radio in again and reconnect.", "Se perdió la conexión USB. Volvé a enchufar la radio y conectala otra vez.");
  if (/Failed to connect|Wrong boot mode|No serial data|stream stopped|sync/i.test(m)) return L("The radio did not respond. Check that it is on, try another cable or USB port, and see the help under “Not listed or won't connect”.", "La radio no respondió. Fijate que esté prendida, probá otro cable o puerto USB y mirá la ayuda de “No aparece o no conecta”.");
  return L("Something failed: {message}. The details are in the technical log.", "Algo falló: {message}. El detalle está en el registro técnico.", { message: m });
}

function dlist(box, rows) { box.replaceChildren(...rows.filter((r) => r[1]).flatMap(([k, v]) => [el("dt", k), el("dd", v)])); }

function render() {
  const r = S.radio, i = r?.info, busy = !!S.busy, b = S.backup;
  $("offline").hidden = !!i; $("online").hidden = !i;
  $("s2").classList.toggle("locked", !i);
  const writable = i && i.protectionKnown && !i.encrypted && !i.secureBoot;
  $("s3").classList.toggle("locked", !(i && b && writable));
  $("lock3").textContent = i && !writable
    ? L("Writing is blocked because the chip has protections, or they could not be read. Writing like this could leave the radio unable to start.", "La escritura está bloqueada porque el chip tiene protecciones, o no pude leerlas. Escribir así podría dejar la radio sin arrancar.")
    : L("Enabled once you have a verified backup.", "Se habilita cuando tengas un backup verificado.");
  $("lock3").hidden = !!(i && b && writable);
  document.querySelector("#s2 .lock").hidden = !!i;
  for (const id of ["connect", "restart", "backup", "save", "restore", "baud", "open", "fw", "shot", "live"]) $(id).disabled = busy;
  if (S.live) $("connect").disabled = true;
  // Cambiar de idioma recarga la página: no se puede con la radio conectada ni con un backup a medias.
  $("lang").disabled = busy || !!S.radio || !!S.live || !!S.partial;
  $("lang").title = $("lang").disabled ? L("Disconnect the radio to change the language", "Desconectá la radio para cambiar el idioma") : "";
  $("live").classList.toggle("alt", !!S.live);
  $("live").textContent = S.live ? L("Stop viewing", "Dejar de ver") : L("View the live screen", "Ver la pantalla en vivo");
  $("rec").disabled = !S.live; $("rec").classList.toggle("on", !!S.rec);
  if (!S.rec) $("rec").textContent = L("Record a video", "Grabar un video");
  $("livehint").hidden = !S.live; $("screen").classList.toggle("on", !!S.live);
  $("fw").disabled = $("latest").disabled = busy || !b?.certified;
  $("openlabel").classList.toggle("off", busy); $("fwlabel").classList.toggle("off", $("fw").disabled);
  $("fwhint").textContent = b && !b.certified ? L("To install new firmware you need a checked backup of this same radio.", "Para cargar un firmware nuevo hace falta un backup comprobado de esta misma radio.") : L("The firmware must be a full image in a single .bin.", "El firmware tiene que ser una imagen completa en un solo .bin.");
  $("cancel").hidden = S.busy !== "backup";
  const p = S.partial;
  $("backup").textContent = p && i && p.mac === i.mac && p.done ? `${L("Resume the backup", "Seguir el backup")} (${pc(Math.floor((p.done / p.size) * 100))})` : b ? L("Make another backup", "Hacer otro backup") : L("Make the backup", "Hacer el backup");
  $("bk").hidden = !b;
  const done = { s1: !!i, s2: !!i && !!b, s3: !!i && S.written, s4: false }, next = S.live ? "s4" : ["s1", "s2", "s3"].find((k) => !done[k]);
  for (const k in done) { $(k).classList.toggle("done", done[k]); $(k).classList.toggle("now", k === next); }
  const up = !!S.live || !$("screen").hidden;
  $("radio").classList.toggle("screen", up); $("radio").classList.toggle("live", up);
  (S.live ? $("toolslot") : $("toolhome")).append($("tools"));
  drawDial();
}
const hideScreen = () => { if (!S.live) $("screen").hidden = true; };

async function run(name, fn) {
  if (S.busy) return;
  S.busy = name; showError(""); hideScreen(); stages(null); span = 0; face("work"); render();
  if (name !== "restart") go();                        // arriba se ve cómo viene
  try { wake = await navigator.wakeLock?.request("screen"); } catch { wake = null; }
  let after = null;
  try { after = await fn(); if ($("radio").classList.contains("work")) face("ok"); } catch (e) {
    if (e instanceof Cancelled) { face(); status(L("Backup paused", "Backup en pausa"), S.partial.done / S.partial.size, "warn"); }
    else if (e?.name === "NotFoundError") { face(); status(L("No port selected", "No elegiste ningún puerto"), 0, "warn"); }
    else {
      log("ERROR " + (e?.stack ?? e));
      showError(explain(e) + (name === "write" ? " " + L("The write is incomplete: the radio may not start until you finish it. Reconnect and repeat the operation; your backup can be used to recover it.", "La escritura quedó incompleta: la radio puede no arrancar hasta que la completes. Volvé a conectar y repetí la operación; tu backup sirve para recuperarla.") : ""));
      status(name === "open" ? L("File rejected", "Archivo rechazado") : L("Interrupted", "Se interrumpió"), 0, "bad"); face("bad");
      if (name === "connect" || S.radio?.lost || !S.radio?.port.readable) { await S.radio?.closePort(); S.radio = null; }
    }
  } finally {
    S.busy = null; wake?.release().catch(() => {}); wake = null; render();
  }
  if (after) setTimeout(() => { if (!S.busy) go(after); }, 700);   // y después baja al paso que sigue
}

function connect() {
  return run("connect", async () => {
    const port = (S.port = await navigator.serial.requestPort());
    status(L("Connecting", "Conectando"));
    const radio = (S.radio = new Radio(port, { baud: +$("baud").value, log }));
    await radio.connect();
    const i = await radio.identify();
    if (S.backup && S.backup.mac !== i.mac) S.backup = null;
    dlist($("info"), [[L("Chip", "Chip"), i.chip], [L("Memory", "Memoria"), mb(i.size)], [L("Identifier", "Identificador"), i.mac]]);
    if (!i.protectionKnown) note($("prot"), "warn", L("Could not read the chip's protections. You can make the backup, but writing stays blocked.", "No pude leer las protecciones del chip. Podés hacer el backup, pero la escritura queda bloqueada."));
    else if (i.encrypted) note($("prot"), "warn", L("The memory is encrypted. You can make the backup, but it would only work on this same radio, and writing stays blocked.", "La memoria está cifrada. El backup se puede hacer, pero solo serviría en esta misma radio, y la escritura queda bloqueada."));
    else if (i.secureBoot) note($("prot"), "warn", L("The chip only starts firmware signed by the manufacturer. You can make the backup, but writing stays blocked.", "El chip solo arranca firmware firmado por el fabricante. El backup se puede hacer, pero la escritura queda bloqueada."));
    else note($("prot"), "ok", L("No encryption or secure boot: it can be copied and restored.", "Sin cifrado ni arranque seguro: se puede copiar y restaurar."));
    log(L("{chip}, {size} of memory", "{chip}, memoria de {size}", { chip: i.chip, size: mb(i.size) }));
    S.written = false;
    status(L("Radio connected", "Radio conectada"), 0, "good");
    return S.backup ? "s3" : "s2";
  });
}

function setBackup(data, name, sha, certified, msgCls, ...msg) {
  const i = S.radio.info;
  S.backup = { data, name, sha, certified, mac: i.mac };
  note($("bkmsg"), msgCls, ...msg);
  const parts = i.encrypted ? [] : partitions(data);
  const apps = parts.filter((p) => p.type === 0).map((p) => [p, appInfo(data, p.offset)]).filter(([, a]) => a);
  dlist($("bkinfo"), [[L("File", "Archivo"), name], ["SHA‑256", sha], ...apps.map(([p, a]) => [L("Program in {name}", "Programa en {name}", { name: p.name }), [a.project, a.version, a.date, a.idf && "IDF " + a.idf].filter(Boolean).join(", ") || L("no version data", "sin datos de versión")])]);
  const t = el("table"); const h = t.createTHead().insertRow(); [L("Name", "Nombre"), L("Type", "Tipo"), L("Start", "Inicio"), L("Size", "Tamaño")].forEach((x) => h.append(el("th", x)));
  const body = t.createTBody();
  for (const p of parts) { const r = body.insertRow(); [p.name, p.type === 0 ? L("program", "programa") : p.type === 1 ? L("data", "datos") : String(p.type), "0x" + p.offset.toString(16), mb(p.size)].forEach((x) => r.append(el("td", x))); }
  $("parts").replaceChildren(parts.length ? t : el("p", L("The partition table cannot be read.", "No se puede leer la tabla de particiones."), "soft"));
  for (const p of parts) log(L("partition {name} type={type}/{subtype} start=0x{offset} size=0x{size}", "particion {name} tipo={type}/{subtype} inicio=0x{offset} tam=0x{size}", { name: p.name, type: p.type, subtype: p.subtype, offset: p.offset.toString(16), size: p.size.toString(16) }));
}

function save() {
  const a = el("a"); a.href = URL.createObjectURL(new Blob([S.backup.data], { type: "application/octet-stream" }));
  a.download = S.backup.name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
}

function backup() {
  return run("backup", async () => {
    const i = S.radio.info; S.cancel = false;
    if (S.partial?.mac !== i.mac || S.partial.size !== i.size) S.partial = { mac: i.mac, size: i.size, done: 0, data: new Uint8Array(i.size) };
    const data = await S.radio.backup(S.partial, progress("backup"), () => S.cancel);
    S.partial = null;
    const blank = data.every((b) => b === data[0]);
    if (blank) throw new UserError(L("The memory read back empty. That is not a useful backup: copy the technical log and send it to me.", "La memoria se leyó vacía. Eso no es un backup útil: copiá el registro técnico y pasámelo."));
    const sha = await sha256hex(data), d = new Date(), date = [d.getFullYear(), d.getMonth() + 1, d.getDate()].map((x) => String(x).padStart(2, "0")).join("-");
    setBackup(data, backupName(i, sha, date), sha, true, "ok", L("Backup complete and verified against the radio. It was saved to your downloads folder.", "Backup completo y verificado contra la radio. Se descargó en tu carpeta de descargas."));
    save(); stages(STAGES.backup, 3); status(L("Backup done", "Backup listo"), 1, "good");
    return "s3";
  });
}

async function pick(input) {
  const f = input.files[0]; input.value = "";
  if (!f) return null;
  if (f.size > 64 * 1048576) throw new UserError(L("The file is too large.", "El archivo es demasiado grande."));
  return { name: f.name, data: new Uint8Array(await f.arrayBuffer()) };
}

function openBackup() {
  return run("open", async () => {
    const f = await pick($("open")); if (!f) return;
    const sha = await sha256hex(f.data), c = checkBackup(f.name, f.data, sha, S.radio.info);
    setBackup(f.data, f.name, sha, c.certified, c.certified ? "ok" : "warn", ...(c.certified ? [L("This is a backup of this radio and it is intact.", "Es un backup de esta radio y está intacto.")] : c.warnings));
    status(L("Backup opened", "Backup abierto"), 0, "good");
    return "s3";
  });
}

function ask(title, texts, yes) {
  $("dt").textContent = title; $("db").replaceChildren(...texts.map((t) => el("p", t))); $("dyes").textContent = yes;
  const d = $("dlg"); d.returnValue = ""; d.showModal(); $("dno").focus();
  return new Promise((r) => d.addEventListener("close", () => r(d.returnValue === "si"), { once: true }));
}

async function write(data, done) {
  $("wmsg").replaceChildren();
  const n = await S.radio.write(data, progress("write"));
  note($("wmsg"), "ok", n ? done : L("The radio already had exactly that content. Nothing needed to be written.", "La radio ya tenía exactamente ese contenido. No hizo falta escribir nada."));
  const b = el("button", L("Restart the radio", "Reiniciar la radio")), row = el("div", null, "row");
  b.onclick = () => { if (!S.busy) { $("wmsg").replaceChildren(); restart(); } };
  row.append(b); $("wmsg").append(row);
  S.written = true;
  stages(STAGES.write, 3); status(L("Write verified", "Escritura verificada"), 1, "good");
  return "s3";
}

async function restore() {
  const b = S.backup, warn = b.certified ? [] : [L("Warning: could not check that this file belongs to this radio. You could lose the H-RADIO activation.", "Atención: no pude comprobar que este archivo sea de esta radio. Podrías perder la activación de H-RADIO.")];
  if (!(await ask(L("Restore the backup?", "¿Restaurar el backup?"), [...warn, L("The memory will be the same as in {name}. Anything you changed afterwards will be lost.", "La memoria va a quedar igual que en {name}. Se pierde lo que hayas cambiado después.", { name: b.name }), L("Do not unplug the radio until it finishes.", "No desenchufes la radio hasta que termine.")], L("Restore", "Restaurar")))) return;
  return run("write", () => write(b.data, L("Backup restored and verified. Restart the radio to use it.", "Backup restaurado y verificado. Reiniciá la radio para usarla.")));
}

// La web publicada en GitHub trae al lado la última versión. Abierta desde un archivo no hay nada que buscar.
let last = null;
async function findLatest() {
  if (!location.protocol.startsWith("http")) return;
  try {
    const r = await fetch("firmware/ultima.json", { cache: "no-store" });
    if (!r.ok) return;
    const v = await r.json();
    if (!/^[\w.-]+\.bin$/.test(v.file) || !/^[0-9a-f]{64}$/.test(v.sha256)) return;
    last = v;
    $("latest").textContent = L("Install HamOS 25 {version}", "Cargar HamOS 25 {version}", { version: v.version });
    $("notes").textContent = {
      en: v.notes,
      es: v.notes_es ?? v.notes,
      fr: v.notes_fr ?? v.notes_en ?? v.notes,
      "pt-BR": v.notes_pt ?? v.notes_br ?? v.notes_en ?? v.notes,
      "zh-Hans": v.notes_zh ?? v.notes_zh_hans ?? v.notes_en ?? v.notes,
    }[lang] ?? v.notes ?? "";
    $("latest").hidden = $("news").hidden = false;
  } catch { /* sin versión publicada: queda cargar un archivo */ }
}
async function getLatest() {
  status(L("Downloading the latest version", "Bajando la última versión"));
  const r = await fetch(`firmware/${last.file}`, { cache: "no-store" }).catch(() => null);
  if (!r?.ok) throw new UserError(L("Could not download the latest version. Check your internet connection and try again.", "No pude bajar la última versión. Revisá la conexión a internet y probá de nuevo."));
  const data = new Uint8Array(await r.arrayBuffer());
  if (await sha256hex(data) !== last.sha256) throw new UserError(L("The downloaded version is incomplete or altered. Reload the page and try again.", "La versión bajada llegó incompleta o cambiada. Recargá la página y probá de nuevo."));
  return { name: last.file, data };
}

async function firmware(get) {
  let f, kept = null;
  await run("open", async () => {
    const x = await get();
    if (!x) return;
    checkFirmware(x.data, S.radio.info);
    status(L("Checking the radio's settings", "Mirando los ajustes de la radio"));
    kept = keepSettings(x.data, await S.radio.read(0x8000, KEEP_SIZE));
    status(L("Radio connected", "Radio conectada"));
    f = x;
  });
  if (!f) return;
  const what = kept
    ? [L("{name} ({size}) will replace the version of HamOS 25 on the radio. Your settings, memories and Wi‑Fi networks are kept.", "{name} ({size}) va a reemplazar a la versión de HamOS 25 que tiene la radio. Tus ajustes, memorias y redes Wi‑Fi se conservan.", { name: f.name, size: mb(f.data.length) })]
    : [L("{name} ({size}) will replace the radio's current program, along with its settings. If it is H-RADIO, its activation too.", "{name} ({size}) va a reemplazar el programa actual de la radio, junto con sus ajustes. Si es H-RADIO, también su activación.", { name: f.name, size: mb(f.data.length) })];
  if (!(await ask(L("Install this firmware?", "¿Cargar este firmware?"), [...what, L("To go back to H-RADIO you will need the backup file. Make sure you have it saved.", "Para volver a H-RADIO vas a necesitar el archivo del backup. Confirmá que lo tenés guardado."), L("Do not unplug the radio until it finishes.", "No desenchufes la radio hasta que termine.")], L("Install the firmware", "Cargar el firmware")))) return;
  return run("write", () => write(kept ?? f.data, L("Firmware installed and verified. Restart the radio to try it.", "Firmware cargado y verificado. Reiniciá la radio para probarlo.")));
}

// ---- pantalla de la radio ----
const stamp = () => { const d = new Date(), z = (n) => String(n).padStart(2, "0"); return `${d.getFullYear()}-${z(d.getMonth() + 1)}-${z(d.getDate())}_${z(d.getHours())}-${z(d.getMinutes())}-${z(d.getSeconds())}`; };
function download(blob, name) { const a = el("a"); a.href = URL.createObjectURL(blob); a.download = name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000); }
const show = (px) => $("screen").getContext("2d").putImageData(new ImageData(new Uint8ClampedArray(px.buffer), 480, 320), 0, 0);
const savePng = () => new Promise((r) => $("screen").toBlob((b) => { download(b, `HamOS25_${stamp()}.png`); log(L("Screenshot downloaded", "Captura descargada"), "good"); if (!S.live) say(L("Screenshot downloaded", "Captura descargada")); r(); }, "image/png"));

async function screenPort() {
  if (S.radio) { const r = S.radio; S.radio = null; S.port = r.port; await r.restart(); }   // sale del modo de carga y vuelve a arrancar
  return (S.port ??= await navigator.serial.requestPort());
}

async function shot() {
  if (S.live) return savePng();
  return run("shot", async () => {
    const port = await screenPort();
    status(L("Requesting the screenshot", "Pidiendo la captura"));
    let px;
    try { px = await takeShot(port); } catch (e) { S.port = null; throw e instanceof ShotError ? new UserError(e.message) : e; }
    $("screen").hidden = false;
    show(px);
    await savePng();
  });
}

function live() {
  if (S.live) return S.live.stop();
  return run("live", async () => {
    const port = await screenPort();
    status(L("Waiting for the screen", "Esperando la pantalla"));
    let first, dirty = false;
    const got = new Promise((ok, no) => { first = { ok, no }; });
    got.catch(() => {});
    const link = new LiveLink(port, {
      onFrame: (px) => { first.ok(); if (!dirty) { dirty = true; setTimeout(() => { dirty = false; show(px); }, 15); } },
      onShot: () => { savePng(); },
      onEnd: (e) => {
        first.no(e ?? new Cancelled());
        if (S.live !== link) return;
        S.live = null;
        S.rec?.stop();
        if (e) { S.port = null; log("ERROR " + e.message); showError(L("The connection to the radio was lost.", "Se cortó la conexión con la radio.")); }
        $("screen").hidden = true; status(L("Live screen stopped", "Pantalla en vivo detenida")); render();
      },
    });
    try { await link.start(); } catch (e) { S.port = null; throw e; }
    const late = setTimeout(() => first.no(new UserError(L("The radio did not send its screen. Check that it is on and running HamOS 25 version 0.4 or newer.", "La radio no mandó la pantalla. Fijate que esté prendida y que tenga HamOS 25, versión 0.4 o una más nueva."))), 12000);
    try { await got; } catch (e) { S.port = null; await link.stop(); throw e; } finally { clearTimeout(late); }
    S.live = link;
    $("screen").hidden = false;
    status(L("Live screen", "Pantalla en vivo"), 0, "good");
  });
}

// El video se graba al doble de tamaño, sin suavizar, para que se lea bien.
function record() {
  if (S.rec) return S.rec.stop();
  const type = ["video/mp4;codecs=avc1.42E01F", "video/webm;codecs=vp9", "video/webm"].find((t) => MediaRecorder.isTypeSupported(t));
  if (!type) return showError(L("This browser cannot record video.", "Este navegador no puede grabar video."));
  const c = el("canvas"), g = Object.assign(c, { width: 960, height: 640 }).getContext("2d"), parts = [], t0 = Date.now();
  const draw = () => {
    g.imageSmoothingEnabled = false; g.drawImage($("screen"), 0, 0, 960, 640);
    const s = Math.floor((Date.now() - t0) / 1000);
    $("rec").textContent = `${L("Finish the video", "Terminar el video")} (${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")})`;
  };
  draw();
  const rec = new MediaRecorder(c.captureStream(25), { mimeType: type, videoBitsPerSecond: 5000000 }), timer = setInterval(draw, 40);
  rec.ondataavailable = (e) => { if (e.data.size) parts.push(e.data); };
  rec.onstop = () => {
    clearInterval(timer); S.rec = null;
    download(new Blob(parts, { type }), `HamOS25_${stamp()}.${type.startsWith("video/mp4") ? "mp4" : "webm"}`);
    log(L("Video downloaded", "Video descargado"), "good"); render();
  };
  rec.start(1000);
  S.rec = rec; render();
}

{
  const c = $("screen"), send = (t) => S.live?.send(t);
  let down = 0, at = 0;   // los dos botones de abajo a la izquierda distinguen toque corto y largo; el resto se manda al apoyar
  c.onpointerdown = (e) => {
    const r = c.getBoundingClientRect(), x = Math.min(479, Math.max(0, Math.floor(((e.clientX - r.left) * 480) / r.width))), y = Math.min(319, Math.max(0, Math.floor(((e.clientY - r.top) * 320) / r.height)));
    if (x < 240 && y >= 272) { at = x; down = setTimeout(() => { down = 0; send(`H${at},295;`); }, 500); }
    else send(`P${x},${y};`);
  };
  for (const k of ["pointerup", "pointerleave", "pointercancel"]) c.addEventListener(k, () => { if (down) { clearTimeout(down); down = 0; send(`P${at},295;`); } });
  let roll = 0;
  c.addEventListener("wheel", (e) => {
    if (!S.live) return;
    e.preventDefault();
    roll += e.deltaMode ? e.deltaY * 40 : e.deltaY;
    for (; Math.abs(roll) >= 100; roll -= Math.sign(roll) * 100) send(roll < 0 ? "+" : "-");   // hacia arriba, sube
  }, { passive: false });
  c.onkeydown = (e) => { const k = { ArrowUp: "+", ArrowRight: "+", ArrowDown: "-", ArrowLeft: "-", Enter: "K" }[e.key]; if (k && S.live) { e.preventDefault(); send(k); } };
}

$("lang").value = lang;
$("lang").onchange = () => setLang($("lang").value);
$("live").onclick = live;
$("rec").onclick = record;
$("shot").onclick = shot;
$("connect").onclick = connect;
$("backup").onclick = backup;
$("cancel").onclick = () => { S.cancel = true; $("status").textContent = L("Pausing", "Pausando"); };
$("save").onclick = save;
$("restore").onclick = restore;
$("open").onchange = openBackup;
$("fw").onchange = () => firmware(() => pick($("fw")));
$("latest").onclick = () => firmware(getLatest);
findLatest();
$("dyes").onclick = () => $("dlg").close("si");
$("dno").onclick = () => $("dlg").close("");
const restart = () => run("restart", async () => { const r = S.radio; S.radio = null; await r.restart(); status(L("Radio restarted and disconnected", "Radio reiniciada y desconectada"), 0, "good"); });
$("restart").onclick = restart;
$("copy").onclick = async () => { await navigator.clipboard.writeText(lines.join("\n")); $("copy").textContent = L("Copied", "Copiado"); setTimeout(() => ($("copy").textContent = L("Copy", "Copiar")), 1500); };
addEventListener("beforeunload", (e) => { if (S.busy === "backup" || S.busy === "write") e.preventDefault(); });
addEventListener("resize", drawDial);
const measure = new ResizeObserver(() => document.documentElement.style.setProperty("--top", ($("radio").classList.contains("live") ? 0 : $("radio").offsetHeight) + "px"));
measure.observe($("radio"));

if (!navigator.serial) {
  $("noserial").hidden = false;
  $("noserial").textContent = L("This browser cannot talk to the USB port. Open this page in Chrome or Edge on a computer.", "Este navegador no puede hablar con el puerto USB. Abrí esta página en Chrome o Edge, en una computadora.");
} else {
  navigator.serial.addEventListener("disconnect", (e) => {
    if (e.target === S.port || e.port === S.port) S.port = null;
    const r = S.radio; if (!r || (e.target !== r.port && e.port !== r.port)) return;
    r.markLost();
    if (!S.busy) { r.closePort(); S.radio = null; status(L("The radio was disconnected", "Se desconectó la radio"), 0, "warn"); render(); }
  });
}
log(navigator.userAgent.match(/(Edg|Chrome)\/\d+/)?.[0].replace("/", " ") ?? L("Unrecognized browser", "Navegador sin reconocer"));
log(L("Plug in the radio and click Connect the radio", "Enchufá la radio y tocá Conectar la radio"), "step");
dial(0);
if (navigator.serial) render(); else { render(); $("connect").disabled = $("shot").disabled = $("live").disabled = true; }
