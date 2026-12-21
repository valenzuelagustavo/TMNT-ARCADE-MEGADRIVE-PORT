#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================================
# gen_sewer_artista.py (12/12) -- cocodrilo del Sewer (arte nuevo del artista) y paleta de los sprites de PAL0
# =============================================================================
# 1) COCODRILO. El artista mando un cocodrilo nuevo (res/images/lvl_3_sewer/_artista/sewer_gator_artista.png, 256x32, la
#    paleta nueva del fondo): la sombra de abajo, que era roja oscura (indice 1), ahora es azul marino sin tramar (indice 3),
#    y unos 150 pixeles del borde del cuerpo pasan del 13 al 12. El indice 3 solo lo usa esa sombra. Aca el azul marino se pasa
#    a DITHERING TOTAL: tablero (x+y) par -> indice 3, impar -> transparente (como las otras sombras tramadas). El resto queda
#    igual. Salida: res/images/lvl_3_sewer/sewer_gator_pal0.png (lo que lee level3_1_far.res).
# 2) PALETA. Los sprites que se dibujan en PAL0 (sewer_rat.png, sewer_gator_pal0.png, sewer_hole_N.png) llevan en el PNG la
#    paleta del fondo (bg_sewer_md.png, la que carga pal_sewer): se les pone la actual (solo la tabla de colores, los indices
#    de los pixeles no cambian; en el juego igual los dibuja PAL0).
# Ejecutar DESPUES de tools/gen_level3_1_bg.py (que arma bg_sewer_md.png con la paleta nueva). Es idempotente.
# OJO: no correr gen_sewer_gator.py pal0 (saca los indices viejos de bg_sewer_md.png ni remap_sewer_pal0.py: pisarian el cocodrilo).
# Uso: python3 tools/gen_sewer_artista.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_3_sewer')
SHADOW_IDX = 3


def save(a, palette, path):
    out = Image.fromarray(a, 'P')
    out.putpalette(palette + [0] * (768 - len(palette)))
    out.save(path, optimize=False, transparency=0)


def main():
    pal = Image.open(os.path.join(D, 'bg_sewer_md.png')).getpalette()[:48]
    pal = pal + [0] * (48 - len(pal))
    src = np.array(Image.open(os.path.join(D, '_artista', 'sewer_gator_artista.png')))
    assert src.shape == (32, 256), src.shape
    a = src.copy()
    yy, xx = np.nonzero(a == SHADOW_IDX)
    n = len(yy)
    for y, x in zip(yy, xx):
        if (x + y) % 2:
            a[y, x] = 0
    save(a, pal, os.path.join(D, 'sewer_gator_pal0.png'))
    print('sewer_gator_pal0.png: sombra azul marino (%d px) -> tablero, quedan %d' % (n, int((a == SHADOW_IDX).sum())))
    for f in ['sewer_rat.png'] + ['sewer_hole_%d.png' % i for i in range(5)]:
        p = os.path.join(D, f)
        im = Image.open(p)
        save(np.array(im), pal, p)
    print('paleta de PAL0 puesta en sewer_rat.png y sewer_hole_0..4.png')


if __name__ == '__main__':
    main()
