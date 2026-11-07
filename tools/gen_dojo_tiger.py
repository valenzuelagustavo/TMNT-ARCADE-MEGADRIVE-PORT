# -*- coding: utf-8 -*-
"""
gen_dojo_tiger.py (07/11) -- el PORTA TIGRE del Dojo (5-2)
===========================================================
"PORTA TIGRE.png" (del artista, 457x200) trae: 2 cuadros de la PUERTA con el tigre
pintado (78x80, es la puerta del fondo redibujada: calza EXACTA con las puertas
del arte en x 1319 y 1561, y 31), el tigre agazapado, sus 2 siluetas (blanca y
gris: el parpadeo antes de saltar), 3 llamas, y el tigre saltando / corriendo
(3 cuadros, con la sombra pintada) + la sombra del salto.

Se recortan, se pasan a la paleta del nivel (bg_dojo_md.png, PAL0; el indice 0
es transparente: es la MISMA paleta que ya usa la puerta del fondo) y se arman:

    dojo_tdoor.png    160x80  2 cuadros de 80x80: la puerta con el tigre pintado,
                              arriba a la izquierda de la celda (se dibuja en x = 1319 - cam)
    dojo_tsil.png     128x64  2 cuadros de 64x64: silueta blanca / gris. El tigre
                              (62x58) queda en (1,3) de la celda; en la puerta va en (8,21)
    dojo_tiger.png    312x216 celdas 104x72 (centradas en X, pies = borde de abajo):
                              fila 0 agazapado, fila 1 salto, fila 2 corre (3 cuadros)
    dojo_tshadow.png  80x8    la sombra del salto
    dojo_tflame.png   48x24   3 llamas de 16x24 (apoyadas abajo, centradas)

Uso:  python3 tools/gen_dojo_tiger.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
SRC = 'PORTA TIGRE.png'

# (x0, y0, x1, y1) en la hoja, x1/y1 exclusivos (medidos por columnas / componentes).
DOOR = [(5, 6, 83, 86), (87, 6, 165, 86)]
CROUCH = (168, 17, 230, 75)
SIL = [(233, 17, 295, 75), (295, 16, 357, 74)]
FLAME = [(367, 54, 379, 75), (389, 53, 403, 75), (413, 52, 426, 75)]
LEAP = (5, 107, 107, 152)
RUN = [(114, 111, 213, 163), (235, 97, 324, 165), (330, 114, 432, 165)]
SHADOW = (25, 179, 105, 185)

TIGER_W, TIGER_H = 104, 72


def to_index(rgba, pal):
    """RGBA -> indices de la paleta del nivel (0 = transparente)."""
    p = np.array(pal, np.int32).reshape(16, 3)
    h, w = rgba.shape[:2]
    out = np.zeros((h, w), np.uint8)
    for y in range(h):
        for x in range(w):
            r, g, b, a = (int(v) for v in rgba[y, x])
            if a < 128:
                continue
            d = ((p[1:] - (r, g, b)) ** 2).sum(axis=1)
            out[y, x] = 1 + int(d.argmin())
    return out


def tight(idx, r):
    x0, y0, x1, y1 = r
    c = idx[y0:y1, x0:x1]
    ys, xs = np.where(c != 0)
    return c[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def put(dst, src, x, y):
    h, w = src.shape
    sub = dst[y:y + h, x:x + w]
    sub[src != 0] = src[src != 0]


def save(arr, name, pal):
    im = Image.fromarray(arr, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(os.path.join(D, name), transparency=0)
    print('%-16s %dx%d' % (name, arr.shape[1], arr.shape[0]))


def main():
    pal = Image.open(os.path.join(D, 'bg_dojo_md.png')).getpalette()[:48]
    sheet = np.array(Image.open(os.path.join(D, SRC)).convert('RGBA'))
    idx = to_index(sheet, pal)

    # ---- la puerta (con la puerta pintada: el cuadro 1 es el 0 "respirando") ----
    door = np.zeros((80, 160), np.uint8)
    for i, r in enumerate(DOOR):
        c = tight(idx, r)
        assert c.shape == (80, 78), c.shape
        put(door, c, i * 80, 0)
    save(door, 'dojo_tdoor.png', pal)

    # ---- siluetas ----------------------------------------------------------
    sil = np.zeros((64, 128), np.uint8)
    for i, r in enumerate(SIL):
        c = tight(idx, r)
        assert c.shape == (58, 62), c.shape
        put(sil, c, i * 64 + 1, 3)
    save(sil, 'dojo_tsil.png', pal)

    # ---- el tigre: pies abajo, centrado en X -------------------------------
    rows = [[CROUCH], [LEAP], RUN]
    tg = np.zeros((TIGER_H * 3, TIGER_W * 3), np.uint8)
    for ri, frames in enumerate(rows):
        for fi, r in enumerate(frames):
            c = tight(idx, r)
            h, w = c.shape
            assert w <= TIGER_W and h <= TIGER_H, (ri, fi, w, h)
            put(tg, c, fi * TIGER_W + (TIGER_W - w) // 2, ri * TIGER_H + TIGER_H - h)
            print('  tiger fila %d cuadro %d  %3dx%3d' % (ri, fi, w, h))
    save(tg, 'dojo_tiger.png', pal)

    # ---- sombra del salto --------------------------------------------------
    sh = np.zeros((8, 80), np.uint8)
    c = tight(idx, SHADOW)
    put(sh, c, 0, 1)
    save(sh, 'dojo_tshadow.png', pal)

    # ---- llamas ------------------------------------------------------------
    fl = np.zeros((24, 48), np.uint8)
    for i, r in enumerate(FLAME):
        c = tight(idx, r)
        h, w = c.shape
        put(fl, c, i * 16 + (16 - w) // 2, 24 - h)
    save(fl, 'dojo_tflame.png', pal)


if __name__ == '__main__':
    main()
