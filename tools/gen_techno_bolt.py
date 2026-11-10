# -*- coding: utf-8 -*-
"""
gen_techno_bolt.py (10/11) -- el RAYO del pod de la pared del Technodrome
==========================================================================
Entrada: res/sprites/bolt_gen.png (2 cuadros 16x128 del relampago, paleta propia).
Salida:  res/images/lvl_8_techno/techno_bolt.png  (32x128, 2 cuadros de 16x128)
         con los indices de PAL3 (la del foot soldier blanco, la del nivel), asi
         no hace falta cargar paleta: el sprite se crea con PAL3.
Remapeo (indice de bolt_gen -> indice de PAL3):
    1 violeta oscuro -> 1  violeta       2 gris -> 4  azul
    9 celeste        -> 12 gris claro    6 blanco azulado -> 11 blanco
Uso: python3 tools/gen_techno_bolt.py
"""
import os

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')
SRC = os.path.join(ROOT, 'res', 'sprites', 'bolt_gen.png')
PAL_SRC = os.path.join(ROOT, 'res', 'sprites', 'foot_soldier_white_gen.png')
OUT = os.path.join(ROOT, 'res', 'images', 'lvl_8_techno', 'techno_bolt.png')
REMAP = {0: 0, 1: 1, 2: 4, 9: 12, 6: 11}


def main():
    a = np.array(Image.open(SRC))
    out = np.zeros_like(a)
    for s, d in REMAP.items():
        out[a == s] = d
    assert set(np.unique(a)) <= set(REMAP), np.unique(a)
    im = Image.fromarray(out, 'P')
    im.putpalette(Image.open(PAL_SRC).getpalette())
    im.save(OUT, transparency=0)
    print('techno_bolt ->', out.shape[::-1])


if __name__ == '__main__':
    main()
