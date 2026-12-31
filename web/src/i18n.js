// Idioma de la web. Cada texto se escribe en inglés y español en el código: L("English", "Español", {vars}),
// y en page.html con data-es="Español" (o data-es-label="..."). Las demás traducciones viven en fr.js, pt-BR.js y zh-Hans.js.
// Se elige con ?lang=xx o con el desplegable de arriba, y queda guardado. Si no, inglés.
import fr from "./fr.js";
import ptBR from "./pt-BR.js";
import zhHans from "./zh-Hans.js";

const KEY = "hamos25.lang";

export const LANGUAGES = [
  { code: "en", label: "English", htmlLang: "en", numberLocale: "en-US", timeLocale: "en-GB", percent: (n) => `${n}%` },
  { code: "es", label: "Español", htmlLang: "es-AR", numberLocale: "es-AR", timeLocale: "es-AR", percent: (n) => `${n} %` },
  { code: "fr", label: "Français", htmlLang: "fr-FR", numberLocale: "fr-FR", timeLocale: "fr-FR", percent: (n) => `${n} %` },
  { code: "pt-BR", label: "Português (Brasil)", htmlLang: "pt-BR", numberLocale: "pt-BR", timeLocale: "pt-BR", percent: (n) => `${n}%` },
  { code: "zh-Hans", label: "简体中文", htmlLang: "zh-Hans", numberLocale: "zh-CN", timeLocale: "zh-CN", percent: (n) => `${n}%` },
];
const CODES = new Set(LANGUAGES.map((l) => l.code));
const ALIASES = new Map([
  ["en", "en"], ["en-us", "en"], ["en-gb", "en"],
  ["es", "es"], ["es-ar", "es"], ["es-es", "es"],
  ["fr", "fr"], ["fr-fr", "fr"],
  ["pt", "pt-BR"], ["pt-br", "pt-BR"],
  ["zh", "zh-Hans"], ["zh-cn", "zh-Hans"], ["zh-sg", "zh-Hans"], ["zh-hans", "zh-Hans"], ["zh-hans-cn", "zh-Hans"],
]);
export const DICTIONARIES = { fr, "pt-BR": ptBR, "zh-Hans": zhHans };

export function normalizeLang(value) {
  if (typeof value !== "string") return null;
  const s = value.trim().toLowerCase().replaceAll("_", "-");
  const code = ALIASES.get(s);
  return code && CODES.has(code) ? code : null;
}

export const saved = () => {
  try { return normalizeLang(globalThis.localStorage?.getItem(KEY)); } catch { return null; }
};

export function resolveLang(search = globalThis.location?.search ?? "", persisted = saved()) {
  const asked = new URLSearchParams(search).get("lang");
  return normalizeLang(asked) ?? normalizeLang(persisted) ?? "en";
}

export const lang = resolveLang();
export const locale = LANGUAGES.find((l) => l.code === lang) ?? LANGUAGES[0];

export function format(text, vars) {
  if (!vars) return text;
  return String(text).replace(/\{([A-Za-z0-9_]+)\}/g, (all, k) => (vars[k] == null ? all : String(vars[k])));
}

// Devuelve el texto del idioma activo. Si falta una traducción, cae al inglés.
export function L(en, es = en, vars) {
  const text = lang === "en" ? en : lang === "es" ? es : DICTIONARIES[lang]?.[en] ?? en;
  return vars ? format(text, vars) : text;
}

// Recarga la página: los textos se arman una sola vez, al abrirla.
export function setLang(l) {
  const code = normalizeLang(l) ?? "en";
  try { globalThis.localStorage?.setItem(KEY, code); } catch { /* sin permiso para guardar: queda en la dirección */ }
  const u = new URL(globalThis.location.href);
  u.searchParams.set("lang", code);
  globalThis.location.replace(u);
}

// Traduce textos y atributos estáticos de page.html. El inglés original queda guardado en data-en*.
export function translatePage() {
  document.documentElement.lang = locale.htmlLang;
  for (const e of document.querySelectorAll("[data-es]")) {
    if (e.dataset.en == null) e.dataset.en = e.textContent;
    e.textContent = lang === "es" ? e.dataset.es : lang === "en" ? e.dataset.en : DICTIONARIES[lang]?.[e.dataset.en] ?? e.dataset.en;
  }
  for (const e of document.querySelectorAll("[data-es-label]")) {
    if (e.dataset.enLabel == null) e.dataset.enLabel = e.getAttribute("aria-label") ?? "";
    e.setAttribute("aria-label", lang === "es" ? e.dataset.esLabel : lang === "en" ? e.dataset.enLabel : DICTIONARIES[lang]?.[e.dataset.enLabel] ?? e.dataset.enLabel);
  }
  const select = document.getElementById?.("lang");
  if (select && "value" in select) select.value = lang;
}
