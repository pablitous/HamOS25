// Arma web/index.html: un solo archivo, sin dependencias externas.
import { build } from "esbuild"; import fs from "fs"; import path from "path"; import { fileURLToPath } from "url";
const here = path.dirname(fileURLToPath(import.meta.url)), at = (...p) => path.join(here, ...p);
// Se usa el stub v1 de Espressif (el clásico) para los chips que puede tener la radio: es el que se probó de punta a punta.
const stubs = { name: "stubs", setup(b) {
  b.onResolve({ filter: /^esp-flasher-stub\// }, (a) => {
    const f = at("stubs", path.basename(a.path));
    return fs.existsSync(f) ? { path: f } : { path: a.path, namespace: "sin-stub" };
  });
  b.onLoad({ filter: /.*/, namespace: "sin-stub" }, () => ({ contents: 'import { L } from "./i18n.js"; throw new Error(L("Chip not supported by this page", "Chip no soportado por esta web"))', loader: "js", resolveDir: here }));
} };
const r = await build({ entryPoints: [at("app.js")], bundle: true, minify: true, format: "esm", target: "chrome111", write: false, charset: "utf8", legalComments: "inline", plugins: [stubs] });
const js = r.outputFiles[0].text.replaceAll("</script", "<\\/script");
const fonts = [["Barlow", 400, "normal", "barlow-latin-400-normal"], ["Barlow", 600, "normal", "barlow-latin-600-normal"], ["Barlow Semi Condensed", 700, "italic", "barlow-semi-condensed-latin-700-italic"]]
  .map(([name, weight, style, file]) => `@font-face{font-family:"${name}";font-weight:${weight};font-style:${style};src:url(data:font/woff2;base64,${fs.readFileSync(at("fonts", file + ".woff2")).toString("base64")}) format("woff2")}`).join("\n");
fs.writeFileSync(at("..", "index.html"), fs.readFileSync(at("page.html"), "utf8").replace("/*FONTS*/", () => fonts).replace("/*APP*/", () => js));
console.log("web/index.html", fs.statSync(at("..", "index.html")).size);
