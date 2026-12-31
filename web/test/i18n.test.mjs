import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import fr from "../src/fr.js";
import ptBR from "../src/pt-BR.js";
import zhHans from "../src/zh-Hans.js";
import { LANGUAGES, DICTIONARIES, normalizeLang, resolveLang, format } from "../src/i18n.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const src = path.join(here, "..", "src");
const root = path.join(here, "..");

// Junta los textos en inglés/español de todas las llamadas L("en", "es") y de page.html.
function sourceStrings() {
  const pairs = new Map();
  const files = ["app.js", "core.js", "live.js", "shot.js", "build.mjs"];
  const call = /\bL\(\s*("(?:\\.|[^"\\])*")\s*,\s*("(?:\\.|[^"\\])*")/g;
  for (const file of files) {
    const code = fs.readFileSync(path.join(src, file), "utf8");
    let m;
    while ((m = call.exec(code))) {
      const en = JSON.parse(m[1]), es = JSON.parse(m[2]);
      if (pairs.has(en)) assert.equal(pairs.get(en), es, `Spanish differs for ${JSON.stringify(en)}`);
      pairs.set(en, es);
    }
  }
  const html = fs.readFileSync(path.join(src, "page.html"), "utf8");
  let m;
  const text = /<([a-z0-9]+)\b[^>]*\bdata-es="([^"]*)"[^>]*>([^<]*)<\/\1>/gi;
  while ((m = text.exec(html))) {
    const [, , es, en] = m;
    if (pairs.has(en)) assert.equal(pairs.get(en), es, `Spanish differs for ${JSON.stringify(en)}`);
    pairs.set(en, es);
  }
  const labels = /<[^>]*\bdata-es-label="[^"]*"[^>]*>/gi;
  while ((m = labels.exec(html))) {
    const tag = m[0];
    const en = tag.match(/\baria-label="([^"]*)"/i)?.[1];
    const es = tag.match(/\bdata-es-label="([^"]*)"/i)?.[1];
    assert.ok(en && es, `data-es-label without aria-label: ${tag}`);
    if (pairs.has(en)) assert.equal(pairs.get(en), es, `Spanish differs for ${JSON.stringify(en)}`);
    pairs.set(en, es);
  }
  return pairs;
}

const placeholders = (s) => [...new Set([...s.matchAll(/\{([A-Za-z0-9_]+)\}/g)].map((m) => m[1]))].sort().join(",");

test("French, Brazilian Portuguese and Simplified Chinese cover every source string", () => {
  const pairs = sourceStrings();
  assert.ok(pairs.size > 150, `expected a broad string inventory, got ${pairs.size}`);
  for (const [code, dict] of Object.entries(DICTIONARIES)) {
    assert.deepEqual(Object.keys(dict).sort(), [...pairs.keys()].sort(), `${code} keys do not match the source strings`);
    for (const [en, es] of pairs) {
      const tr = dict[en];
      assert.equal(typeof tr, "string", `${code} missing ${JSON.stringify(en)}`);
      assert.ok(tr.trim().length > 0, `${code} has an empty translation for ${JSON.stringify(en)}`);
      assert.equal(placeholders(tr), placeholders(en), `${code} placeholders differ for ${JSON.stringify(en)}`);
      assert.equal(placeholders(es), placeholders(en), `Spanish placeholders differ for ${JSON.stringify(en)}`);
    }
  }
});

test("page.html exposes a language dropdown with every supported language", () => {
  const html = fs.readFileSync(path.join(src, "page.html"), "utf8");
  assert.match(html, /<select\s+id="lang"[^>]*aria-label="Language"[^>]*data-es-label="Idioma"/);
  for (const l of LANGUAGES) {
    const option = html.match(new RegExp(`<option\\s+value="${l.code.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")}"[^>]*>([^<]+)</option>`));
    assert.ok(option, `missing option ${l.code}`);
    assert.equal(option[1], l.label);
  }
  for (const tag of html.match(/<[^>]*\baria-label="[^"]*"[^>]*>/g) ?? []) {
    assert.match(tag, /\bdata-es-label="[^"]*"/, `aria-label without Spanish translation: ${tag}`);
  }
  for (const selector of ["#scale", "#screen", "aside"]) {
    assert.ok(html.includes(`id="${selector.slice(1)}"`) || html.includes(`<aside`), `missing ${selector}`);
  }
});

