#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_board_colors.py (19/12) -- las patinetas de las tortugas (6-1) con el color de la bandana de cada una
=========================================================================================================
Entrada : res/images/lvl_6_skate/sk_board_turtle_f.png (128x24: 2 cuadros de llama; la cubierta es el indice 9 = azul de Leo)
Salida  : res/images/lvl_6_skate/sk_board_turtle_c.png (128x96: una FILA por tortuga, en el orden de charIndex, cada una con los
          2 cuadros de la llama). Se pinta la cubierta (indice 9) con el indice de bandana de cada tortuga en la paleta PAL1:
              fila 0 Leo   9 (azul)        fila 1 Mike 15 (naranja)
              fila 2 Don  11 (violeta)     fila 3 Raph 14 (rojo)
          Son los mismos indices en todos los COLOR MODE (MEGA, ARCADE, COMICS, TOYS...), asi que el color cambia solo con el modo.
          La paleta de la hoja no cambia. 9, 11, 14 y 15 no se usan en el resto de la patineta (verificado por el script).
En el juego (level6_1.c) rescomp la ve como un sprite de 4 animaciones x 2 cuadros ("8 3", opt NONE).
Uso (desde la raiz):  python tools/gen_board_colors.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_6_skate')
DECK = 9
BANDANA = (9, 15, 11, 14)          # Leo, Mike, Don, Raph (charIndex 0..3)


def main():
    im = Image.open(os.path.join(D, 'sk_board_turtle_f.png'))
    assert im.mode == 'P' and im.size == (128, 24)
    a = np.array(im)
    for i in BANDANA:
        if i != DECK:
            assert not (a == i).any(), 'el indice %d ya se usa en la patineta' % i
    out = np.zeros((24 * len(BANDANA), 128), np.uint8)
    for k, idx in enumerate(BANDANA):
        r = a.copy()
        r[r == DECK] = idx
        out[k * 24:(k + 1) * 24] = r
    o = Image.fromarray(out, 'P')
    o.putpalette(im.getpalette())
    o.save(os.path.join(D, 'sk_board_turtle_c.png'), transparency=0)
    print('sk_board_turtle_c.png', o.size, 'cubierta (indice %d) -> %s' % (DECK, BANDANA))


if __name__ == '__main__':
    main()
