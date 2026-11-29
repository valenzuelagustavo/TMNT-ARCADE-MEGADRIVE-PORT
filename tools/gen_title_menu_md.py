#!/usr/bin/env python3
"""Genera res/images/lang/md/title_menu_bg.png (320x224) para las ROM en espanol y portugues (29/11).

Es el fondo del menu de cantidad de jugadores (res/menus.res: title_menu_bg) con el logo "TURTLES MD" en vez de
"TURTLES GENESIS". Parte del title_menu_bg.png de siempre (res/images/intro_tmnt/genesis/, que arma
tools/gen_title_screens.py) y le cambia la parte de arriba (filas 0..146: banner + logo) por
"TELA START _MD FINAL-sheet.png" (320x147, mismos indices de paleta que el original: se verifica). Lo de abajo
(el hueco del menu y el logo de Konami con "(C) KONAMI 1989") queda tal cual.

Uso: python tools/gen_title_menu_md.py
"""
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, '..', 'res', 'images')
BASE = os.path.join(IMG, 'intro_tmnt', 'genesis', 'title_menu_bg.png')
SHEET = os.path.join(IMG, 'mode_select', 'TELA START _MD FINAL-sheet.png')
OUT_DIR = os.path.join(IMG, 'lang', 'md')

base_im = Image.open(BASE)
sheet_im = Image.open(SHEET)
base = np.array(base_im)
sheet = np.array(sheet_im)
assert base.shape == (224, 320) and sheet.shape[1] == 320, (base.shape, sheet.shape)
H = sheet.shape[0]                       # 147

# El logo MD tiene que usar los mismos colores que el arte original (misma paleta: la comparte con el cursor)
bp, sp = base_im.getpalette(), sheet_im.getpalette()
for i in sorted(set(sheet.flatten().tolist())):
    if i == 0:
        continue                         # el 0 es transparente (el celeste del fondo)
    assert bp[i * 3:i * 3 + 3] == sp[i * 3:i * 3 + 3], 'el indice %d tiene otro color en la hoja' % i

# Las filas que se reemplazan no pueden traer nada que se pierda: en el original, bajo la fila H solo esta lo de Konami
assert not base[H:198].any(), 'hay pixeles del original entre la fila %d y la 198' % H
out = base.copy()
out[:H] = sheet
im = Image.fromarray(out, 'P')
im.putpalette(bp)
os.makedirs(OUT_DIR, exist_ok=True)
im.save(os.path.join(OUT_DIR, 'title_menu_bg.png'), transparency=0)
print('lang/md/title_menu_bg.png', im.size, 'logo: filas 0..%d del sheet' % (H - 1))
