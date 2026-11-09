# -*- coding: utf-8 -*-
"""
gen_factory_laser.py (09/11) -- el rayo de los emisores de la fabrica (factory_laser) con los colores del arcade.
En la ROM es la "electric column" (kind 3A, area 7): tramos de 16 px de una linea de 6 px
rosa / rosa claro / blanco / blanco / rosa claro / rosa (RGB 255,115,172 y 255,197,255).
El port la tenia blanca provisoria (en PAL1). Ahora va en PAL3 (la paleta del foot blanco, que en la
zona de los emisores es la que esta cargada: tiene los rosas de los tiros de las abejas):
    borde (230,129,205)  centro blanco.
Un cuadro de 8x32 (un tramo); el titileo del arcade (se dibuja un frame si y otro no) va por codigo.
    python3 tools/gen_factory_laser.py
"""
import os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PAL_SRC = os.path.join(ROOT, 'res', 'sprites', 'foot_soldier_white_gen.png')
OUT = os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'factory_laser_gen.png')
src = Image.open(PAL_SRC)
pal = src.getpalette()[:48]
cols = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
PINK = cols.index((230, 129, 205))
WHITE = cols.index((255, 255, 255))
BEAM = [PINK, PINK, WHITE, WHITE, PINK, PINK]      # x 1..6 de la celda (centro en x 3,5)
im = Image.new('P', (8, 32), 0)
im.putpalette(pal)
px = im.load()
for y in range(32):
    for i, c in enumerate(BEAM):
        px[1 + i, y] = c
im.save(OUT, transparency=0)
print(OUT, im.size, 'rosa', PINK, 'blanco', WHITE)
