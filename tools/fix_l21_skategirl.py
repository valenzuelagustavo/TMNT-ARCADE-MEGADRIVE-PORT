#!/usr/bin/env python3
"""Limpia res/sprites/l21_skategirl.png (reporte de tester, 28/11): chica en skate de la calle (nivel 2-1).
  1. Frame 0 (parada): fragmento suelto de la rueda trasera (pixeles rosa/gris) fuera de la tabla, x 53..55, y 56..61.
  2. Sombra: se sacan las 2 filas negras (idx 1) bajo la tabla y los pixeles negros sueltos sobre ella.
  3. La parte de la tabla en gris 140 (idx 10, el mismo gris que la vereda: desaparecia) pasa al gris claro de la tabla
     (idx 13), asi se ve toda la tabla clara.
Hace una copia res/sprites/l21_skategirl_orig.png la primera vez. Uso: python tools/fix_l21_skategirl.py
"""
import os, shutil
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.join(HERE, '..', 'res', 'sprites', 'l21_skategirl.png')
O = os.path.join(HERE, '..', 'res', 'sprites', 'l21_skategirl_orig.png')
if not os.path.exists(O): shutil.copyfile(P, O)
im = Image.open(O); A = np.array(im)
W = 56
f0 = A[:, 0:W]; f1 = A[:, W:2 * W]
# 1. fragmento suelto (frame 0)
f0[56:62, 50:56] = 0
BODY = {2, 3, 6, 7, 9, 11, 12}          # colores de la ropa / piel / calzado (no de la tabla)
for fi, f in enumerate((f0, f1)):
    # 2. sombra bajo la tabla
    f[61:64][f[61:64] == 1] = 0
    # 3. tabla: gris 140 -> gris claro, y negros sueltos sobre la tabla -> gris claro.
    # Frame 0: toda la franja de la tabla (filas 56..61). Frame 1 (agachada): las piernas tapan parte de la
    # tabla, ahi solo se tocan los pixeles que estan FUERA del tramo ocupado por el cuerpo en esa fila.
    for y in range(56, 62):
        row = f[y]
        xs = [x for x in range(2, 50) if row[x] in BODY]
        lo, hi = (min(xs), max(xs)) if (fi == 1 and xs and y <= 60) else (99, -99)
        for x in range(2, 50):
            if lo <= x <= hi: continue
            if row[x] in (10, 1): row[x] = 13
out = Image.fromarray(A, 'P'); out.putpalette(im.getpalette())
out.save(P)
print('ok', P)
