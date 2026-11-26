#!/usr/bin/env python3
# =============================================================================
# gen_sega_logo_wave.py (26/11) -- logo de SEGA con el efecto "ola" del golpe
# =============================================================================
# Entrada (arte de Gustavo, NO se toca):
#     res/images/title_scene/sega_logo_animated.png
#         600x49, 8 colores, 5 cuadros de 120x49 en una fila:
#         0 = logo normal, 1..4 = una letra grande (S, E, G, A).
# Salida (la que compila rescomp, ver res/intro.res: sega_logo_wave_spr):
#     res/sprites/sega_logo_wave_gen.png   600x56 (5 cuadros de 120x56)
#
# POR QUE SE GENERA:
#   - rescomp exige alto multiplo de 8 (49 -> 56). Se agregan 7 filas
#     transparentes ABAJO: el dibujo no se mueve dentro del cuadro (asi el
#     cuadro 0 queda en x 12..119, y 4..40, y las letras grandes suben a y = 0).
#   - Los 8 colores de la hoja son EXACTAMENTE colores de la paleta del logo de
#     la intro (res/sprites/logo_sega_14_5.png, 16 colores), pero con otros
#     indices. Se reindexa a ESA paleta: asi los dos sprites comparten PAL0 y en
#     el golpe no hay que cambiar la paleta (cambiarla un cuadro antes de que
#     lleguen los tiles nuevos dejaba el logo oscuro y rayado un instante).
#
# Uso:  python3 tools/gen_sega_logo_wave.py
# =============================================================================
import os
import sys

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "res", "images", "title_scene", "sega_logo_animated.png")
DST = os.path.join(ROOT, "res", "sprites", "sega_logo_wave_gen.png")
PAL_SRC = os.path.join(ROOT, "res", "sprites", "logo_sega_14_5.png")   # paleta a compartir

FRAMES = 5
CELL_W = 120
PAD_H = 56      # alto de la celda: multiplo de 8 (7 tiles)


def main():
    im = Image.open(SRC)
    if im.mode != "P":
        sys.exit("El logo animado tiene que ser indexado")
    a = np.asarray(im).astype(np.uint8)
    h, w = a.shape
    if w != CELL_W * FRAMES:
        sys.exit("Ancho %d: se esperan %d cuadros de %d" % (w, FRAMES, CELL_W))
    if h > PAD_H:
        sys.exit("Alto %d no entra en %d" % (h, PAD_H))
    # Reindexa por color EXACTO contra la paleta del logo de la intro.
    ref = Image.open(PAL_SRC)
    rp = ref.getpalette()[:48]
    ref_cols = [tuple(rp[i * 3:i * 3 + 3]) for i in range(16)]
    np_ = im.getpalette()
    lut = np.zeros(256, np.uint8)
    for i in sorted(set(a.flatten().tolist())):
        if i == 0:
            continue                     # 0 = transparente
        col = tuple(np_[i * 3:i * 3 + 3])
        # indice 0 y 1 del logo son negros (el 0 es el transparente): se busca desde el 2
        cand = [j for j in range(2, 16) if ref_cols[j] == col]
        if not cand:
            sys.exit("El color %s (indice %d) no esta en la paleta del logo de la intro" % (col, i))
        lut[i] = cand[0]
    out = np.zeros((PAD_H, w), np.uint8)
    out[:h, :] = lut[a]
    img = Image.fromarray(out, "P")
    img.putpalette(ref.getpalette())
    img.save(DST, transparency=0)
    print("%s  %dx%d  (%d cuadros de %dx%d)" % (os.path.basename(DST), w, PAD_H,
                                                 FRAMES, CELL_W, PAD_H))


if __name__ == "__main__":
    main()
