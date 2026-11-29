#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_cut_techno_turtles.py (29/11) - espaldas de Mike, Don y Raph para la cutscene previa al Technodrome.
================================================================================
Solo teniamos a Leo (cut_techno_leo.png, 48x40, del cuadro 04 del rip del arcade). Las otras tres NO tienen rip de
esta escena, asi que se derivan de Leo (mismo cuerpo, mismos 16 colores de PAL2):
  1. se borran las katanas (los pixeles blancos/grises a la izquierda de la cara);
  2. las bandanas / munequeras (indices 9 azul y 11 violeta oscuro de Leo) pasan a los indices reservados de cada
     una en la paleta compartida: Mike 15 (naranja) + 6; Don 12 (violeta) + 11; Raph 14 (rojo) + 4 (rojo oscuro: el
     codigo pone ese color, ver cut_scenes.c);
  3. se dibuja el arma de cada una en la mano (una sola: de espaldas la otra no se ve): Mike nunchaku, Don bo,
     Raph sai. Cada arma entra en los mismos 2 tiles extra, para no pasar de ~20 tiles por tortuga (la VRAM de la
     escena es justisima, ver showCutTechnodrome).
Son dibujos provisorios hechos a mano sobre el cuerpo de Leo: si hay rips de estas poses, reemplazan estos PNG.
Uso (desde la raiz del proyecto):  python tools/gen_cut_techno_turtles.py
"""
from PIL import Image
import numpy as np

D = 'res/images/lvl_8_techno/'
leo = Image.open(D + 'cut_techno_leo.png')
assert leo.mode == 'P' and leo.size == (48, 40)
base = np.array(leo)
pal = list(leo.getpalette())[:48]
pal[4 * 3:4 * 3 + 3] = [72, 0, 0]          # indice 4: rojo oscuro (sombra de las munequeras de Raph)
pal = pal + [0] * (768 - len(pal))


def no_swords(a):
    b = a.copy()
    for y in range(40):
        for x in range(48):
            if b[y, x] in (10, 13) and ((x <= 22 and y >= 7) or (x <= 26 and y >= 15)):
                b[y, x] = 0
    return b


def put(a, pts, c):
    for x, y in pts:
        a[y, x] = c


def recolor(a, m):
    b = a.copy()
    for src, dst in m.items():
        b[a == src] = dst
    return b


def sai(a):
    # una sai vertical en la mano (x 19-20), con la guarda curva a la izquierda
    for y in range(13, 30):
        a[y, 19] = 13
        a[y, 20] = 10
    a[12, 19] = 13
    put(a, [(16, 21), (16, 22), (16, 23), (17, 24), (18, 24), (17, 23)], 10)
    put(a, [(19, 30), (20, 30), (19, 31), (20, 31)], 10)
    return a


def bo(a):
    # el baston de Don: vertical, de y=9 a y=31, marron con reflejo amarillo
    for y in range(9, 32):
        a[y, 19] = 6
        a[y, 20] = 3
    for y in range(11, 31, 5):
        a[y, 19] = 7
    put(a, [(19, 9), (20, 9)], 10)
    put(a, [(19, 31), (20, 31)], 10)
    return a


def nunchaku(a):
    # mango en la mano (y 22-30), cadena en zigzag y el otro mango arriba, ladeado
    for y in range(22, 31):
        a[y, 19] = 7
        a[y, 20] = 6
    put(a, [(19, 21), (18, 20), (19, 19), (18, 18)], 10)
    for y in range(10, 18):
        a[y, 17] = 7
        a[y, 18] = 6
    return a


out = {
    'mike': nunchaku(recolor(no_swords(base), {9: 15, 11: 6})),
    'don': bo(recolor(no_swords(base), {9: 12})),
    'raph': sai(recolor(no_swords(base), {9: 14, 11: 4})),
}
for name, a in out.items():
    im = Image.fromarray(a, 'P')
    im.putpalette(pal)
    im.save(D + 'cut_techno_%s.png' % name)
    nz = sum(1 for ty in range(0, 40, 8) for tx in range(0, 48, 8) if a[ty:ty + 8, tx:tx + 8].any())
    print(name, 'tiles no vacios:', nz)
