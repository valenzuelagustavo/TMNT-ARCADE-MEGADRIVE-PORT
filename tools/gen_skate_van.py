# -*- coding: utf-8 -*-
"""
gen_skate_van.py (09/11) -- la camioneta de las tortugas para el FINAL DEL SKATE (nivel 6) como SPRITES.
En el garage (garage_van.c) va dibujada en BG_A, pero en el skate BG_A es la ruta: aca son dos sprites,
como los objetos 40 y 41 del arcade (la camioneta y su puerta):
    sk_van_body  240x144  (referencia; desde el 08/12 se compilan sk_van_b0/b1/b2, una tira de 80x144 cada una)
                          el dibujo CERRADO sin el panel y con el interior del abierto (20/11), en 3 cuadros de
                          80x144 (SGDK: a lo sumo 16 sprites de hardware por Sprite): van 3 Sprites lado a lado
    sk_van_door   72x64   el panel de la puerta del dibujo CERRADO (x 67..132, filas 85..142 del dibujo),
                          que se corre 22 / 44 px hacia atras al abrirse (los estados de gen_garage_van.py)
Paleta: la de TURTLE_VAN.png (indice 0 transparente).
    python3 tools/gen_skate_van.py
"""
import os
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res/images/lvl_4_garage/TURTLE_VAN.png')
OUT = os.path.join(ROOT, 'res/images/lvl_6_skate')
IMG_W, CLOSED_X, OPEN_X = 240, 2, 244
CROP_Y0, H = 20, 144
PX0, PX1, PY0, PY1 = 67, 133, 85, 143
im = Image.open(SRC)
pal = im.getpalette()[:48]
a = np.array(im)
# (20/11) El cuerpo NO es el dibujo abierto tal cual: ese trae el panel (las 4 cajas) pintado a la izquierda y,
# con el sprite del panel encima, la camioneta salia con DOBLE puerta. Ahora el cuerpo es el dibujo CERRADO
# con el interior del abierto en el hueco (como los estados de gen_garage_van.py) y SIN panel; el panel
# es solo el sprite sk_van_door, que se corre hasta x = 1 (donde el dibujo abierto lo tiene).
C = a[CROP_Y0:CROP_Y0 + H, CLOSED_X:CLOSED_X + IMG_W].copy()
O = a[CROP_Y0:CROP_Y0 + H, OPEN_X:OPEN_X + IMG_W].copy()
y0, y1 = PY0 - CROP_Y0, PY1 - CROP_Y0
body = C
body[y0:y1 + 1, PX0:PX1 + 1] = O[y0:y1 + 1, PX0:PX1 + 1]          # el interior
body[y0:y1 + 1, PX0] = O[y0:y1 + 1, PX0 + 1]
door = np.zeros((64, 72), np.uint8)
p = a[PY0:PY1 + 1, CLOSED_X + PX0:CLOSED_X + PX1]
door[:p.shape[0], :p.shape[1]] = p
for name, arr in (('sk_van_body.png', body), ('sk_van_door.png', door)):
    o = Image.fromarray(arr, 'P'); o.putpalette(pal + [0] * (768 - len(pal)))
    o.save(os.path.join(OUT, name), transparency=0, bits=4)
    print(name, o.size)
print('puerta: x', PX0, 'y', PY0 - CROP_Y0, 'dentro del cuerpo')
# (08/12) Las 3 tiras tambien como 3 PNG de UN cuadro (sk_van_b0/b1/b2): SGDK reserva en la VRAM el maximo de tiles de
# TODOS los cuadros de la definicion para cada Sprite, y con 3 Sprites de sk_van_body se reservaba 3 x 172 aunque la
# tira 2 usa 138 (con 2 jugadores la puerta se quedaba a 2 tiles: 70 libres de 72 y la camioneta no aparecia).
# res/level6_1.res usa estas tres; sk_van_body.png queda de referencia (ya no se compila).
for k in range(3):
    o = Image.fromarray(np.ascontiguousarray(body[:, k * 80:(k + 1) * 80]), 'P'); o.putpalette(pal + [0] * (768 - len(pal)))
    o.save(os.path.join(OUT, 'sk_van_b%d.png' % k), transparency=0, bits=4)
    print('sk_van_b%d.png' % k, o.size)