test("language normalization, aliases, query precedence, persistence and fallback", () => {
  assert.equal(normalizeLang("en"), "en");
  assert.equal(normalizeLang("es-AR"), "es");
  assert.equal(normalizeLang("fr-FR"), "fr");
  assert.equal(normalizeLang("pt"), "pt-BR");
  assert.equal(normalizeLang("pt_BR"), "pt-BR");
  assert.equal(normalizeLang("zh"), "zh-Hans");
  assert.equal(normalizeLang("zh-CN"), "zh-Hans");
  assert.equal(normalizeLang("zh_Hans"), "zh-Hans");
  assert.equal(normalizeLang("zh-Hant"), null);
  assert.equal(normalizeLang("xx"), null);
  assert.equal(normalizeLang(null), null);

  assert.equal(resolveLang("?lang=fr", "zh-Hans"), "fr", "query wins over stored value");
  assert.equal(resolveLang("?lang=xx", "pt-BR"), "pt-BR", "invalid query falls back to stored value");
  assert.equal(resolveLang("?lang=xx", "xx"), "en", "invalid query and stored value fall back to English");
  assert.equal(resolveLang("", null), "en");
  assert.equal(resolveLang("?lang=zh-cn"), "zh-Hans");
});

let loadCount = 0;
async function load(search, savedValue = null) {
  const store = new Map();
  if (savedValue != null) store.set("hamos25.lang", savedValue);
  let replaced = null;
  globalThis.localStorage = {
    getItem: (k) => (store.has(k) ? store.get(k) : null),
    setItem: (k, v) => store.set(k, String(v)),
  };
  globalThis.location = {
    search,
    href: `https://example.test/hamos25/?keep=1${search ? `&${search.replace(/^\?/, "")}` : ""}`,
    replace: (u) => { replaced = String(u); },
  };
  const mod = await import(`../src/i18n.js?case=${++loadCount}&lang=${encodeURIComponent(search)}&saved=${encodeURIComponent(savedValue ?? "")}`);
  return { mod, store, replaced: () => replaced };
}

test("L selects English, Spanish, French, Portuguese and Chinese and interpolates templates", () => {
  const cases = [
    ["?lang=en", "Not connected", "Desconectado", "Not connected"],
    ["?lang=es", "Not connected", "Desconectado", "Desconectado"],
    ["?lang=fr", "Not connected", "Desconectado", "Non connecté"],
    ["?lang=pt-BR", "Not connected", "Desconectado", "Desconectado"],
    ["?lang=zh-Hans", "Not connected", "Desconectado", "未连接"],
  ];
  return (async () => {
  for (const [search, en, es, expected] of cases) {
    const { mod } = await load(search);
    assert.equal(mod.lang, normalizeLang(new URLSearchParams(search).get("lang")));
    assert.equal(mod.L(en, es), expected);
  }
  })();
});

test("templates interpolate variables and missing translations fall back to English", async () => {
  const vars = { chip: "ESP32-S3", size: "16 MB" };
  const expected = {
    en: "ESP32-S3, 16 MB of memory",
    es: "ESP32-S3, memoria de 16 MB",
    fr: "ESP32-S3, 16 MB de mémoire",
    "pt-BR": "ESP32-S3, 16 MB de memória",
    "zh-Hans": "ESP32-S3，存储器 16 MB",
  };
  for (const [code, output] of Object.entries(expected)) {
    const { mod } = await load(`?lang=${code}`);
    assert.equal(mod.L("{chip}, {size} of memory", "{chip}, memoria de {size}", vars), output);
    assert.equal(mod.L("Not in any dictionary", "Tampoco en español"), code === "es" ? "Tampoco en español" : "Not in any dictionary");
    if (code !== "en") assert.equal(mod.format("a={a}, z={z}", { a: 0, z: "ok" }), "a=0, z=ok");
  }
  const es = await load("?lang=es");
  assert.equal(es.mod.L("Not in any dictionary", "Solo en español"), "Solo en español");
  assert.equal(format("{x} {y}", { x: 1, missing: 2 }), "1 {y}");
});

