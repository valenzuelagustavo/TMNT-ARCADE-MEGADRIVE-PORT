#!/usr/bin/env python3
# =============================================================================
# gen_cowabunga_baloon.py (17/11) -- globo "COWABUNGA!" para el salto de alegria
# =============================================================================
# Entrada:  res/sprites/cowabunga_baloon.png (de Gustavo: 104x42, paleta de 6 entradas)
# Salida:   res/sprites/cowabunga_baloon_pal1.png (104x48 = 13x6 tiles), indexado con la
#           paleta de las TORTUGAS (PAL1, la de res/sprites/players/leo_new_13x13.png).
#
# Los globos se dibujan con PAL1 (TILE_ATTR(PAL1...)), asi que el INDICE de cada pixel tiene que ser el
# de ese color en PAL1. Los colores del PNG de Gustavo estan en la paleta de las tortugas pero con otros
# indices; aca se pasa cada color al indice de PAL1 que tiene EXACTAMENTE ese RGB:
#     negro (0,0,0)->1   gris oscuro (87,87,87)->4   amarillo (255,206,0)->7
#     gris (146,146,146)->10   blanco (255,255,255)->13        (0 = transparente)
# y se agregan 6 filas transparentes abajo (el alto pasa de 42 a 48, multiplo de 8).
# Uso:  python tools/gen_cowabunga_baloon.py
# =============================================================================
import os
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "res", "sprites", "cowabunga_baloon.png")
DST = os.path.join(ROOT, "res", "sprites", "cowabunga_baloon_pal1.png")
REF = os.path.join(ROOT, "res", "sprites", "players", "leo_new_13x13.png")

src = Image.open(SRC)
sp = src.getpalette()
srgb = [tuple(sp[i * 3:i * 3 + 3]) for i in range(len(sp) // 3)]
ref = Image.open(REF)
rp = ref.getpalette()
rrgb = [tuple(rp[i * 3:i * 3 + 3]) for i in range(16)]

remap = {0: 0}
for i, c in enumerate(srgb):
    if i == 0:
        continue
    cand = [j for j in range(1, 16) if rrgb[j] == c]
    if not cand:
        raise SystemExit("el color %s (indice %d) no esta en la paleta de las tortugas" % (c, i))
    remap[i] = cand[0]
print("remapeo indice del PNG -> indice PAL1:", remap)

W, H = src.size
out = Image.new("P", (W, 48), 0)
out.putpalette(rp[:48] + [0] * (768 - 48))
px = src.load()
op = out.load()
for y in range(H):
    for x in range(W):
        op[x, y] = remap[px[x, y]]
out.info["transparency"] = 0
out.save(DST, transparency=0)
print("listo:", DST, out.size)
