#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_player_p2_sheets.py (04/12) -- version del JUGADOR 2 de las hojas de las tortugas
=====================================================================================
El artista pinta cada tortuga UNA vez (acento en los indices 12 = luz y 13 = sombra: es el JUGADOR 1). Esta herramienta
saca la del JUGADOR 2 intercambiando 12 <-> 14 y 13 <-> 15 (el resto de los indices queda igual):
  res/sprites/players/<tortuga>_new_13x13.png      ->  res/sprites/players/<tortuga>_new_13x13_p2.png
Es un intercambio puro de indices (hacerlo dos veces devuelve la hoja original) y conserva la paleta embebida.

Uso (desde la raiz):  python tools/gen_player_p2_sheets.py [leo mike don raph]
"""
import os
import sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'sprites', 'players')
LUT = list(range(256))
LUT[12], LUT[14], LUT[13], LUT[15] = 14, 12, 15, 13

def main():
    names = sys.argv[1:] or ['leo', 'mike', 'don', 'raph']
    for n in names:
        src = os.path.join(D, '%s_new_13x13.png' % n)
        dst = os.path.join(D, '%s_new_13x13_p2.png' % n)
        im = Image.open(src)
        assert im.mode == 'P', src
        out = im.point(LUT)
        out.putpalette(im.getpalette())
        out.info.update({k: v for k, v in im.info.items() if k in ('transparency',)})
        out.save(dst, transparency=im.info.get('transparency', 0))
        print('ok', os.path.basename(dst), im.size)

if __name__ == '__main__':
    main()
