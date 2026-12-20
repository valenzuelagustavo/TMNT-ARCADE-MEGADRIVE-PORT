# -*- coding: utf-8 -*-
"""
gen_foot_ice.py (20/12) -- res/sprites/soldiers/foot_soldier_ice.png: la hoja del foot soldier de HIELO (nivel de nieve).
Es la hoja del naranja (Foot_Soldier_Orange_new_sombra.png, misma grilla de 104x104 y mismos indices: el celeste lo pone la
paleta, ver enemy.c / footIce) con UN cambio: en la fila 3 (ORANGE_ANIM_SHURIKEN, el tiro) los dos primeros cuadros traen
el SHURIKEN dibujado en la mano (puntos amarillos, indice 6); aca se lo borra y en su lugar va una BOLA DE NIEVE (la misma de
snowball_anim.png: contorno azul hielo 10, blanco 11, celeste palido 7, celeste 9). La bola se pinta detras del punio: solo
sobre pixeles transparentes o del shuriken.
Uso: python3 tools/gen_foot_ice.py
"""
import math
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SOLD = os.path.join(ROOT, 'res', 'sprites', 'soldiers')
SRC = os.path.join(SOLD, 'Foot_Soldier_Orange_new_sombra.png')
DST = os.path.join(SOLD, 'foot_soldier_ice.png')
CELL = 104
ROW = 3                                        # ORANGE_ANIM_SHURIKEN
STAR = {0: (48, 39), 1: (29, 46)}              # centro del shuriken en cada cuadro (x, y dentro de la celda)
STAR_IDX, CORE_IDX = 6, 15
WHITE, PALE, SKY, DEEP = 11, 7, 9, 10
R = 5.3


def draw_ball(c, cx, cy):
    for y in range(CELL):
        for x in range(CELL):
            dx, dy = x - cx, y - cy
            d = math.hypot(dx, dy)
            if d > R:
                continue
            if c[y, x] not in (0, STAR_IDX, CORE_IDX):
                continue                       # el punio y el cuerpo quedan por delante
            if d > R - 1.1:
                v = DEEP
            else:
                l = (-dx - dy) / (R * 1.4142)
                v = WHITE if l > -0.12 else (PALE if l > -0.55 else SKY)
            c[y, x] = v


def main():
    im = Image.open(SRC)
    a = np.array(im)
    for f, (cx, cy) in STAR.items():
        c = a[ROW * CELL:(ROW + 1) * CELL, f * CELL:(f + 1) * CELL]
        yy, xx = np.mgrid[0:CELL, 0:CELL]
        star = (c == STAR_IDX) | ((c == CORE_IDX) & (np.hypot(xx - cx, yy - cy) <= 1.6))
        n = int(star.sum())
        c[star] = 0
        draw_ball(c, cx, cy)
        print('cuadro %d: %d pixeles del shuriken -> bola de nieve en (%d,%d)' % (f, n, cx, cy))
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette())
    out.save(DST, transparency=0)
    print('->', os.path.relpath(DST, ROOT))


if __name__ == '__main__':
    main()
