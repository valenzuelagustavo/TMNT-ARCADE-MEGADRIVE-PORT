# -*- coding: utf-8 -*-
# =============================================================================
# gen_krang_art.py (10/12) -- KRANG con la hoja nueva del artista (15 colores)
# =============================================================================
# Entrada: res/sprites/krang_boss_art.png -- la hoja del artista ("krang_boss_15 CORES.png", con su paleta, la de
#   krang.act). Es la MISMA grilla de krang_boss_gen.png (8x8 celdas de 144x144, pies en la fila 144, filas =
#   KRANG_ANIM_* de krang.h) repintada con una paleta nueva, y trae ademas, sueltos en celdas vacias, el puno cohete
#   con sus 4 llamas (a la derecha de la fila 4) y las 5 cabezas que escapan con su sombra (fila 5, columnas 5-6).
#
# Salidas (las compila final_bosses.res, todas en la paleta nueva, PAL2):
#   krang_boss_gen.png  la hoja sin las piezas sueltas.
#   krang_fist_gen.png  320x24: 5 cuadros de 64x24 = el puno + la llama N, en las MISMAS posiciones que tenia la
#                       hoja vieja (el puno sube y baja un pixel y la llama queda detras).
#   krang_head_gen.png  160x64: fila 0 las 5 cabezas (32x32), fila 1 la sombra, en las mismas posiciones de antes.
#
# Despues hay que correr (toman la paleta de estas hojas): tools/gen_krang_fx.py (laser y explosion),
# tools/gen_krang_zap.py (chispazo) y tools/gen_krang_flame.py (el fueguito bajo la cabeza).
# OJO: tools/gen_final_bosses.py ya NO arma a Krang (pisaria esto con el arte viejo de krang_boss.png).
#
# Uso: python3 tools/gen_krang_art.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPR = os.path.join(ROOT, 'res', 'sprites')
C = 144

# Puno: (x0, y0, x1, y1) en la hoja del artista, y la llama N es la franja (y0, y1) de x 553..600 (recortada a lo que
# tiene pixeles). Cuadro k: llama k-1 (k >= 1) en LLAMA_AT[k-1] y el puno encima en (34, PUNO_Y[k]).
PUNO = (584, 628, 614, 639)
LLAMAS = ((640, 656), (656, 682), (682, 705), (705, 722))
LLAMA_X = (553, 600)
PUNO_Y = (6, 5, 7, 7, 7)
LLAMA_AT = ((29, 5), (26, 0), (5, 3), (4, 5))

# Cabezas en el orden de la hoja (de izquierda a derecha y de arriba abajo) y donde van en su celda de 32x32.
CABEZAS = (((840, 743, 872, 766), (0, 4)), ((874, 738, 905, 766), (0, 2)), ((840, 768, 871, 796), (0, 2)),
           ((874, 773, 903, 796), (1, 4)), ((840, 798, 871, 826), (0, 2)))
SOMBRA = ((878, 813, 898, 821), (6, 12))

# Lo que hay que BORRAR de la hoja (las piezas sueltas): (fila, columna, x0 local) -> desde x0 hasta el borde.
BORRAR = ((4, 3, 120), (4, 4, 0), (5, 5, 0), (5, 6, 0))


def trim(a):
    ys, xs = np.nonzero(a)
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def paste(dst, src, x, y):
    h, w = src.shape
    reg = dst[y:y + h, x:x + w]
    assert reg.shape == src.shape, (x, y, src.shape)
    reg[src != 0] = src[src != 0]


def save(a, pal, name):
    im = Image.fromarray(a.astype(np.uint8), 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(os.path.join(SPR, name), transparency=0)
    print('%-20s %dx%d  indices %s' % (name, a.shape[1], a.shape[0], sorted(set(a.flatten().tolist()) - {0})))


def main():
    im = Image.open(os.path.join(SPR, 'krang_boss_art.png'))
    assert im.mode == 'P' and im.size == (8 * C, 8 * C), (im.mode, im.size)
    pal = im.getpalette()[:48]
    a = np.array(im)

    # --- puno cohete ---
    x0, y0, x1, y1 = PUNO
    puno = a[y0:y1, x0:x1]
    fist = np.zeros((24, 64 * 5), np.uint8)
    for k in range(5):
        if k:
            ly0, ly1 = LLAMAS[k - 1]
            paste(fist, trim(a[ly0:ly1, LLAMA_X[0]:LLAMA_X[1]]), 64 * k + LLAMA_AT[k - 1][0], LLAMA_AT[k - 1][1])
        paste(fist, puno, 64 * k + 34, PUNO_Y[k])
    save(fist, pal, 'krang_fist_gen.png')

    # --- cabeza y sombra ---
    head = np.zeros((64, 32 * 5), np.uint8)
    for k, ((x0, y0, x1, y1), (dx, dy)) in enumerate(CABEZAS):
        paste(head, a[y0:y1, x0:x1], 32 * k + dx, dy)
    (x0, y0, x1, y1), (dx, dy) = SOMBRA
    paste(head, a[y0:y1, x0:x1], dx, 32 + dy)
    save(head, pal, 'krang_head_gen.png')

    # --- la hoja, sin las piezas sueltas ---
    body = a.copy()
    for r, c, lx in BORRAR:
        body[r * C:(r + 1) * C, c * C + lx:(c + 1) * C] = 0
    save(body, pal, 'krang_boss_gen.png')


if __name__ == '__main__':
    main()
