#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================================
# gen_traag_granitor_shadow.py (12/12) -- Traag y Granitor con la sombra negra tramada completa del artista
# =============================================================================
# El artista mando dos hojas con la sombra de los pies en NEGRO con tramado completo (tablero (x+y) par negro / impar
# transparente), como las demas sombras del juego. Los originales quedan en res/sprites/_artista/:
#   traag_boss_new_sombra.png   (1440x911) = "traag_boss new 1.png" (franja de 15 filas de muestras de color arriba + la hoja
#                                9x8 celdas de 160x112). Solo cambian los pixeles de la sombra (los grises, indice 6 -> negro
#                                indice 14 / transparente) y 1 pixel del cuerpo.
#   granitor_boss_sombra.png    (864x864) = granitor_boss.png con una tira de muestras de color en las filas 0-7. La sombra era
#                                el indice 15 (gris); ahora ese indice es NEGRO en la paleta y la mitad de los pixeles es
#                                transparente (tablero).
# Este script arma las hojas del juego:
#   res/sprites/traag_boss.png      = pixeles del artista sin la franja (1440x896) con la paleta que YA tenia traag_boss.png
#                                     (la del artista trae otros naranjas / gris mas claros: no se adopta sin que Gustavo lo diga).
#   res/sprites/granitor_boss.png   = la hoja del artista sin la tira de muestras, con su paleta (indice 15 negro).
#   res/sprites/granitor_flame.png y granitor_boom_gen.png: solo el indice 15 de la paleta a negro (no lo usan en pixeles;
#                                     el codigo carga la paleta de granitor_boss en PAL3 y las tres deben coincidir).
# Es idempotente. (tools/gen_traag_new_palette.py armaria traag_boss.png SIN la sombra: no correrlo.)
# Uso (desde la raiz):  python3 tools/gen_traag_granitor_shadow.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
ART = os.path.join(SPR, '_artista')
STRIP = 15           # filas de muestras de color de la hoja de Traag


def pal(im):
    p = im.getpalette()[:48]
    return p + [0] * (48 - len(p))


def save(a, palette, path):
    out = Image.fromarray(a, 'P')
    out.putpalette(palette + [0] * (768 - len(palette)))
    out.save(path, optimize=False, transparency=0)


def traag():
    src = Image.open(os.path.join(ART, 'traag_boss_new_sombra.png'))
    a = np.array(src)[STRIP:]
    assert a.shape == (896, 1440), a.shape
    cur = Image.open(os.path.join(SPR, 'traag_boss.png'))
    pal_game = pal(cur)
    assert pal_game[3 * 14:3 * 14 + 3] == [0, 0, 0], 'el indice 14 de la paleta del juego tiene que ser negro'
    save(a, pal_game, os.path.join(SPR, 'traag_boss.png'))
    return int((np.array(cur) != a).sum())


def granitor():
    src = Image.open(os.path.join(ART, 'granitor_boss_sombra.png'))
    a = np.array(src)
    assert a.shape == (864, 864), a.shape
    cur = np.array(Image.open(os.path.join(SPR, 'granitor_boss.png')))
    assert not cur[:8].any(), 'las filas 0-7 de la hoja del juego tienen que estar vacias'
    a[:8] = 0                                  # la tira de muestras de color no va al juego
    pl = pal(src)
    assert pl[45:48] == [0, 0, 0], 'el indice 15 de la paleta del artista tiene que ser negro'
    save(a, pl, os.path.join(SPR, 'granitor_boss.png'))
    for f in ('granitor_flame.png', 'granitor_boom_gen.png'):
        p = os.path.join(SPR, f)
        im = Image.open(p)
        b = np.array(im)
        assert not (b == 15).any(), f
        pp = pal(im)
        pp[45:48] = [0, 0, 0]
        save(b, pp, p)
    return int((cur != a).sum())


def main():
    print('traag_boss.png: %d px cambiados (sombra tramada negra)' % traag())
    print('granitor_boss.png: %d px cambiados (sombra tramada, indice 15 negro)' % granitor())


if __name__ == '__main__':
    main()
