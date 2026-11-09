# -*- coding: utf-8 -*-
"""
gen_dojo_door.py (08/11) -- la PUERTA del dojo que se abre (res/images/lvl_dojo/door_dojo.png)
================================================================================
door_dojo.png (168x80, del artista) trae 4 cuadros de 42x80 pegados: puerta cerrada, 2 abriendose
y el hueco negro. La hoja del juego (door_dojo_md.png) los pasa a la paleta del nivel (bg_dojo_md.png,
PAL0) y los pone en celdas de 48x80 (multiplo de 8; el arte arriba a la izquierda, el resto transparente).
El cuadro 0 calza EXACTO con la puerta pintada en el fondo (x 375, 457, 704, 786, 2100, 2182; y 31).
    python3 tools/gen_dojo_door.py
"""
import os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
FW, FH, CELL, N = 42, 80, 48, 4
pal = Image.open(os.path.join(D, 'bg_dojo_md.png')).getpalette()[:48]
pal = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
src = Image.open(os.path.join(D, 'door_dojo.png')).convert('RGB')
assert src.size == (FW * N, FH), src.size
def idx(c):
    if c == (0, 0, 0): return 15                  # negro opaco (el 0 es transparente)
    return min(range(1, 16), key=lambda j: sum((a - b) ** 2 for a, b in zip(pal[j], c)))
out = Image.new('P', (CELL * N, FH), 0)
out.putpalette(Image.open(os.path.join(D, 'bg_dojo_md.png')).getpalette())
px = out.load(); sp = src.load()
for f in range(N):
    for y in range(FH):
        for x in range(FW):
            px[f * CELL + x, y] = idx(sp[f * FW + x, y])
out.save(os.path.join(D, 'door_dojo_md.png'))
print('door_dojo_md.png', out.size)
