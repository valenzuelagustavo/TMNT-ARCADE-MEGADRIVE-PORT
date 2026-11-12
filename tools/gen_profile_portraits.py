#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_profile_portraits.py (12/11) -- retratos de la escena de perfiles = los del selector de personajes
=====================================================================================================
Fuente: res/images/hiscore/tela pontuação.png (hoja de Gustavo, paleta del selector), FILA 1: los 4 retratos CON
fondo de color (identicos a los de "select player_15 CORES.png": Leo azul, Mike naranja, Don violeta, Raph
violeta/amarillo...). Salida: res/images/profiles/profile_portraits.png, 256x128 = 4 cuadros de 64x128
(Leo, Mike, Don, Raph) con la paleta unica del selector (se carga en PAL0 una vez y sirve para los 4).
Reemplaza a res/images/profiles/{leo,mike,don,raph}_profile.png (a _descartados/).
Uso (desde la raiz):  python tools/gen_profile_portraits.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
TELA = os.path.join(ROOT, 'res', 'images', 'hiscore', 'tela pontuação.png')
OUT = os.path.join(ROOT, 'res', 'images', 'profiles', 'profile_portraits.png')
ROW1_Y = 15


def main():
    im = Image.open(TELA)
    a = np.array(im)
    out = np.zeros((128, 64 * 4), np.uint8)
    for t in range(4):
        x0 = 13 + 77 * t
        out[:, t * 64:(t + 1) * 64] = a[ROW1_Y:ROW1_Y + 128, x0:x0 + 64]
    o = Image.fromarray(out, 'P')
    o.putpalette(im.getpalette())
    o.save(OUT, transparency=0)
    print('listo: %s' % os.path.relpath(OUT, ROOT))


if __name__ == '__main__':
    main()
