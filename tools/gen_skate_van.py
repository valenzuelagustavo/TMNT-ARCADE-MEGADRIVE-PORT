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

(10/12) AL 90 %. Gustavo trajo la camioneta y la puerta ya reducidas un 10 % (para aliviar la VRAM y el SAT cuando aparece):
    res/images/lvl_6_skate/sk_van_body_90.png   216x129  (el cuerpo, sin el panel, con el interior del abierto)
    res/images/lvl_6_skate/sk_van_door_90.png    64x57   (el panel de la puerta)
Misma paleta (indice 0 transparente). Ahora este script saca de ESAS dos hojas lo que compila rescomp, rellenando abajo con
transparente hasta un multiplo de 8:
    sk_van_b0/b1/b2.png  tres tiras de 72x136 (9x17 tiles; las filas 129..135 vacias). Las que tocan la puerta (b0, b1) traen 4 cuadros
                         (hoja de 288x136: puerta cerrada .. abierta); b2 un solo cuadro. Desde el 10/12 sk_van_door ya no se compila.
En el cuerpo nuevo la puerta va en (60, 58) (= el (67, 65) de antes por 0,9; medido contra el dibujo cerrado) y se corre 20 / 40 / 60 px
al abrirse. Las ruedas quedan en la fila 128 (antes la 142). level6_1.c: VAN_TOP 46 deja las ruedas donde estaban.
Con --100 se vuelve a generar lo de antes (cuerpo y puerta al 100 %, desde TURTLE_VAN.png) en sk_van_body/sk_van_door/sk_van_b0..2.
"""
import os
import sys
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res/images/lvl_4_garage/TURTLE_VAN.png')
OUT = os.path.join(ROOT, 'res/images/lvl_6_skate')


def make_90():
    """Lo que se compila ahora: las tiras y la puerta al 90 %, desde sk_van_body_90.png / sk_van_door_90.png."""
    body = Image.open(os.path.join(OUT, 'sk_van_body_90.png'))
    door = Image.open(os.path.join(OUT, 'sk_van_door_90.png'))
    assert body.mode == 'P' and door.mode == 'P' and body.size == (216, 129) and door.size == (64, 57)
    assert body.getpalette()[:48] == door.getpalette()[:48], 'el cuerpo y la puerta tienen que compartir la paleta'
    pal = body.getpalette()[:48]
    # (10/12) La puerta ya no es un sprite aparte: cada tira trae 4 CUADROS (el panel en x = 60 - 20 * d, d = 0 cerrada .. 3 abierta,
    # pegado encima del cuerpo, igual que lo dibujaba el sprite de la puerta). Hoja de 4 cuadros uno al lado del otro (rescomp: una
    # fila = una animacion). La tira 2 (el frente) no cambia: un solo cuadro. level6_1.c cambia el cuadro con SPR_setFrame(vanDoor).
    PX, PY, DX, NF = 60, 58, 20, 4
    body_a = np.array(body); door_a = np.array(door)
    frames = []
    for d in range(NF):
        f = np.zeros((136, 216), np.uint8); f[:129] = body_a
        ox = PX - DX * d
        sub = f[PY:PY + 57, ox:ox + 64]
        m = door_a != 0
        sub[m] = door_a[m]
        frames.append(f)
    pal768 = pal + [0] * (768 - len(pal))
    for k in range(3):
        strips = [np.ascontiguousarray(f[:, k * 72:(k + 1) * 72]) for f in frames]
        if k == 2: strips = strips[:1]
        elif all((st == strips[0]).all() for st in strips): strips = strips[:1]      # (la tira no toca la puerta)
        sheet = np.concatenate(strips, axis=1)
        o = Image.fromarray(np.ascontiguousarray(sheet), 'P'); o.putpalette(pal768)
        o.save(os.path.join(OUT, 'sk_van_b%d.png' % k), transparency=0, bits=4)
        print('sk_van_b%d.png' % k, o.size, '(%d cuadros)' % len(strips))


def make_100():
    """Lo de antes (09/11 - 08/12): al 100 %, desde TURTLE_VAN.png. Solo con --100."""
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


if __name__ == '__main__':
    make_100() if '--100' in sys.argv else make_90()
