# -*- coding: utf-8 -*-
"""
gen_dojo_props.py (05/11) -- utileria del Dojo (5-2)
===================================================
"sprites_bambu e vela.png" (del artista) trae: 3 cuadros del CANDELABRO con la
llama, el candelabro INCLINADO con el apagavelas (el que sale volando), una
CANA de bambu y un AGUJERITO. Se recortan, se pasan a la paleta del nivel
(bg_dojo_md.png, PAL0; el indice 0 es transparente) y se arman en hojas:

    dojo_candle.png  32x64   fila 0: 3 cuadros de llama (anim 0)
                             fila 1: el candelabro volando (anim 1)
    dojo_bamboo.png  32x72   6 cuadros en una fila: 0 = solo el agujero,
                             1..5 = las 4 canas subiendo (se ve la PUNTA de
                             las canas, la parte de abajo sigue "en el piso")
    dojo_hole.png    32x16   2 cuadros: 0 = el hueco recien abierto (chico),
                             1 = el hueco completo (el circulo negro del piso)

Uso:  python3 tools/gen_dojo_props.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
SRC = 'sprites_bambu e vela.png'
SWATCH_ROWS = 9           # tira de colores de arriba (y 0..7) + 1 de aire

# Recortes en la hoja: (x, y, w, h)
FLAME = [(2, 17, 12, 61), (15, 16, 12, 62), (28, 18, 12, 60)]
TILTED = (53, 17, 29, 54)
CANE = (98, 15, 8, 64)
HOLE = (107, 76, 8, 3)

RISE_H = [14, 28, 42, 56, 64]       # alto visible de la caña en cada cuadro de subida
BAMBOO_CELL = (32, 72)
CANE_FOOT = 70                      # fila (celda) donde apoyan las canas
HOLE_Y = 69                         # primera fila del agujero en la celda


def palette():
    pal = Image.open(os.path.join(D, 'bg_dojo_md.png')).getpalette()[:48]
    return pal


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


def save(arr, name, pal):
    im = Image.fromarray(arr, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(os.path.join(D, name), transparency=0)
    print('%-16s %dx%d' % (name, arr.shape[1], arr.shape[0]))


def put(dst, src, x, y):
    h, w = src.shape
    sub = dst[y:y + h, x:x + w]
    sub[src != 0] = src[src != 0]


def main():
    pal = palette()
    sheet = np.array(Image.open(os.path.join(D, SRC)).convert('RGBA'))
    sheet[:SWATCH_ROWS] = 0
    idx = to_index(sheet, pal)

    def crop(r):
        x, y, w, h = r
        return idx[y:y + h, x:x + w]

    # --- candelabro: 32x64, apoyado abajo, poste en el centro ---------------
    cw, ch = 32, 64
    candle = np.zeros((ch * 2, cw * 3), np.uint8)
    for i, r in enumerate(FLAME):
        c = crop(r)
        put(candle, c, i * cw + (cw - c.shape[1]) // 2, ch - c.shape[0])
    c = crop(TILTED)
    put(candle, c, (cw - c.shape[1]) // 2, ch + ch - c.shape[0])
    save(candle, 'dojo_candle.png', pal)

    # --- bambu: 4 canas pegadas, subiendo desde el agujero -------------------
    bw, bh = BAMBOO_CELL
    cane = crop(CANE)
    hole = crop(HOLE)
    n = 1 + len(RISE_H)
    bamboo = np.zeros((bh, bw * n), np.uint8)
    for f in range(n):
        for k in range(4):
            put(bamboo, hole, f * bw + k * 8, HOLE_Y)
        if f:
            vis = cane[:RISE_H[f - 1]]          # la punta
            for k in range(4):
                put(bamboo, vis, f * bw + k * 8, CANE_FOOT - vis.shape[0])
    save(bamboo, 'dojo_bamboo.png', pal)

    # --- el hueco del piso: elipse negra (indice del negro, no el 0) ---------
    p = np.array(pal, np.int32).reshape(16, 3)
    black = 1 + int((p[1:].sum(axis=1)).argmin())
    hw, hh = 32, 16
    holeim = np.zeros((hh, hw * 2), np.uint8)
    for f, (rx, ry) in enumerate(((7, 2.5), (14, 5))):
        for y in range(hh):
            for x in range(hw):
                if ((x + .5 - hw / 2) / rx) ** 2 + ((y + .5 - hh / 2) / ry) ** 2 <= 1:
                    holeim[y, f * hw + x] = black
    save(holeim, 'dojo_hole.png', pal)


if __name__ == '__main__':
    main()