test("locale metadata and formatting follow the selected language", async () => {
  const checks = {
    en: { htmlLang: "en", numberLocale: "en-US", timeLocale: "en-GB", percent: "42%" },
    es: { htmlLang: "es-AR", numberLocale: "es-AR", timeLocale: "es-AR", percent: "42 %" },
    fr: { htmlLang: "fr-FR", numberLocale: "fr-FR", timeLocale: "fr-FR", percent: "42 %" },
    "pt-BR": { htmlLang: "pt-BR", numberLocale: "pt-BR", timeLocale: "pt-BR", percent: "42%" },
    "zh-Hans": { htmlLang: "zh-Hans", numberLocale: "zh-CN", timeLocale: "zh-CN", percent: "42%" },
  };
  for (const [code, want] of Object.entries(checks)) {
    const { mod } = await load(`?lang=${code}`);
    assert.equal(mod.locale.htmlLang, want.htmlLang);
    assert.equal(mod.locale.numberLocale, want.numberLocale);
    assert.equal(mod.locale.timeLocale, want.timeLocale);
    assert.equal(mod.locale.percent(42), want.percent);
    assert.equal((1234.5).toLocaleString(mod.locale.numberLocale), (1234.5).toLocaleString(want.numberLocale));
    assert.ok(new Date("2026-01-02T15:04:05Z").toLocaleTimeString(mod.locale.timeLocale, { hour12: false }).length > 0);
  }
  const app = fs.readFileSync(path.join(src, "app.js"), "utf8");
  const core = fs.readFileSync(path.join(src, "core.js"), "utf8");
  assert.doesNotMatch(app, /toLocale(?:Time)?String\("(?:en-GB|en-US|es-AR)"/);
  assert.doesNotMatch(core, /toLocaleString\("(?:en-US|es-AR)"/);
});

test("setLang persists the canonical code, preserves other query parameters and reloads", async () => {
  const { mod, store, replaced } = await load("?lang=fr&keep=1");
  mod.setLang("pt");
  assert.equal(store.get("hamos25.lang"), "pt-BR");
  const url = new URL(replaced());
  assert.equal(url.searchParams.get("lang"), "pt-BR");
  assert.equal(url.searchParams.get("keep"), "1");
  mod.setLang("zh-CN");
  assert.equal(store.get("hamos25.lang"), "zh-Hans");
  assert.equal(new URL(replaced()).searchParams.get("lang"), "zh-Hans");
});

test("localStorage access failures fall back safely", async () => {
  globalThis.localStorage = {
    getItem() { throw new Error("blocked"); },
    setItem() { throw new Error("blocked"); },
  };
  let replaced = null;
  globalThis.location = { search: "?lang=fr", href: "https://example.test/?x=1", replace: (u) => { replaced = String(u); } };
  const mod = await import("../src/i18n.js?test=storage-denied");
  assert.equal(mod.lang, "fr");
  assert.doesNotThrow(() => mod.setLang("zh-Hans"));
  assert.equal(new URL(replaced).searchParams.get("lang"), "zh-Hans");
});

function fakeElement(tag, { text = "", attrs = {} } = {}) {
  const el = {
    tagName: tag.toUpperCase(),
    textContent: text,
    dataset: {},
    attrs: { ...attrs },
    getAttribute(k) { return this.attrs[k] ?? null; },
    setAttribute(k, v) { this.attrs[k] = String(v); },
    set id(v) { this._id = v; },
  };
  for (const [k, v] of Object.entries(attrs)) {
    if (k.startsWith("data-")) {
      const key = k.slice(5).replace(/-([a-z])/g, (_, c) => c.toUpperCase());
      el.dataset[key] = v;
    }
  }
  return el;
}

test("translatePage translates text, ARIA labels, document language and the dropdown", async () => {
  for (const [search, expectedText, expectedLabel, expectedLang, expectedValue] of [
    ["?lang=en", "Not connected", "Technical log", "en", "en"],
    ["?lang=es", "Sin conexión", "Registro técnico", "es-AR", "es"],
    ["?lang=fr", "Non connecté", "Journal technique", "fr-FR", "fr"],
    ["?lang=pt-BR", "Desconectado", "Registro técnico", "pt-BR", "pt-BR"],
    ["?lang=zh-Hans", "未连接", "技术日志", "zh-Hans", "zh-Hans"],
  ]) {
    const textEl = fakeElement("span", { text: "Not connected", attrs: { "data-es": "Sin conexión" } });
    const labelEl = fakeElement("aside", { attrs: { "aria-label": "Technical log", "data-es-label": "Registro técnico" } });
    const select = fakeElement("select", { attrs: { id: "lang" } });
    select.value = "";
    const document = {
      documentElement: { lang: "" },
      querySelectorAll(selector) {
        if (selector === "[data-es]") return [textEl];
        if (selector === "[data-es-label]") return [labelEl];
        return [];
      },
      getElementById(id) { return id === "lang" ? select : null; },
    };
    globalThis.document = document;
    const { mod } = await load(search);
    mod.translatePage();
    assert.equal(document.documentElement.lang, expectedLang);
    assert.equal(textEl.textContent, expectedText);
    assert.equal(labelEl.getAttribute("aria-label"), expectedLabel);
    assert.equal(select.value, expectedValue);
    assert.equal(textEl.dataset.en, "Not connected");
    assert.equal(labelEl.dataset.enLabel, "Technical log");
  }
});

test("language change remains disabled while busy, connected or viewing live", () => {
  const app = fs.readFileSync(path.join(src, "app.js"), "utf8");
  assert.match(app, /\$\("lang"\)\.disabled = busy \|\| !!S\.radio \|\| !!S\.live \|\| !!S\.partial;/);
  assert.match(app, /\$\("lang"\)\.title = \$\("lang"\)\.disabled \? L\("Disconnect the radio to change the language"/);
  assert.match(app, /\$\("lang"\)\.onchange = \(\) => setLang\(\$\("lang"\)\.value\);/);
});

test("built web/index.html contains the new translations and dropdown", () => {
  const built = fs.readFileSync(path.join(root, "index.html"), "utf8");
  assert.ok(!built.includes("/*APP*/") && !built.includes("/*FONTS*/"), "index.html was not built");
  for (const needle of ['value="fr"', 'value="pt-BR"', 'value="zh-Hans"', "Non connecté", "Desconectado", "未连接", "Journal technique", "技术日志"]) {
    assert.ok(built.includes(needle), `built index.html is missing ${needle}`);
  }
});
