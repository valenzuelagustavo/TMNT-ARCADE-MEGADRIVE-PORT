#!/usr/bin/env python3
"""Genera res/images/lang/md/ms2_bg_h.png (128x240) a partir de "TMNT PAINEL MD.png" (29/11).

Es lo mismo que tools/gen_mode_select_bg.py (fondo azul animado de la seleccion de jugadores y de modo) pero con
el panel "TURTLES MD" que usan las ROM en espanol y portugues (Mega Drive) en vez del "TURTLES GENESIS".

El arte "MD" se repite cada (120,0) y cada (+-60,45) px; los logos miden 82x40 y van en dos hileras que se
alternan cada 45 px (hilera A con el logo en x = 19, hilera B en x = 79; filas 115..154 y 160..199 del PNG).
Para poder scrollear en bucle por el plano B (64 columnas = 4 celdas de 128 px) hace falta una celda alineada a
tiles: se copia cada logo pixel a pixel y lo unico que cambia es el paso horizontal (120 -> 128, se suman 8
columnas de AIRE entre logo y logo) y el desfase entre hileras (60 -> 64). La separacion vertical (45 / 90 px)
queda igual; el alto (240 filas, PAL) sale de repetir el periodo de 90.
Uso: python tools/gen_mode_select_bg_md.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'res', 'images', 'mode_select', 'TMNT PAINEL MD.png')
OUT_DIR = os.path.join(HERE, '..', 'res', 'images', 'lang', 'md')
W, H = 128, 240
LOGO_W, LOGO_H = 82, 40
A_X0, B_X0 = 19, 79            # origen x de los logos de cada hilera en el original
A_SRC_Y, B_SRC_Y = 115, 160    # primera fila de cada hilera (completa) en el original
A_TOP, B_TOP = 25, 70          # donde empieza cada hilera en el periodo de 90 px
PERIOD = 90
OA, OB = 88, 24                # origen x en la celda nueva (B - A = 64 en vez de 60)

src_im = Image.open(SRC)
src = np.array(src_im)
assert src.shape == (224, 320), src.shape

out = np.ones((H, W), dtype=np.uint8)      # indice 1 = azul de fondo
for y in range(H):
    ra = (y - A_TOP) % PERIOD              # fila dentro de la hilera A (0..39 = hay logo)
    rb = (y - B_TOP) % PERIOD
    if ra < LOGO_H:
        sx, ox, sy = A_X0, OA, A_SRC_Y + ra
    elif rb < LOGO_H:
        sx, ox, sy = B_X0, OB, B_SRC_Y + rb
    else:
        continue                           # aire entre hileras
    row = src[sy]
    for i in range(LOGO_W):
        out[y, (ox + i) % W] = row[sx + i]

ink_src = int((src[A_SRC_Y:A_SRC_Y + LOGO_H, A_X0:A_X0 + LOGO_W] == 2).sum())
ink_cell = int((out == 2).sum())
im = Image.fromarray(out, 'P')
im.putpalette(src_im.getpalette())
os.makedirs(OUT_DIR, exist_ok=True)
im.save(os.path.join(OUT_DIR, 'ms2_bg_h.png'))
print('lang/md/ms2_bg_h.png', im.size, 'tinta en la celda:', ink_cell, '(un logo del original: %d)' % ink_src)
