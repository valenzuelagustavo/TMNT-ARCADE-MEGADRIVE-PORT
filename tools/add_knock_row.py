#!/usr/bin/env python3
# (13/11) Agrega a las hojas del foot soldier BLANCO (arcade y mega), del CUCHILLO (arcade y mega) y
# AMARILLO una fila nueva al final con UN cuadro: el soldier tirado SIN la chispa/explosion. Lo usa el
# derribo de la patada voladora (enemy.c, enemyKnockdown/knockStep). En esas hojas el cuadro 0 de la
# fila de muerte trae una chispa de explosion encima y el 1 un flash grande, asi que no servian para
# mostrar a un soldier tirado que NO muere (el morado y el naranja si traen su cuadro "tirado" limpio).
#
# El cuadro se arma del cuadro 0 de la fila de muerte: se detecta el disco de la chispa (colores que no
# estan en el cuerpo) y se rellena con el cuerpo vecino. Es idempotente: si la hoja ya tiene la fila, no hace nada.
# OJO: si se vuelve a correr un generador de hojas (gen_foot_white*.py, gen_foot_knife.py, etc.), hay que
# volver a correr este script despues (si no, falta la fila y enemy.c cae al cuadro de la explosion).
#   python3 tools/add_knock_row.py
import math, statistics, os
from PIL import Image

SHEETS = [  # archivo, ancho de celda, alto de celda, filas originales, fila de muerte
    ('res/sprites/foot_soldier_white_mega.png', 152, 96, 15, 9),
    ('res/sprites/foot_soldier_white_gen.png',  152, 96, 15, 9),
    ('res/sprites/foot_soldier_knife_mega.png',  96, 104, 13, 7),
    ('res/sprites/foot_soldier_knife_gen.png',   96, 104, 13, 7),
    ('res/sprites/Foot_Soldier_Yellow_boomerang.png', 96, 104, 18, 5),
]

def clean_frame(im, w, h, row):
    px = im.load()
    f0 = [[px[x, row*h+y] for x in range(w)] for y in range(h)]
    f2 = [[px[2*w+x, row*h+y] for x in range(w)] for y in range(h)]
    ring = [(x, y) for y in range(h) for x in range(w) if f0[y][x] == 0 and f2[y][x] != 0]
    xs = [x for x, y in ring]; ys = [y for x, y in ring]
    cx = (min(xs)+max(xs))/2; cy = (min(ys)+max(ys))/2; Ro = (max(xs)-min(xs))/2 + 0.5
    d = lambda x, y, a, b: math.hypot(x-a, y-b)
    B = set(f2[y][x] for y in range(h) for x in range(w) if d(x, y, cx, cy) > Ro+3) - {0}
    sp = [(x, y) for y in range(h) for x in range(w) if f0[y][x] != 0 and f0[y][x] not in B]
    sx = statistics.median(x for x, y in sp); sy = statistics.median(y for x, y in sp)
    ds = sorted(d(x, y, sx, sy) for x, y in sp)
    r = ds[int(len(ds)*0.9)] + 3.4
    out = [row_[:] for row_ in f0]
    pend = [(x, y) for y in range(h) for x in range(w) if d(x, y, sx, sy) <= r and f0[y][x] != 0]
    ps = set(pend)
    for (x, y) in pend:
        best = None
        for rr in range(1, 12):
            cand = []
            for yy in range(y-rr, y+rr+1):
                for xx in range(x-rr, x+rr+1):
                    if 0 <= xx < w and 0 <= yy < h and (xx, yy) not in ps and d(xx, yy, sx, sy) > r and f0[yy][xx] != 0:
                        cand.append((abs(xx-x)+abs(yy-y)+(2 if yy > y else 0), f0[yy][xx]))
            if cand:
                cand.sort(); best = cand[0][1]; break
        out[y][x] = best if best is not None else f0[y][x]
    return out

for path, w, h, rows, drow in SHEETS:
    im = Image.open(path)
    if im.size[1] != rows*h:
        print(path, 'ya tiene la fila (alto %d), nada que hacer' % im.size[1]); continue
    fr = clean_frame(im, w, h, drow)
    new = Image.new('P', (im.size[0], im.size[1]+h), 0)
    new.putpalette(im.getpalette())
    new.paste(im, (0, 0))
    npx = new.load()
    for y in range(h):
        for x in range(w):
            npx[x, rows*h+y] = fr[y][x]
    new.save(path)
    print(path, '-> fila %d agregada, alto %d' % (rows, new.size[1]))
