// Idioma de la web. Cada texto se escribe en los dos: L("English", "Español") en el código y data-es="Español" en page.html.
// Se elige con ?lang=es o ?lang=en, o con el botón de arriba, y queda guardado. Si no, inglés.
const KEY = "hamos25.lang", valid = (l) => l === "en" || l === "es";
const saved = () => { try { return localStorage.getItem(KEY); } catch { return null; } };
export const lang = [new URLSearchParams(globalThis.location?.search ?? "").get("lang"), saved()].find(valid) ?? "en";
export const L = (en, es) => (lang === "es" ? es : en);

// Recarga la página: los textos se arman una sola vez, al abrirla.
export function setLang(l) {
  try { localStorage.setItem(KEY, l); } catch { /* sin permiso para guardar: queda en la dirección */ }
  const u = new URL(location.href);
  u.searchParams.set("lang", l);
  location.replace(u);
}

export function translatePage() {
  document.documentElement.lang = L("en", "es-AR");
  if (lang !== "es") return;
  for (const e of document.querySelectorAll("[data-es]")) e.textContent = e.dataset.es;
  for (const e of document.querySelectorAll("[data-es-label]")) e.setAttribute("aria-label", e.dataset.esLabel);
}
