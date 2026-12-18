#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_lang_select.py (17/12) -- corta el arte de la pantalla de SELECCION DE IDIOMA (src/lang_select.c).

Fuente (de Gustavo, "TELA IDIOMA verde separado.png", 320x450, indexado de 16 colores, indice 0 = transparente):
  filas   0..223 : el fondo (patron de caparazon verde, 2 colores)
  filas 224..449 : las piezas sueltas sobre transparente: el titulo LANGUAGE, el cuadro con las 3 opciones (bandera + nombre) y el logo.
En pantalla (mockup 320x224) las piezas van con un corrimiento de 230 px hacia arriba: titulo (119,28), cuadro (85,62), logo (119,175).

Salidas (res/images/lang_select/, todas con la paleta del PNG fuente, en el mismo orden de indices):
  ls_bg.png    320x224  el fondo (BG_B)
  ls_ui.png    320x224  titulo + cuadro SIN las 3 opciones (quedan en negro) + logo, sobre transparente (BG_A)
  ls_opt.png   112x72   hoja de sprites: 3 filas (ENGLISH / ESPANOL / PORTUGUES) de un cuadro de 14x3 tiles; cada opcion es un sprite,
                        asi se puede oscurecer / hacer flashear una sola (paleta propia) sin depender de la grilla de 8x8.
Imprime las posiciones en pantalla de los 3 sprites (las constantes LS_OPT_* de lang_select.c).
Uso: python tools/gen_lang_select.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(ROOT, 'res', 'images', 'lang_select')
src = Image.open(os.path.join(D, 'lang_select_src.png'))
assert src.mode == 'P' and src.size == (320, 450), 'el PNG fuente cambio de formato'
pal = src.getpalette()[:48]
a = np.array(src)
SHIFT = 230                  # fila del PNG - fila de pantalla
TOP = 224

def save(arr, name):
    im = Image.fromarray(arr.astype(np.uint8), 'P')
    im.putpalette(pal)
    im.info['transparency'] = 0
    p = os.path.join(D, name)
    im.save(p, transparency=0)
    print('wrote', p, im.size)

# --- fondo ---------------------------------------------------------------------------------
save(a[:TOP].copy(), 'ls_bg.png')

# --- las tres opciones: marco blanco de 18 px de alto; paso de 27 px entre una y otra ----------------
ROWS_Y = (307, 334, 361)     # fila del PNG donde empieza cada marco
BOX_H = 18
PX0, PX1 = 100, 226          # rango de columnas donde buscar los marcos (dentro del cuadro, sin tocar su borde)
BLACK = 1
WHITE = 13
xs = []
for y in ROWS_Y:
    blk = a[y:y + BOX_H, PX0:PX1 + 1]
    cols = np.nonzero((blk == WHITE).any(axis=0))[0] + PX0      # el marco de la opcion es blanco (el borde del cuadro es gris / violeta)
    xs.append((int(cols.min()), int(cols.max())))
x0 = min(x[0] for x in xs); x1 = max(x[1] for x in xs)
assert all(x == (x0, x1) for x in xs), 'las tres opciones no miden lo mismo: %r' % xs
BOX_W = x1 - x0 + 1
FW, FH = 14 * 8, 3 * 8       # cuadro del sprite: 14 x 3 tiles
assert BOX_W <= FW and BOX_H <= FH
PAD_X, PAD_Y = 0, (FH - BOX_H) // 2

ui = np.zeros((TOP, 320), np.uint8)
ui_src = a[TOP:]                       # 226 filas
# se copia todo lo que no es transparente de las piezas, corrido SHIFT
for y in range(TOP, 450):
    sy = y - SHIFT
    if 0 <= sy < TOP:
        row = a[y]
        m = row != 0
        ui[sy][m] = row[m]
# las opciones se borran del cuadro (negro opaco): las pone el sprite
for y in ROWS_Y:
    sy = y - SHIFT
    ui[sy:sy + BOX_H, x0:x1 + 1] = BLACK
save(ui, 'ls_ui.png')

sheet = np.zeros((FH * 3, FW), np.uint8)
print('LS opciones (pantalla):')
for i, y in enumerate(ROWS_Y):
    sheet[i * FH + PAD_Y:i * FH + PAD_Y + BOX_H, PAD_X:PAD_X + BOX_W] = a[y:y + BOX_H, x0:x1 + 1]
    print('  opcion %d: sprite en x=%d y=%d  (marco %dx%d en x=%d y=%d)' % (i, x0 - PAD_X, y - SHIFT - PAD_Y, BOX_W, BOX_H, x0, y - SHIFT))
save(sheet, 'ls_opt.png')
