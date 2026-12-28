# Genera audio SSTV con PySSTV (independiente de este proyecto) para probar el decodificador.  uso: sstv_make.py carpeta parte partes
import sys, inspect
import numpy as np
from PIL import Image, ImageDraw
import pysstv.color as c
out, part, parts = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
def card(w, h):
    y, x = np.mgrid[0:h, 0:w]
    a = np.stack([x * 255 // w, y * 255 // h, 255 - x * 255 // w], -1).astype('uint8')
    im = Image.fromarray(a); d = ImageDraw.Draw(im)
    for i, k in enumerate(['white', 'yellow', 'cyan', 'lime', 'magenta', 'red', 'blue', 'black']): d.rectangle([i * w // 8, h // 3, (i + 1) * w // 8 - 1, h * 2 // 3], fill=k)
    d.ellipse([w * 3 // 8, h // 12, w * 5 // 8, h // 3 - 4], outline='white', width=w // 60)
    return im
class PD50(c.PD90): VIS_CODE = 93; PIXEL = 0.286
modes = [k for n, k in inspect.getmembers(c, inspect.isclass) if hasattr(k, 'VIS_CODE') and k.__module__ == c.__name__ and k is not c.ColorSSTV] + [PD50]
for k in modes[part::parts]:
    im = card(k.WIDTH, k.HEIGHT); im.save(f'{out}/{k.__name__}.png')
    k.VIS_CODE &= 127
    s = k(im, 8000, 16); s.vox_enabled = True
    # más rápido que gen_samples(): frecuencia instantánea y suma de fase
    f, t, edges = [], 0.0, []
    for hz, ms in s.gen_freq_bits(): t += ms; f.append(hz); edges.append(t)
    n = int(t * 8); at = np.searchsorted(np.array(edges), (np.arange(n) + .5) / 8); hz = np.array(f, 'float32')[np.minimum(at, len(f) - 1)]
    hz.astype('<f4').tofile(f'{out}/{k.__name__}.hz')
    print(k.__name__, round(t / 1000, 1), 's', flush=True)
