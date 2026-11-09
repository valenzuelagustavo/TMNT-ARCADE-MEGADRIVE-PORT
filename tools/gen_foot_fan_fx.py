# -*- coding: utf-8 -*-
"""
gen_foot_fan_fx.py (09/11) -- la ONDA que tira el foot soldier del abanico (kind 08 del arcade, axe_start:
4 cuadros x 4 ticks, gira; no se la puede romper y atraviesa lo que toca).
Toma foot_axe_axe_start.png (rip_arcade/foot_axe, celda 16x32, origen (8,24)), lo espeja (el arcade
mira a la izquierda) y pasa los colores a la paleta de los enemigos (la de foot_fan_gen.png, PAL2).
Salida: res/sprites/foot_fan_fx.png, 4 cuadros de 16x32 en una fila; el origen queda en (8,24).
    python3 tools/gen_foot_fan_fx.py
"""
import os
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res/images/rip_arcade/foot_axe/foot_axe_axe_start.png')
PALF = os.path.join(ROOT, 'res/sprites/foot_fan_gen.png')
OUT = os.path.join(ROOT, 'res/sprites/foot_fan_fx.png')
pim = Image.open(PALF)
pal = np.array(pim.getpalette()[:48], np.int32).reshape(-1, 3)
src = np.array(Image.open(SRC).convert('RGBA'))
H, W = src.shape[:2]
out = np.zeros((H, W), np.uint8)
for k in range(W // 16):
    cell = src[:, k * 16:(k + 1) * 16][:, ::-1]
    for y in range(H):
        for x in range(16):
            r, g, b, a = (int(v) for v in cell[y, x])
            if a < 128: continue
            d = ((pal[1:] - (r, g, b)) ** 2).sum(1)
            out[y, k * 16 + x] = 1 + int(d.argmin())
im = Image.fromarray(out, 'P')
im.putpalette(pim.getpalette()[:48] + [0] * 720)
im.save(OUT, transparency=0, bits=4)
print(OUT, im.size)
