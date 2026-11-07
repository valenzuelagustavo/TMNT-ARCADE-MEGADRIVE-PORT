# -*- coding: utf-8 -*-
"""
gen_dojo_boss.py (07/11) -- el SHOGUN, jefe del Dojo (5-2)
===========================================================
Arte del artista: res/images/lvl_dojo/SHOGUN.png (704x345, paleta de 16 con el
magenta en el indice 0 = transparente). La hoja trae, por fila:

  fila 1 (y 39-141)   el Shogun CON cabeza: 3 cuadros de caminata, el golpe de
                      lanza (alzada / bajada) y el golpe recibido
  fila 2 (y 167-268)  lo mismo SIN cabeza, y 3 explosiones (17, 27 y 51 px)
  fila 3 (y 287-345)  la cabeza: rodando (2), calavera de frente (blanca y
                      oscura, el titileo al levitar), con el pelo (2), tirada, la
                      SOMBRA del piso; a la derecha la muerte del cuerpo (3
                      cuadros) y dos pedacitos.

Todo comparte la paleta de la hoja (va en PAL3, la carga shogun.c). Salidas
(res/images/lvl_dojo/, mismo formato indexado, indice 0 transparente):

    dojo_shogun.png   celdas 128x128, pies en el borde de abajo, el centro de las
                      piernas en x 30 de la celda, MIRA A LA DERECHA. 4 columnas:
                        fila 0 camina (4)        fila 4 camina sin cabeza (4)
                        fila 1 lanza (2)         fila 5 lanza sin cabeza (2)
                        fila 2 golpeado (1)      fila 6 golpeado sin cabeza (1)
                        fila 3 muere (3)
    dojo_head.png     celdas 56x48, centradas: fila 0 levita (2: blanca/oscura),
                      fila 1 rueda (2), fila 2 sube con el pelo (2), fila 3 tirada (1)
    dojo_head_sh.png  32x16: la sombra de la cabeza
    dojo_boom.png     celdas 56x56, centradas: 3 explosiones (chica, media, grande)

Uso:  python3 tools/gen_dojo_boss.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
SRC = 'SHOGUN.png'

CELL_W, CELL_H, CELL_CX = 128, 128, 30
HEAD_W, HEAD_H = 56, 48

# (x0, y0, x1, y1) en la hoja, x1/y1 exclusivos (medidos por componentes conexas).
A = [(9, 39, 81, 141), (100, 39, 172, 141), (188, 39, 260, 141),     # camina
     (280, 20, 353, 141), (363, 49, 477, 141), (487, 56, 544, 141)]  # alza, baja, golpeado
B = [(17, 167, 89, 268), (104, 167, 176, 268), (194, 166, 266, 268),
     (285, 148, 357, 268), (371, 196, 485, 268), (502, 196, 560, 268)]
DEATH = [(466, 287, 505, 345), (516, 297, 562, 345), (571, 313, 637, 345)]
BOOM = [(571, 230, 588, 248), (598, 226, 625, 253), (632, 215, 683, 263)]
HEADS = {'front': (68, 304, 98, 337), 'dark': (158, 306, 187, 337),
         'rollL': (19, 306, 57, 336), 'rollR': (108, 306, 146, 336),
         'hair1': (228, 292, 258, 336), 'hair2': (263, 293, 290, 336),
         'lying': (293, 312, 342, 336)}
SHADOW = (196, 321, 224, 336)


def tight(idx, r):
    """Recorta r y lo ajusta a los pixeles no transparentes."""
    x0, y0, x1, y1 = r
    c = idx[y0:y1, x0:x1]
    ys, xs = np.where(c != 0)
    return c[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def legs_cx(c):
    """Centro en X de las piernas: mediana de los pixeles de las ultimas filas."""
    h = c.shape[0]
    band = c[h - 12:h]
    ys, xs = np.where(band != 0)
    return int(np.median(xs))


def put(dst, src, x, y):
    h, w = src.shape
    sub = dst[y:y + h, x:x + w]
    sub[src != 0] = src[src != 0]


def save(arr, name, pal):
    im = Image.fromarray(arr, 'P')
    im.putpalette(pal)
    im.save(os.path.join(D, name), transparency=0)
    print('%-16s %dx%d' % (name, arr.shape[1], arr.shape[0]))


def main():
    src = Image.open(os.path.join(D, SRC))
    pal = src.getpalette()[:48]
    pal = pal + [0] * (768 - len(pal))
    idx = np.array(src, np.uint8)
    idx[:9] = 0                                   # la tira de colores de arriba

    # ---- el cuerpo -----------------------------------------------------------
    rows = [
        ('walk',   [A[0], A[1], A[2], A[1]]),
        ('attack', [A[3], A[4]]),
        ('hurt',   [A[5]]),
        ('death',  DEATH),
        ('hwalk',  [B[0], B[1], B[2], B[1]]),
        ('hattack', [B[3], B[4]]),
        ('hhurt',  [B[5]]),
    ]
    sheet = np.zeros((CELL_H * len(rows), CELL_W * 4), np.uint8)
    for ri, (name, frames) in enumerate(rows):
        for fi, r in enumerate(frames):
            c = tight(idx, r)
            h, w = c.shape
            if name == 'death':
                cx = w // 2
            else:
                cx = legs_cx(c)
            x = CELL_CX - cx
            y = CELL_H - h
            assert 0 <= x and x + w <= CELL_W, (name, fi, x, w)
            assert y >= 0, (name, fi, h)
            put(sheet, c, fi * CELL_W + x, ri * CELL_H + y)
            print('  %-8s %d  %3dx%3d  centro piernas %2d  x0 %2d' % (name, fi, w, h, cx, x))
    save(sheet, 'dojo_shogun.png', pal)

    # ---- la cabeza -----------------------------------------------------------
    hrows = [['front', 'dark'], ['rollL', 'rollR'], ['hair1', 'hair2'], ['lying']]
    hs = np.zeros((HEAD_H * len(hrows), HEAD_W * 2), np.uint8)
    for ri, names in enumerate(hrows):
        for fi, n in enumerate(names):
            c = tight(idx, HEADS[n])
            h, w = c.shape
            assert w <= HEAD_W and h <= HEAD_H, (n, w, h)
            put(hs, c, fi * HEAD_W + (HEAD_W - w) // 2, ri * HEAD_H + (HEAD_H - h) // 2)
    save(hs, 'dojo_head.png', pal)

    sh = np.zeros((16, 32), np.uint8)
    c = tight(idx, SHADOW)
    put(sh, c, (32 - c.shape[1]) // 2, (16 - c.shape[0]) // 2)
    save(sh, 'dojo_head_sh.png', pal)

    # ---- explosiones ---------------------------------------------------------
    bm = np.zeros((56, 56 * 3), np.uint8)
    for fi, r in enumerate(BOOM):
        c = tight(idx, r)
        h, w = c.shape
        put(bm, c, fi * 56 + (56 - w) // 2, (56 - h) // 2)
    save(bm, 'dojo_boom.png', pal)


if __name__ == '__main__':
    main()
