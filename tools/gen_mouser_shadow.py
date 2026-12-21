#!/usr/bin/env python3
# =============================================================================
# gen_mouser_shadow.py -- sombra de los Mousers en NEGRO con tramado completo
# =============================================================================
# Los Mousers (los normales/cloaca/fabrica y los de Baxter) no dibujan un sprite
# de sombra aparte: la sombra va HORNEADA en las hojas
#     res/sprites/sewer_mouser.png   (Mouser azul)
#     res/sprites/baxter_rat.png     (Mouser rojo de Baxter)
# como una elipse gris (indice 14) al pie de los frames de las filas 0-4
# (caminar de frente / de costado / hacia arriba).
#
# Este script busca esa elipse en cada celda de 40x40 y la reemplaza por un
# TABLERO de pixeles negros (indice (0,0,0) de la paleta de cada hoja), igual
# que las demas sombras negras tramadas del juego (jump_shadow_toys.png):
#   (x+y) par -> negro, impar -> transparente.
# El resto del sprite no se toca. Es idempotente (si ya esta aplicado no cambia
# nada) y se llama al final de tools/gen_robot_enemies.py.
#
# Uso: python3 tools/gen_mouser_shadow.py
# =============================================================================
import os
import numpy as np
from PIL import Image
from scipy import ndimage

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
SHADOW_IDX = 14          # gris de la sombra en las dos hojas
SHADOW_ROWS = range(0, 5)
CELL = 40
S4 = ndimage.generate_binary_structure(2, 1)
S8 = np.ones((3, 3))


def shadow_mask(cell, si):
    ys = np.nonzero(cell.any(axis=1))[0]
    if len(ys) == 0:
        return None
    yb = ys.max()
    e = (cell == si)
    other = (cell != 0) & (cell != si)
    near = ndimage.binary_dilation(other, structure=S4)
    cand = e & ~near
    cand[:max(0, yb - 7)] = False
    lab, n = ndimage.label(cand, structure=S8)
    m = np.zeros_like(cand)
    for i in range(1, n + 1):
        yy, xx = np.nonzero(lab == i)
        if xx.max() - xx.min() >= 6 and yy.max() >= yb - 2:
            m |= (lab == i)
    if m.sum() >= 15:
        # el contorno de los pies que se mezcla con la sombra
        c3 = e.copy()
        c3[:max(0, yb - 5)] = False
        lab3, n3 = ndimage.label(c3, structure=S8)
        for i in range(1, n3 + 1):
            if (m & (lab3 == i)).any():
                m |= (lab3 == i)
    if m.sum() < 15:
        # sombra pegada a las patas: todos los grises de las ultimas filas
        c2 = e.copy()
        c2[:max(0, yb - 5)] = False
        lab, n = ndimage.label(c2, structure=S8)
        m = np.zeros_like(c2)
        for i in range(1, n + 1):
            yy, xx = np.nonzero(lab == i)
            if xx.max() - xx.min() >= 6 and yy.max() >= yb - 2:
                m |= (lab == i)
    return m if m.sum() >= 15 else None


def process(path):
    im = Image.open(path)
    pal = im.getpalette()[:48]
    black = [i for i in range(1, 16) if pal[3 * i:3 * i + 3] == [0, 0, 0]]
    assert len(black) == 1, (path, black)
    bk = black[0]
    a = np.array(im)
    n = 0
    for r in SHADOW_ROWS:
        for c in range(a.shape[1] // CELL):
            cell = a[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL]
            m = shadow_mask(cell, SHADOW_IDX)
            if m is None:
                continue
            yy, xx = np.nonzero(m)
            for y, x in zip(yy, xx):
                cell[y, x] = bk if (x + y) % 2 == 0 else 0
            n += 1
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette())
    out.info['transparency'] = 0
    out.save(path, optimize=False)
    return n, bk


def main():
    for f in ('sewer_mouser.png', 'baxter_rat.png'):
        n, bk = process(os.path.join(SPR, f))
        print('%s: %d sombras -> tablero negro (idx %d)' % (f, n, bk))


if __name__ == '__main__':
    main()
