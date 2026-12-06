#!/usr/bin/env python3
"""Genera res/images/lang/md/title_menu_bg.png (320x224) para las ROM en espanol y portugues (29/11, rehecho 06/12).

Es el fondo del menu de cantidad de jugadores (res/menus.res: title_menu_bg) con el logo "TURTLES MD" en vez de
"TURTLES GENESIS".

(06/12) Fuente nueva del artista: "TELA START _MD FINAL.png" (res/images/intro_tmnt/, 320x670, mismo formato que el
arte GENESIS que lee gen_title_screens.py): tira de paleta (y 0..8), pantalla 1 (y 15..238, el final de la intro), pantalla 2
(y 296..519, el menu con el cursor) y el banner y el logo sueltos abajo. El logo MD nuevo es del mismo tamano que el de
GENESIS (termina en y = 119), asi el menu vuelve a ocupar el lugar de siempre (antes, con el logo MD grande de la hoja
"-sheet", que llegaba a y = 138, hubo que correr los renglones: DEVLOG 150/151).

Se hace igual que title_menu_bg.png de gen_title_screens.py: pantalla 2 SIN el menu ni el cursor (el menu es texto, el
cursor es el sprite title_cursor), el celeste (indice 9) pasa al indice 0 (transparente) y el color 0 de la paleta queda
celeste. Se comprueba que los colores 1..15 sean los mismos que los del title_menu_bg de Genesis (comparten PAL0 con el
cursor).

Uso: python tools/gen_title_menu_md.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, '..', 'res', 'images')
SRC = os.path.join(IMG, 'intro_tmnt', 'TELA START _MD FINAL.png')
BASE = os.path.join(IMG, 'intro_tmnt', 'genesis', 'title_menu_bg.png')
OUT_DIR = os.path.join(IMG, 'lang', 'md')
BLUE = 9
S1_Y, S2_Y = 15, 296          # pantallas 1 y 2 en el PNG (como en el arte GENESIS)
MENU_ROWS = (140, 192)        # filas con el menu y el cursor: van aparte
LOGO_END = 138                # el logo tiene que terminar antes de que empiece el menu

im = Image.open(SRC)
a = np.array(im)
assert a.shape == (670, 320), a.shape
pal = im.getpalette()[:48]
base_im = Image.open(BASE)
bp = base_im.getpalette()
for i in range(1, 16):
    assert pal[i * 3:i * 3 + 3] == bp[i * 3:i * 3 + 3], 'el indice %d tiene otro color que el de Genesis' % i
pal[0:3] = pal[BLUE * 3:BLUE * 3 + 3]                 # el 0 pasa a ser el celeste
a = np.where(a == BLUE, 0, a)

s1 = a[S1_Y:S1_Y + 224]
s2 = a[S2_Y:S2_Y + 224].copy()
assert (s1[1:121] == s2[1:121]).all(), 'las pantallas 1 y 2 no coinciden arriba'
assert not s2[LOGO_END:MENU_ROWS[0]].any(), 'hay algo entre el logo y el menu'
last = int(np.nonzero(s2[:MENU_ROWS[0]].any(axis=1))[0].max())
assert last < LOGO_END, last
s2[MENU_ROWS[0]:MENU_ROWS[1], :] = 0                  # sin el menu ni el cursor

out = Image.fromarray(s2.astype(np.uint8), 'P')
out.putpalette(pal + [0] * (768 - len(pal)))
os.makedirs(OUT_DIR, exist_ok=True)
out.save(os.path.join(OUT_DIR, 'title_menu_bg.png'), transparency=0)
print('lang/md/title_menu_bg.png', out.size, 'el logo termina en y =', last)
