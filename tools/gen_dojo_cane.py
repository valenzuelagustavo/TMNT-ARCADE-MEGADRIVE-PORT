# -*- coding: utf-8 -*-
"""
gen_dojo_cane.py (10/11) -- UNA caña de bambú del piso del Dojo (5-2)
=====================================================================
Mismas piezas que gen_dojo_props.py ("sprites_bambu e vela.png": CANE 8x64 y el agujerito), pero
una sola caña por sprite (antes eran 4 pegadas). Salen de a una en cada punto de las 5 líneas
rojas de la tramo de las cañas (src/dojo_props.c).

    dojo_cane.png  8x72, 6 cuadros en una fila: 0 = solo el agujerito, 1..5 = la caña subiendo
                   (se ve la PUNTA; la parte de abajo sigue "en el piso"). Apoya en la fila 70.

No toca dojo_candle / dojo_bamboo / dojo_hole (los generan gen_dojo_props.py y gen_dojo_hole.py).
Uso:  python3 tools/gen_dojo_cane.py
"""
import os
import sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_dojo_props as G

CW, CH = 8, 72


def main():
    pal = G.palette()
    sheet = np.array(Image.open(os.path.join(G.D, G.SRC)).convert('RGBA'))
    sheet[:G.SWATCH_ROWS] = 0
    idx = G.to_index(sheet, pal)

    def crop(r):
        x, y, w, h = r
        return idx[y:y + h, x:x + w]

    cane = crop(G.CANE)
    hole = crop(G.HOLE)
    n = 1 + len(G.RISE_H)
    out = np.zeros((CH, CW * n), np.uint8)
    for f in range(n):
        G.put(out, hole, f * CW, G.HOLE_Y)
        if f:
            vis = cane[:G.RISE_H[f - 1]]
            G.put(out, vis, f * CW, G.CANE_FOOT - vis.shape[0])
    G.save(out, 'dojo_cane.png', pal)


if __name__ == '__main__':
    main()
