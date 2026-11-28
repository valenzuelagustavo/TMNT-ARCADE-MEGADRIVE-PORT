#!/usr/bin/env python3
"""dojo_scboom.png (27/11): la explosion grande de Granitor (8 cuadros x 4 cuartos de 64x64,
res/sprites/granitor_boom_gen.png) con la paleta del ESCORPION (la misma de dojo_scorpion.png, PAL3),
asi se ve sin tocar la paleta mientras el otro escorpion sigue en pantalla.
Indices de Granitor: 9 blanco, 4 amarillo, 2 naranja, 1 rojo  ->  escorpion: 4 crema (255,247,189),
7 ambar (247,156,0), 10 rojo vivo (199,0,0), 11 rojo oscuro (153,0,0). (Igual criterio que
gen_dojo_boom_big.py con el Shogun.)  Correr desde la raiz: python3 tools/gen_dojo_scboom.py"""
import os, numpy as np
from PIL import Image
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "res")
src = np.array(Image.open(os.path.join(R, "sprites", "granitor_boom_gen.png")))
pal = Image.open(os.path.join(R, "images", "lvl_dojo", "dojo_scorpion.png")).getpalette()
remap = np.zeros(256, np.uint8)
for s, d in ((9, 4), (4, 7), (2, 10), (1, 11)):
    remap[s] = d
out = Image.fromarray(remap[src], "P")
out.putpalette(pal)
out.save(os.path.join(R, "images", "lvl_dojo", "dojo_scboom.png"))
print("ok", out.size, "indices usados", sorted(set(np.unique(remap[src]).tolist())))
