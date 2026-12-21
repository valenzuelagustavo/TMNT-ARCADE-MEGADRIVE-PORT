#!/usr/bin/env python3
# (08/12) Quita los BRAZOS del misil del morado de la carretera (res/images/lvl_5_freeway/fw_thr_rocket.png).
# El misil que saca tools/rip_arcade_carrier.py trae dibujadas las manos/brazos del soldado del arcade colgando debajo;
# ahora el cuerpo es el morado de la hoja comun (fila ENEMY_ANIM_MISSILE), que ya trae sus propios brazos arriba, y se
# veian dos pares. Sin los brazos, el misil queda apoyado DIRECTAMENTE en las manos (src/level5_1.c, THR_ROCKET_*).
# Idempotente: correrlo despues de rip_arcade_carrier.py. Cuadros 0 y 1 (carga): se borra desde la fila 20 en las
# columnas < 42 (las aletas estan a la derecha) y 3 px del brazo derecho en la fila 19; cuadro 2 (apunta, 3 filas mas
# abajo): desde la fila 23 y los restos de la fila 22.
import os
import numpy as np
from PIL import Image

P = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'res', 'images', 'lvl_5_freeway', 'fw_thr_rocket.png')
im = Image.open(P)
a = np.array(im)
for f in (0, 1):
    a[20:, f * 64:f * 64 + 42] = 0
    a[19, f * 64 + 35:f * 64 + 38] = 0
a[23:, 128:128 + 41] = 0
a[22, 128 + 34:128 + 39] = 0
a[22, 128 + 21] = 0
out = Image.fromarray(a, 'P')
out.putpalette(im.getpalette())
out.save(P)
print('fw_thr_rocket.png sin brazos')
