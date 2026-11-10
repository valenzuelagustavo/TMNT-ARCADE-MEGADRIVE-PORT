# -*- coding: utf-8 -*-
# apply_techno_bg_edit.py (10/11) -- vuelve a meter en el mapa del Technodrome un PNG retocado
#
# Entrada: "Claude outputs/techno_bg_completo.png" (4672x2816, el fondo entero, retocado a mano;
#          sale de renderizar techno_map.bin + techno_tiles.bin con techno_pal.png).
# Compara celda por celda (8x8) con lo que hay hoy en techno_tiles.bin/techno_map.bin; las celdas
# que cambiaron se cuantizan a la paleta (el magenta = indice 0, transparente) y se agregan como
# tiles nuevos (o se reusan si ya existian). Despues corre pack_techno_map.py (bloques de la ROM).
# Ojo: gen_level8_1.py regenera techno_map/tiles desde las capturas del arcade y PISA esto.
# Uso: python3 tools/apply_techno_bg_edit.py [--dry]
import os, struct, subprocess, sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
D = os.path.join(ROOT, "res", "images", "lvl_8_techno")
SRC = os.path.join(ROOT, "Claude outputs", "techno_bg_completo.png")
W, H = 584, 352

pp = Image.open(os.path.join(D, "techno_pal.png")).getpalette()[:48]
cols = [tuple(pp[i * 3:i * 3 + 3]) for i in range(16)]
raw = open(os.path.join(D, "techno_tiles.bin"), "rb").read()
tiles = []
for i in range(len(raw) // 32):
    px = []
    for b in raw[i * 32:(i + 1) * 32]:
        px += [b >> 4, b & 15]
    tiles.append(tuple(px))
mp = list(struct.unpack(">%dH" % (W * H), open(os.path.join(D, "techno_map.bin"), "rb").read()))
index = {t: i for i, t in enumerate(tiles)}

im = Image.open(SRC).convert("RGB")
assert im.size == (W * 8, H * 8), im.size
pix = im.load()
col2idx = {}
for i, c in enumerate(cols):
    col2idx.setdefault(c, []).append(i)
nearest_cache = {}

def quant(c, prefer):
    if c in col2idx:
        l = col2idx[c]
        return prefer if prefer in l else l[0]
    if c not in nearest_cache:
        nearest_cache[c] = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(c, cols[i])))
    return nearest_cache[c]

changed = new = off = 0
for r in range(H):
    for c in range(W):
        t = mp[r * W + c]
        old = tiles[t] if t < len(tiles) else (0,) * 64
        if t == 0:
            old = (0,) * 64
        px = []
        diff = False
        for y in range(8):
            for x in range(8):
                v = pix[c * 8 + x, r * 8 + y]
                o = old[y * 8 + x]
                if v == cols[o]:
                    px.append(o)
                else:
                    diff = True
                    q = quant(v, o)
                    if v not in col2idx: off += 1
                    px.append(q)
        if not diff:
            continue
        nt = tuple(px)
        if nt not in index:
            index[nt] = len(tiles)
            tiles.append(nt)
            new += 1
        mp[r * W + c] = index[nt] if any(nt) else 0
        changed += 1

print("celdas cambiadas: %d, tiles nuevos: %d, pixeles fuera de paleta: %d, tiles totales: %d" % (changed, new, off, len(tiles)))
assert len(tiles) < 4096
if "--dry" in sys.argv:
    sys.exit(0)
with open(os.path.join(D, "techno_tiles.bin"), "wb") as f:
    for t in tiles:
        for k in range(0, 64, 2):
            f.write(bytes([(t[k] << 4) | t[k + 1]]))
with open(os.path.join(D, "techno_map.bin"), "wb") as f:
    f.write(struct.pack(">%dH" % (W * H), *mp))
subprocess.check_call([sys.executable, os.path.join(ROOT, "tools", "pack_techno_map.py")])
