#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_profile_extra.py (22/11) -- retratos de APRIL y SPLINTER para la escena de perfiles
=======================================================================================
Entradas (res/images/profiles/): april_profile.png y april_blink_profile.png (64x128, MISMA paleta; la segunda
es el guino con el corazon) y splinter.png (64x128).
Salida: res/images/profiles/profile_april.png, 128x128 = 2 cuadros de 64x128 (0 normal, 1 guino) con la paleta
de April (se carga en PAL0). Splinter se usa tal cual (splinter.png). El indice 0 es transparente y el arte no lo usa.
Uso (desde la raiz):  python tools/gen_profile_extra.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'profiles')


def main():
    a = Image.open(os.path.join(D, 'april_profile.png'))
    b = Image.open(os.path.join(D, 'april_blink_profile.png'))
    assert a.mode == 'P' and b.mode == 'P' and a.size == (64, 128) == b.size
    assert a.getpalette()[:48] == b.getpalette()[:48], 'las paletas de April deben ser iguales'
    out = np.zeros((128, 128), np.uint8)
    out[:, :64] = np.array(a)
    out[:, 64:] = np.array(b)
    assert 0 not in np.unique(out)
    o = Image.fromarray(out, 'P')
    o.putpalette(a.getpalette())
    o.save(os.path.join(D, 'profile_april.png'), transparency=0)
    s = Image.open(os.path.join(D, 'splinter.png'))
    assert s.mode == 'P' and s.size == (64, 128)
    print('listo: profile_april.png (2 cuadros), splinter.png (%s)' % (s.size,))


if __name__ == '__main__':
    main()
