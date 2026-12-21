#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# (13/12) Cintas de Mike en el indice 15 (naranja de su bandana) en vez del 7 (amarillo del plastron).
#
# En la hoja de Mike (mike_new_13x13.png) las munequeras / rodilleras / tobilleras y los reflejos de la bandana estan en el
# indice 7, el mismo del plastron y de los mangos de los nunchakus. Con solo paleta no hay forma de separarlas: el modo
# EASTMAN-LAIRD pone el 7 en blanco y las cintas quedaban blancas. Este script NO dibuja nada: cambia de indice (7 -> 15)
# los pixeles que ya estaban, sin tocar la forma. Criterio, por cada cuadro de 104x104: se toma cada componente conexo
# (8 vecinos) de pixeles de indice 7; si es chico (< AREA_MAX px) y al menos RING_MIN de los pixeles que lo rodean son de
# indice 15 (la bandana / las cintas naranjas que ya existian: el reflejo amarillo de una cinta esta rodeado de naranja),
# pasa al 15. El plastron (grande, y casi sin naranja alrededor), el caparazon y los nunchakus quedan igual. (Con el criterio
# 'solo tocar un 15' el plastron de varios cuadros, que roza la cola de la bandana, pasaba a naranja: descartado.)
# En los modos MEGA / ARCADE / MIRAGE las cintas de Mike pasan de amarillo a naranja (el indice 15 de cada paleta).
# Idempotente: marca el PNG con un texto ('mike_cintas' = '7to15') y no vuelve a tocarlo.
# Uso: python3 tools/gen_mike_cintas.py [ruta_png]   (por defecto res/sprites/players/mike_new_13x13.png desde la raiz)
import os, sys
import numpy as np
from PIL import Image, PngImagePlugin
from scipy import ndimage

CELL = 104
AREA_MAX = 70
RING_MIN = 0.15
MARK = ('mike_cintas', '7to15')

path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..',
                                                        'res', 'sprites', 'players', 'mike_new_13x13.png')
im = Image.open(path)
assert im.mode == 'P', im.mode
if getattr(im, 'text', {}).get(MARK[0]) == MARK[1]:
    print('ya reindexado:', path); sys.exit(0)
a = np.array(im)
h, w = a.shape
assert w % CELL == 0 and h % CELL == 0
n_total = n_change = 0
st8 = np.ones((3, 3), bool)
for cy in range(0, h, CELL):
    for cx in range(0, w, CELL):
        c = a[cy:cy + CELL, cx:cx + CELL]          # vista: se modifica en 'a'
        m7 = (c == 7)
        if not m7.any(): continue
        n_total += int(m7.sum())
        lab, k = ndimage.label(m7, structure=st8)
        for i in range(1, k + 1):
            comp = (lab == i)
            if comp.sum() >= AREA_MAX: continue
            ring = ndimage.binary_dilation(comp, structure=st8) & ~comp
            if (c[ring] == 15).sum() >= RING_MIN * ring.sum():
                c[comp] = 15
                n_change += int(comp.sum())
out = Image.fromarray(a, 'P')
out.putpalette(im.getpalette())
meta = PngImagePlugin.PngInfo()
meta.add_text(*MARK)
kw = {'pnginfo': meta}
if 'transparency' in im.info: kw['transparency'] = im.info['transparency']
if 'dpi' in im.info: kw['dpi'] = im.info['dpi']
out.save(path, **kw)
print('indice 7: %d px, pasados al 15: %d px -> %s' % (n_total, n_change, path))
