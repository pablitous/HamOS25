"""Genera src/ui/font_data.h desde Barlow Semi Condensed (licencia OFL).
Uso: pip install fonttools brotli pillow; npm i @fontsource/barlow-semi-condensed
     python tools/fonts.py carpeta/con/los/woff2"""
import io, pathlib, sys
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

src = pathlib.Path(sys.argv[1])
TEXT = "".join(map(chr, range(32, 127))) + "áéíóúüñÁÉÍÓÚÜÑ¿¡°·±−‹›µ"
NUM = "0123456789."
FONTS = [("R14", 500, 14, TEXT), ("R16", 500, 16, TEXT), ("R19", 500, 19, TEXT), ("B15", 700, 15, TEXT),
         ("B18", 700, 18, TEXT), ("B22", 700, 22, TEXT), ("B48", 700, 48, "".join(c for c in map(chr, range(32, 127)) if c.isalnum() or c in " -")), ("N32", 700, 32, NUM), ("N40", 700, 40, NUM), ("N68", 700, 68, NUM)]
ttf = {}
for w in (500, 700):
    f = TTFont(src / f"barlow-semi-condensed-latin-{w}-normal.woff2")
    missing = [c for c in TEXT if ord(c) not in f.getBestCmap()]
    if missing: sys.exit(f"Faltan letras en {w}: {missing}")
    f.flavor = None
    b = io.BytesIO(); f.save(b); ttf[w] = b.getvalue()
out = ["// Generado por tools/fonts.py. No editar a mano.", "// Barlow Semi Condensed, Copyright The Barlow Project Authors, licencia SIL OFL 1.1.", "#pragma once", '#include "canvas.h"', ""]
total = 0
for name, w, size, chars in FONTS:
    font = ImageFont.truetype(io.BytesIO(ttf[w]), size)
    x0, top, _, bottom = font.getbbox("0", anchor="ls")
    data, glyphs = bytearray(), []
    for c in sorted(set(chars)):
        l, t, r, b = font.getbbox(c, anchor="ls")
        gw, gh = max(0, r - l), max(0, b - t)
        if c == " ": gw = gh = 0
        off = len(data)
        if gw and gh:
            im = Image.new("L", (gw, gh)); ImageDraw.Draw(im).text((-l, -t), c, 255, font=font, anchor="ls")
            px = [round(v / 17) for v in im.tobytes()]
            for y in range(gh):
                row = px[y * gw:(y + 1) * gw] + [0]
                data += bytes(row[i] << 4 | row[i + 1] for i in range(0, gw, 2))
        # y relativa al centro de las cifras
        glyphs.append(f"{{{ord(c)},{off},{gw},{gh},{l},{t - round((top + bottom) / 2)},{round(font.getlength(c))}}}")
    total += len(data) + 12 * len(glyphs)
    out.append(f"static const uint8_t {name}_d[]={{{','.join(map(str, data))}}};")
    out.append(f"static const Glyph {name}_g[]={{{','.join(glyphs)}}};")
    out.append(f"static const Font {name}={{{name}_d,{name}_g,{len(glyphs)},{size}}};")
pathlib.Path(__file__).resolve().parent.parent.joinpath("src/ui/font_data.h").write_text("\n".join(out) + "\n", encoding="utf-8")
print(total, "bytes")
