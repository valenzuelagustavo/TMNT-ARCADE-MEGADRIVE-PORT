#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_traag_new_palette.py (12/11) -- Traag con la paleta nueva (hoja "traag_boss new 1.png" de Gustavo)
=====================================================================================================
Entrada:  res/sprites/traag_boss new 1.png (1440x911): franja de 15 filas arriba con los colores de la paleta
          y debajo la hoja de siempre (9 x 8 celdas de 160x112, mismas mascaras que la vieja pixel a pixel).
Salida:   res/sprites/traag_boss.png      la hoja sin la franja (1440x896), paleta nueva (16 entradas: la 15 negra)
          res/sprites/traag_missil_new.png el misil (160x16) pasado a la paleta nueva por escalera de colores
          (traag.c carga la paleta de traag_boss en PAL3 y el misil comparte esa linea). traag_missil.png (la
          vieja) queda porque tools/gen_sewer_missile.py parte de ella.
La hoja vieja quedo en res/sprites/_descartados/traag_boss_paleta_vieja.png.
(tools/gen_traag_arcade.py y gen_traag_fx.py armaban la hoja vieja: no correrlos, pisan esta.)
(12/12) La hoja del juego ahora lleva la sombra negra tramada del artista (tools/gen_traag_granitor_shadow.py): NO correr
este script, la pisaria sin sombra.
Uso (desde la raiz):  python tools/gen_traag_new_palette.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
STRIP = 15
# misil viejo -> paleta nueva (claro a oscuro): rosa claro -> naranja claro (1), naranja medio (2),
# rojizo -> naranja oscuro (12), marron (3); grises -> 5 / 6; blanco -> 10
MISSIL_MAP = {0: 0, 5: 1, 11: 2, 10: 12, 9: 3, 8: 5, 6: 6, 13: 10}


def pal16(im):
    p = im.getpalette()[:48]
    return p + [0] * (48 - len(p))


def main():
    src = Image.open(os.path.join(SPR, 'traag_boss new 1.png'))
    a = np.array(src)[STRIP:]
    assert a.shape == (896, 1440), a.shape
    pal = pal16(src)
    out = Image.fromarray(a, 'P'); out.putpalette(pal + [0] * (768 - len(pal)))
    out.save(os.path.join(SPR, 'traag_boss.png'), transparency=0)
    m = Image.open(os.path.join(SPR, 'traag_missil.png'))
    ma = np.array(m)
    lut = np.zeros(256, np.uint8)
    for k, v in MISSIL_MAP.items():
        lut[k] = v
    assert set(np.unique(ma).tolist()) <= set(MISSIL_MAP), np.unique(ma)
    mo = Image.fromarray(lut[ma], 'P'); mo.putpalette(pal + [0] * (768 - len(pal)))
    mo.save(os.path.join(SPR, 'traag_missil_new.png'), transparency=0)
    print('listo: traag_boss.png', out.size, ' traag_missil_new.png', mo.size)


if __name__ == '__main__':
    main()
