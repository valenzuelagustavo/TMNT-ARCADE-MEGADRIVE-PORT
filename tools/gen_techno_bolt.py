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
(10/11) Tambien: res/sprites/bolt_init_gen.png (32x16, RGBA, 2 cuadros 16x16 con la PUNTA del
rayo: lo que va justo arriba del primer cuadro, para que el comienzo no se vea cortado) ->
techno_bolt_init.png (indexado, mismos indices de PAL3). Colores RGB -> indice PAL3:
    (180,0,148) violeta -> 1   (0,0,255) azul -> 4   (255,255,255) blanco -> 11
    (192,192,192) gris claro -> 12   transparente -> 0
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
SRC_INIT = os.path.join(ROOT, 'res', 'sprites', 'bolt_init_gen.png')
OUT_INIT = os.path.join(ROOT, 'res', 'images', 'lvl_8_techno', 'techno_bolt_init.png')
RGB2IDX = {(180, 0, 148): 1, (0, 0, 255): 4, (255, 255, 255): 11, (192, 192, 192): 12}


def gen_init():
    a = np.array(Image.open(SRC_INIT).convert('RGBA'))
    out = np.zeros(a.shape[:2], np.uint8)
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            if a[y, x, 3] == 0:
                continue
            out[y, x] = RGB2IDX[tuple(int(v) for v in a[y, x, :3])]
    im = Image.fromarray(out, 'P')
    im.putpalette(Image.open(PAL_SRC).getpalette())
    im.save(OUT_INIT, transparency=0)
    print('techno_bolt_init ->', out.shape[::-1])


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
    gen_init()


if __name__ == '__main__':
    main()
