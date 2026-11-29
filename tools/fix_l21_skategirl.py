#!/usr/bin/env python3
"""Limpia res/sprites/l21_skategirl.png (reporte de tester, 28/11): chica en skate de la calle (nivel 2-1).
  1. Frame 0 (parada): fragmento suelto de la rueda trasera (pixeles rosa/gris) fuera de la tabla, x 53..55, y 56..61.
  2. Sombra: se sacan las 2 filas negras (idx 1) bajo la tabla (los pixeles negros que hay sobre la tabla no se tocan).
  (Se probo pasar el gris 140 de la tabla al gris claro y se descarto: los colores de la tabla quedan como en el original.)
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
for fi, f in enumerate((f0, f1)):
    # 2. sombra bajo la tabla
    f[61:64][f[61:64] == 1] = 0
    # (el paso 3, gris 140 de la tabla -> gris claro, se probo el 28/11 y se descarto: no gusto)
out = Image.fromarray(A, 'P'); out.putpalette(im.getpalette())
out.save(P)
print('ok', P)
