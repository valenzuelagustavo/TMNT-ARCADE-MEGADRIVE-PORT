# -*- coding: utf-8 -*-
"""
gen_traag_arcade.py (08/11) -- Traag con los cuadros del arcade
================================================================
Arma res/sprites/traag_boss.png y traag_missil.png desde las tiras que saca
tools/rip_arcade.py de la ROM (res/images/rip_arcade/traag/, ver alli el json),
pasadas a la paleta de 16 colores de la hoja anterior de Traag (la de Ray
Project: el arte del arcade es del mismo color; se busca el mas cercano).
El arcade mira a la IZQUIERDA: se espeja para que la hoja mire a la DERECHA
(como antes: traag.c espeja con dir < 0).

  traag_boss   celdas de CELL_W x CELL_H, pies en (CELL_W/2, FOOT_Y). Filas:
     0 parado (a00, 1)        4 dispara el misil (a04, 9)
     1 agachado (a01, 1)      5 golpe (a05, 4: las 5 variantes del arcade a05/08/09/10/11
     2 camina (a02, 6)          son los mismos 4 cuadros con otros tiempos: los pone traag.c)
     3 burla (a03, 3)         6 golpeado (a06, 1: el destello amarillo)
                              7 derrotado (a07, 2: amarillo, el montoncito)
  traag_missil 80x16: el misil (missile00, 2 cuadros), mira a la derecha.

Uso:  python3 tools/rip_arcade.py res/images/rip_arcade/traag traag 8 -1 a=0x0153D8:12 missile=0x015692:2 rocket=0x01525C
      python3 tools/gen_traag_arcade.py
"""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RIP = ROOT / 'res/images/rip_arcade/traag'
OUT = ROOT / 'res/sprites'
PAL_FROM = OUT / 'traag_boss.png'
CELL_W, CELL_H, FOOT_Y = 160, 112, 96
ROWS = [('a00', [0]), ('a01', [0]), ('a02', [0, 1, 2, 3, 4, 5]), ('a03', [0, 1, 2]),
        ('a04', list(range(9))), ('a05', [0, 1, 2, 3]), ('a06', [0]), ('a07', [0, 1])]


def palette():
    src = Image.open(PAL_FROM)
    p = src.getpalette()[:48]
    return p, [tuple(p[i:i + 3]) for i in range(0, 48, 3)]


def to_index(img, cols):
    out = Image.new('P', img.size, 0)
    px, op = img.load(), out.load()
    memo = {}
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if a < 128:
                continue
            k = (r, g, b)
            if k not in memo:
                memo[k] = 1 + min(range(15), key=lambda i: (cols[i + 1][0] - r) ** 2 * 3 +
                                  (cols[i + 1][1] - g) ** 2 * 4 + (cols[i + 1][2] - b) ** 2 * 2)
            op[x, y] = memo[k]
    return out


def frame(info, name, i):
    v = info[name]
    strip = Image.open(RIP / f'traag_{name}.png').convert('RGBA')
    c = strip.crop((i * v['cell_w'], 0, (i + 1) * v['cell_w'], v['cell_h']))
    return c, v['feet_x'], v['feet_y']


def main():
    raise SystemExit('OBSOLETO (12/11): Traag usa la paleta nueva de Gustavo (tools/gen_traag_new_palette.py); este script pisaria res/sprites/traag_boss.png con la hoja vieja.')


def _main_viejo():
    info = json.load(open(RIP / 'traag_anims.json'))
    praw, cols = palette()
    sheet = Image.new('RGBA', (CELL_W * 9, CELL_H * len(ROWS)), (0, 0, 0, 0))
    for r, (name, frames) in enumerate(ROWS):
        for f, i in enumerate(frames):
            c, fx, fy = frame(info, name, i)
            c = c.transpose(Image.FLIP_LEFT_RIGHT)
            fx = c.width - fx
            x = f * CELL_W + CELL_W // 2 - fx
            y = r * CELL_H + FOOT_Y - fy
            assert x >= f * CELL_W and x + c.width <= (f + 1) * CELL_W, (name, i)
            assert y >= r * CELL_H and y + c.height <= (r + 1) * CELL_H, (name, i)
            sheet.alpha_composite(c, (x, y))
    out = to_index(sheet, cols)
    out.putpalette(praw + [0] * (768 - len(praw)))
    out.save(OUT / 'traag_boss.png', transparency=0)
    print('traag_boss.png', out.size)
    m = Image.new('RGBA', (80 * 2, 16), (0, 0, 0, 0))
    for i in range(2):
        c, fx, fy = frame(info, 'missile00', i)
        c = c.transpose(Image.FLIP_LEFT_RIGHT)
        m.alpha_composite(c, (i * 80 + (80 - c.width) // 2, (16 - c.height) // 2))
    mo = to_index(m, cols)
    mo.putpalette(praw + [0] * (768 - len(praw)))
    mo.save(OUT / 'traag_missil.png', transparency=0)
    print('traag_missil.png', mo.size)


if __name__ == '__main__':
    main()
