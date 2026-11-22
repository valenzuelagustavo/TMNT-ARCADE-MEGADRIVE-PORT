#!/usr/bin/env python3
"""Patinetas del 6-1: llamita trasera que titila (2 cuadros) y la de los foots espejada (mira a la derecha).
Salida: hoja de 2 cuadros (128x24) por patineta, indexada, con la paleta de la patineta original.
Uso: gen_board_flame.py <dir con sk_board_*.png originales> <dir de salida>"""
import sys
from PIL import Image

src, out = sys.argv[1], sys.argv[2]
# indices de la paleta PAL1 (ver paleta de las patinetas): 6 dorado oscuro, 7 amarillo, 13 blanco
B, C, G = 7, 13, 6
# llama A (grande, ancha) y B (angosta, alta); x = columna, y = fila (0 = fila 5 del sprite)
FLAME_A = [
    ".bbbb",
    "bccbb",
    "ccccb",
    "cccbg",
    "cccg.",
    "bccg.",
    "bbbg.",
    ".bg..",
]
FLAME_B = [
    "..bb.",
    ".bcbb",
    "bcccb",
    "bcccg",
    "bcccg",
    ".bcg.",
    ".bbg.",
    "..bg.",
]
FLAME_X, FLAME_Y = 0, 5
MAP = {'b': B, 'c': C, 'g': G}

def paint(im, grid):
    px = im.load()
    for y, row in enumerate(grid):
        for x, ch in enumerate(row):
            if ch in MAP:
                px[FLAME_X + x, FLAME_Y + y] = MAP[ch]

def build(name, flip):
    im = Image.open(f'{src}/{name}.png')
    assert im.mode == 'P' and im.size == (64, 24)
    if flip:
        im = im.transpose(Image.FLIP_LEFT_RIGHT)
    sheet = Image.new('P', (128, 24), 0)
    sheet.putpalette(im.getpalette())
    sheet.info['transparency'] = 0
    for k, grid in enumerate((FLAME_A, FLAME_B)):
        f = im.copy()
        paint(f, grid)
        sheet.paste(f, (64 * k, 0))
    sheet.save(f'{out}/{name}.png', transparency=0)

build('sk_board_turtle', False)
build('sk_board_foot', True)
