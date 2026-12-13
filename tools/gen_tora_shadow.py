#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================================
# gen_tora_shadow.py -- sombra de Tora y de las esferas de hielo en NEGRO con tramado completo
# =============================================================================
# Nivel de hielo (Central Park). Hay dos sombras:
#   * res/images/lvl_central_park/snow_tora.png      (celdas 104x104): la sombra de Tora va HORNEADA en la hoja, una
#     elipse fina gris (indice 2) bajo los pies (y bajo el cuerpo en los cuadros de muerte).
#   * res/images/lvl_central_park/snow_iceshadow.png (56x24): la sombra que avisa donde cae cada esfera (sprite aparte,
#     una elipse llena de un solo color, indice 7).
# Este script cambia las dos por un TABLERO de pixeles negros (el (0,0,0) de la paleta, indice 1), igual que las otras
# sombras negras tramadas del juego (jump_shadow_toys.png, Mousers, Slash):
#     (x + y) par -> negro, impar -> transparente.
#
# Como se halla la sombra de Tora: son los pixeles de indice 2 de las ultimas 8 filas del cuadro que NO tienen debajo (en
# su misma columna) ningun pixel opaco de otro color. Los pixeles de indice 2 de las botas / el cuerpo siempre tienen
# debajo el contorno negro (indice 1) de la suela, asi que no se tocan. El resto del sprite queda igual.
#
# Es idempotente (si ya esta aplicado no cambia nada) y gen_snow_boss.py lo llama al final, asi que regenerar las hojas no
# trae de vuelta la sombra gris.
#
# Uso: python3 tools/gen_tora_shadow.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')
CELL = 104
TORA_SHADOW_IDX = 2      # gris oscuro de la sombra horneada en snow_tora.png
ICE_SHADOW_IDX = 7       # azul oscuro de snow_iceshadow.png
BAND = 8                 # filas de abajo del cuadro donde puede haber sombra


def black_index(im):
    pal = im.getpalette()[:48]
    black = [i for i in range(1, 16) if pal[3 * i:3 * i + 3] == [0, 0, 0]]
    assert len(black) == 1, black
    return black[0]


def tora_mask(cell):
    m = np.zeros(cell.shape, bool)
    ys = np.nonzero(cell.any(axis=1))[0]
    if len(ys) == 0:
        return m
    yb = ys.max()
    for x in range(cell.shape[1]):
        col = cell[:, x]
        for y in range(max(0, yb - BAND + 1), yb + 1):
            if col[y] == TORA_SHADOW_IDX:
                below = col[y + 1:]
                if not ((below != 0) & (below != TORA_SHADOW_IDX)).any():
                    m[y, x] = True
    return m


def save(a, im, path):
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette())
    out.info['transparency'] = 0
    out.save(path, optimize=False)


def tora():
    path = os.path.join(D, 'snow_tora.png')
    im = Image.open(path)
    bk = black_index(im)
    a = np.array(im)
    n = px = 0
    for r in range(a.shape[0] // CELL):
        for c in range(a.shape[1] // CELL):
            cell = a[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL]
            m = tora_mask(cell)
            if not m.any():
                continue
            yy, xx = np.nonzero(m)
            for y, x in zip(yy, xx):
                cell[y, x] = bk if (x + y) % 2 == 0 else 0
            n += 1
            px += len(yy)
    save(a, im, path)
    return n, px, bk


def ice():
    path = os.path.join(D, 'snow_iceshadow.png')
    im = Image.open(path)
    bk = black_index(im)
    a = np.array(im)
    m = (a == ICE_SHADOW_IDX)
    yy, xx = np.nonzero(m)
    for y, x in zip(yy, xx):
        a[y, x] = bk if (x + y) % 2 == 0 else 0
    save(a, im, path)
    return len(yy), bk


def main():
    n, px, bk = tora()
    print('snow_tora.png: %d cuadros, %d px de sombra -> tablero negro (idx %d)' % (n, px, bk))
    px, bk = ice()
    print('snow_iceshadow.png: %d px -> tablero negro (idx %d)' % (px, bk))


if __name__ == '__main__':
    main()
