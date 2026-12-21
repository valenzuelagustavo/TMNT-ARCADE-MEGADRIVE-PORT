#!/usr/bin/env python3
# (06/12) Bola de hierro del 1-1 repintada sobre la paleta de los FOOT SOLDIERS (PAL2).
# Antes usaba PAL1 (tortugas) y los modos de color COMICS/MIRAGE/ARCADE le cambiaban
# los grises. Los foot soldiers comparten PAL2 en los tres modos con los mismos grises
# (12 claro, 13 medio, 14 oscuro, 15 negro) y el 4 como brillo.
# Origen: res/sprites/orig/iron_ball_pal1_tortugas.png (indices 1,4,10,13 + 0 transparente).
import sys
from PIL import Image
import numpy as np
SRC = 'res/sprites/orig/iron_ball_pal1_tortugas.png'
DST = 'res/sprites/iron_ball.png'
PAL = 'res/sprites/soldiers/foot_soldier_purple_13x13.png'
MAP = {0: 0, 1: 15, 4: 13, 10: 12, 13: 4}     # contorno->negro, sombra->13, medio->12, brillo->4
a = np.array(Image.open(SRC))
b = np.zeros_like(a)
for k in np.unique(a):
    b[a == k] = MAP[int(k)]
im = Image.fromarray(b.astype('uint8'), 'P')
im.putpalette(Image.open(PAL).getpalette())
im.save(DST)
print('ok', DST, sorted(set(int(x) for x in np.unique(b))))
