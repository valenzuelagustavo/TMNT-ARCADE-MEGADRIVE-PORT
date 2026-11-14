# -*- coding: utf-8 -*-
"""
gen_techno_door_foots.py (14/11) -- la PUERTA por donde salen los foot soldiers (Technodrome, 8-1)
==================================================================================================
Entrada: res/images/lvl_8_techno/door_technodrome_foots.png  (la hoja que dibujo Gustavo)
         5 cuadros de 32x63 en fila: 0 puerta cerrada ... 4 abierta. El indice 9 es transparente.
Salida:  res/images/lvl_8_techno/techno_door_foots.png  (160x64, 5 cuadros de 32x64)
  - rescomp pide alto multiple de 8: se agrega UNA fila transparente ABAJO (el sprite va con su
    borde de arriba en y 48 del mapa, el hueco ocupa y 48-110, la fila 111 queda vacia).
  - Los colores pasan a los indices de pal_techno (res/images/lvl_8_techno/techno_pal.png): el
    sprite se dibuja en PAL0, la paleta del mapa, asi que el indice del PNG ES el color del VDP.
        (0,16,99) #001063 -> 2    (99,82,107) #63526B -> 8    (115,107,123) #736B7B -> 14
        transparente -> 0
    Los 3 colores NO son de los que laten con techPalStep (3,4,6,9,10,12); el 2 si intercambia con
    el 7 en el parpadeo del techo, igual que el mapa (la puerta late junto con el resto).
Uso: python3 tools/gen_techno_door_foots.py
"""
import os

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.join(HERE, '..', 'res', 'images', 'lvl_8_techno')
SRC = os.path.join(D, 'door_technodrome_foots.png')
PAL = os.path.join(D, 'techno_pal.png')
OUT = os.path.join(D, 'techno_door_foots.png')
FW, FH, NF = 32, 63, 5


def main():
    src = Image.open(SRC)
    assert src.size == (FW * NF, FH), src.size
    sp = src.getpalette()
    tr = src.info.get('transparency')
    assert isinstance(tr, int), 'se esperaba un indice transparente'
    pal = Image.open(PAL)
    pp = pal.getpalette()
    pal_rgb = {tuple(pp[i * 3:i * 3 + 3]): i for i in range(16) if i != 0}
    lut = {}
    for i in set(np.unique(np.array(src)).tolist()):
        if i == tr:
            lut[i] = 0
        else:
            rgb = tuple(sp[i * 3:i * 3 + 3])
            assert rgb in pal_rgb, ('color fuera de pal_techno', i, rgb)
            lut[i] = pal_rgb[rgb]
    a = np.array(src)
    out = np.zeros((FH + 1, FW * NF), np.uint8)
    for i, j in lut.items():
        out[:FH][a == i] = j
    im = Image.fromarray(out, 'P')
    im.putpalette(pp)
    im.save(OUT, transparency=0)
    print('techno_door_foots ->', out.shape[::-1], 'mapa de indices', lut)


if __name__ == '__main__':
    main()
