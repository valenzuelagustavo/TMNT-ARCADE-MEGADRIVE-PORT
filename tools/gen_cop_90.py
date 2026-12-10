# -*- coding: utf-8 -*-
"""
gen_cop_90.py (10/12) -- el helicoptero del skate (nivel 6) AL 90 %.
Gustavo trajo el cuerpo y el rotor ya reducidos un 10 %:
    res/images/lvl_6_skate/sk_cop_body_90.png    100x108   (antes 112x120)
    res/images/lvl_6_skate/sk_cop_rotor_90.png   302x72    (2 cuadros de 151x72; antes 2 de 168x80)
Misma paleta que los anteriores (indice 0 transparente). rescomp necesita multiplos de 8, asi que este script rellena con
transparente a la derecha / abajo y deja lo que se compila:
    sk_cop_body.png    104x112   (13x14 tiles)
    sk_cop_rotor.png   304x72    (2 cuadros de 152x72, 19x9 tiles)
Las medidas del cuadro de 168x168 del arte pasan a 0,9 (level6_1.c: COP_FRAME_W 152, COP_BODY 7,43, COP_ROTOR -14,0, ancla 58,
punta del arma 42,145). Los PNG al 100 % salian de tools/gen_level6_skate.py (que sigue generando esos); correr ESTE despues.
    python3 tools/gen_cop_90.py
"""
import os
import numpy as np
from PIL import Image
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'res/images/lvl_6_skate')


def pad(a, w, h):
    o = np.zeros((h, w), np.uint8); o[:a.shape[0], :a.shape[1]] = a
    return o


def save(a, pal, name):
    im = Image.fromarray(np.ascontiguousarray(a), 'P'); im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(os.path.join(D, name), transparency=0, bits=4)
    print(name, im.size)


body = Image.open(os.path.join(D, 'sk_cop_body_90.png')); rotor = Image.open(os.path.join(D, 'sk_cop_rotor_90.png'))
assert body.mode == 'P' and rotor.mode == 'P' and body.size == (100, 108) and rotor.size == (302, 72)
pal = body.getpalette()[:48]
assert rotor.getpalette()[:48] == pal, 'el cuerpo y el rotor tienen que compartir la paleta'
save(pad(np.array(body), 104, 112), pal, 'sk_cop_body.png')
r = np.array(rotor)
save(np.concatenate([pad(r[:, :151], 152, 72), pad(r[:, 151:], 152, 72)], axis=1), pal, 'sk_cop_rotor.png')
