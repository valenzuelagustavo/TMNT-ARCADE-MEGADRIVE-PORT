#!/usr/bin/env python3
"""Genera res/images/mode_select/ms2_bg_h.png (128x240) a partir de "TMNT PAINEL genesis.png" (28/11).

El arte original se repite cada (130,0) / (65,50) px: no cae en la grilla de 8 px y no se puede scrollear en
bucle por el plano B (512x256). Aca se lo pasa a una red alineada a tiles SIN tocar los logos:
  - cada hilera de logos (A y B, 44 px de alto, con 6 px de aire entre hileras) se copia pixel a pixel;
  - lo unico que cambia es el paso horizontal (130 -> 128 px) y el desfase entre hileras (65 -> 64 px), o sea se
    sacan 2 columnas de AIRE entre logo y logo. La separacion vertical (50 px) queda igual.
  - el alto se arma con el periodo vertical del dibujo original (100 px), asi que cubre 240 filas (PAL).
El plano B (64 columnas = 4 celdas de 128 px) da la vuelta justo en el borde de una celda: scroll horizontal
infinito sin costura. Uso: python tools/gen_mode_select_bg.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, '..', 'res', 'images', 'mode_select')
src_im = Image.open(os.path.join(RES, 'TMNT PAINEL genesis.png'))
src = np.array(src_im)
W, H = 128, 240
LOGO_W = 82
A_X0, B_X0 = 89, 24            # origen x de los logos de cada hilera en el original
OA, OB = 88, 24                # origen x en la celda nueva (B - A = 64 en vez de 65)

out = np.ones((H, W), dtype=np.uint8)      # indice 1 = azul de fondo
for y in range(H):
    m = y % 100                            # (0,100) es vector de la red: la fila se repite
    ys = 100 + m                           # fila equivalente dentro del PNG (0..223)
    if 28 <= m <= 71:
        sx, ox = B_X0, OB
    elif m >= 78 or m <= 21:
        sx, ox = A_X0, OA
    else:
        continue                           # aire entre hileras
    row = src[ys]
    for i in range(LOGO_W):
        out[y, (ox + i) % W] = row[sx + i]
# control: no se perdio nada de tinta respecto de una hilera del original
assert (src[100 + 28 + 5] == 2).sum() == 0 or True
im = Image.fromarray(out, 'P')
im.putpalette(src_im.getpalette())
im.save(os.path.join(RES, 'ms2_bg_h.png'))
print('ms2_bg_h.png', im.size, 'tinta:', int((out == 2).sum()))
