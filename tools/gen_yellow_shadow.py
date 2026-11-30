#!/usr/bin/env python3
# (30/11) Soldados Yellow: los frames de patada voladora (fila 13, cols 1-3) no traian sombra en el suelo
# (el reporte del tester "some Yellow foot soldiers seem to be missing shadows"). La sombra va HORNEADA en el
# arte (no hay sprite aparte), asi que se dibuja una elipse con el indice 13 (el mismo de los frames de suelo
# de las filas 0-14) bajo los pies, solo sobre pixeles transparentes. Idempotente.
import sys
import numpy as np
from PIL import Image
P = 'res/sprites/Foot_Soldier_Yellow_boomerang.png'
CW, CH = 96, 104
SH = 13
# (fila, col, cx, cy, rx, ry)
FRAMES = [(13, 1, 44, 98, 12, 2.6), (13, 2, 46, 98, 13, 2.6), (13, 3, 46, 98, 13, 2.6)]
im = Image.open(P)
assert im.mode == 'P'
a = np.array(im)
for (r, c, cx, cy, rx, ry) in FRAMES:
    cell = a[r*CH:(r+1)*CH, c*CW:(c+1)*CW]
    for y in range(CH):
        for x in range(CW):
            d = ((x-cx)/rx)**2 + ((y-cy)/ry)**2
            if d <= 1.0 and cell[y, x] == 0:
                # borde dithered (tablero) para que no sea un ovalo duro
                if d > 0.62 and (x+y) % 2: continue
                cell[y, x] = SH
out = Image.fromarray(a, 'P'); out.putpalette(im.getpalette())
if 'transparency' in im.info: out.info['transparency'] = im.info['transparency']
out.save(P, transparency=im.info.get('transparency', 0)) if 'transparency' in im.info else out.save(P)
print('ok')
