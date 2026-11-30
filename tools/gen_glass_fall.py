# -*- coding: utf-8 -*-
"""
gen_glass_fall.py (30/11) -- los vidrios que caen cuando se rompe una ventana (2-1 y fabrica).
Fuente: res/sprites/glass_falen.png (dibujo de Gustavo, 44x42, indices 0 = nada, 1 y 2 = dos grises).
Los sprites de estas ventanas se dibujan con PAL0 (la paleta del fondo), asi que el gris tiene que ser el INDICE
del gris claro (222,222,222) de cada fondo: en el 2-1 es el 14 (lvl21_pal) y en la fabrica el 5 (bg_factory).
Salida (48x48 = 6x6 tiles, centrado, la paleta del PNG es la del fondo de cada nivel):
    res/sprites/glass_fall_21.png   2-1
    res/sprites/glass_fall_71.png   fabrica
    python3 tools/gen_glass_fall.py
"""
import os
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
src = np.array(Image.open(os.path.join(SPR, 'glass_falen.png')))
h, w = src.shape
W = H = 48
ox, oy = (W - w) // 2, (H - h) // 2
for name, pal_png, idx in (('glass_fall_21.png', os.path.join(ROOT, 'res', 'images', 'lvl_2_scene', 'genesis', 'lvl21_pal.png'), 14),
                           ('glass_fall_71.png', os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'bg_factory.png'), 5)):
    pal = Image.open(pal_png).getpalette()[:48]
    assert tuple(pal[idx * 3:idx * 3 + 3]) == (222, 222, 222), (name, pal[idx * 3:idx * 3 + 3])
    out = np.zeros((H, W), np.uint8)
    out[oy:oy + h, ox:ox + w][src > 0] = idx
    im = Image.fromarray(out, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(os.path.join(SPR, name), transparency=0)
    print(name, im.size, 'pixeles:', int((out > 0).sum()))
