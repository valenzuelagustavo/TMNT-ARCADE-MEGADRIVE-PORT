#!/usr/bin/env python3
"""garage_boom_big.png (18/11): la explosion GRANDE de Baxter (baxter_boom_gen.png: 8 cuadros x 4 cuartos de
64x64, filas = cuarto arriba-izq / arriba-der / abajo-izq / abajo-der) recoloreada a la paleta del fondo del
garage (PAL0), que es la que usan los barriles. Indices de Baxter -> PAL0 del garage:
  15 blanco (247)      -> 11 (255, 246, 107)  (el destello: con el gris 5 queda un disco gris apagado)
   6 amarillo claro    -> 14 (255, 115, 0)
  10 naranja claro     -> 13 (210, 77, 48)
  13 rojo apagado      -> 12 (166, 54, 30)
La paleta del PNG es la de garage_boom.png (la del TNT, ya en PAL0).
Uso: python3 tools/gen_garage_boom_big.py"""
import os, numpy as np
from PIL import Image
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "res")
src = np.array(Image.open(os.path.join(R, "sprites", "baxter_boom_gen.png")))
pal = Image.open(os.path.join(R, "images", "lvl_4_garage", "garage_boom.png")).getpalette()
remap = np.zeros(256, np.uint8)
for s, d in ((15, 11), (6, 14), (10, 13), (13, 12)):
    remap[s] = d
out = Image.fromarray(remap[src], "P")
out.putpalette(pal)
out.save(os.path.join(R, "images", "lvl_4_garage", "garage_boom_big.png"))
print("ok", out.size)
