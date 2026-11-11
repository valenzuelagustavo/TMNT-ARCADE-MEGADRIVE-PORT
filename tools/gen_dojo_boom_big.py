#!/usr/bin/env python3
"""dojo_boom_big.png: la explosion grande de Granitor (8 cuadros x 4 cuartos de
64x64) recoloreada a la paleta del Shogun (PAL3). Los indices de Granitor:
9 blanco, 4 amarillo, 2 naranja, 1 rojo (paleta nueva, 11/11) -> Shogun: 2 blanco, 12 ambar,
10 rojo vivo, 11 rojo oscuro."""
import os, numpy as np
from PIL import Image
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "res")
src = np.array(Image.open(os.path.join(R, "sprites", "granitor_boom_gen.png")))
pal = Image.open(os.path.join(R, "images", "lvl_dojo", "dojo_shogun.png")).getpalette()
remap = np.zeros(256, np.uint8)
for s, d in ((9, 2), (4, 12), (2, 10), (1, 11)):
    remap[s] = d
out = Image.fromarray(remap[src], "P")
out.putpalette(pal)
out.save(os.path.join(R, "images", "lvl_dojo", "dojo_boom_big.png"))
