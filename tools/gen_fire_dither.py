#!/usr/bin/env python3
# =============================================================================
# gen_fire_dither.py -- Fuego de primer plano "TRASLUCIDO" por TRAMADO (04/11)
# =============================================================================
# Entrada:  res/sprites/fire_strip_new.png   (64x512 = 8 frames de 64x64; NO se toca)
# Salida:   res/sprites/fire_strip_dither.png (mismo formato y misma paleta PAL2)
#
# El fuego va en BG_A con prioridad alta, delante de todo. Para que se vea a
# traves de el (tortugas, enemigos y fondo) se vuelve TRANSPARENTE (indice 0) una
# parte de los pixeles, en un patron ordenado (Bayer 4x4). Cada color de la
# llama tiene su DENSIDAD: la fraccion de pixeles que se queda. El nucleo claro
# queda macizo y los bordes rojos (los que mas se ven "de humo") se ralean:
#
#       4 5 6 (crema / amarillo)   1.00  macizo
#       7     (naranja)            0.75
#       9     (naranja rojizo)     0.50  = tablero de ajedrez
#       10    (rojo)               0.50
#       11    (rojo oscuro)        0.25
#
# El patron se calcula con las coordenadas DENTRO de la celda de 64x64 (el
# periodo 4 divide a 8 y a 64): empalma entre tiles y entre celdas repetidas.
# Para afinar: tocar DENSITY (o BAYER_PHASE por si se quiere el patron al reves).
#
# El juego elige cual usar con FIRE_DITHER en src/build_config.h (1 = tramado,
# 0 = el fuego macizo de siempre, fire_strip_new.png).
#
# Uso: python3 tools/gen_fire_dither.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPR = os.path.join(ROOT, 'res', 'sprites')
SRC = os.path.join(SPR, 'fire_strip_new.png')
DST = os.path.join(SPR, 'fire_strip_dither.png')
PREVIEW = os.path.join(SPR, 'fire_strip_dither_preview.png')

DENSITY = {4: 1.0, 5: 1.0, 6: 1.0, 7: 0.75, 9: 0.5, 10: 0.5, 11: 0.25}
BAYER_PHASE = (0, 0)
BAYER4 = np.array([[0, 8, 2, 10],
                   [12, 4, 14, 6],
                   [3, 11, 1, 9],
                   [15, 7, 13, 5]])


def main():
    im = Image.open(SRC)
    assert im.mode == 'P' and im.size == (64, 512), im.size
    a = np.array(im)
    assert set(np.unique(a)) <= set(DENSITY) | {0}, np.unique(a)
    H, W = a.shape
    ys, xs = np.mgrid[0:H, 0:W]
    thr = BAYER4[(ys + BAYER_PHASE[0]) % 4, (xs + BAYER_PHASE[1]) % 4]   # 0..15
    out = a.copy()
    for c, d in DENSITY.items():
        keep = thr < int(round(d * 16))
        out[(a == c) & ~keep] = 0
    o = Image.fromarray(out, 'P')
    o.putpalette(im.getpalette())
    o.save(DST, transparency=0)

    # Preview: 8 frames lado a lado, original arriba y tramado abajo, sobre un
    # fondo de cuadros azules (para ver lo que se transparenta); x3.
    pal = np.array(im.getpalette()[:768], np.uint8).reshape(256, 3)
    bg = np.zeros((64, 64, 3), np.uint8)
    bg[:] = (40, 70, 120)
    bg[(np.mgrid[0:64, 0:64].sum(0) // 8) % 2 == 0] = (60, 100, 160)

    def render(arr):
        cols = []
        for f in range(8):
            fr = arr[f * 64:(f + 1) * 64]
            rgb = np.where((fr != 0)[..., None], pal[fr], bg)
            cols.append(rgb)
        return np.hstack(cols)
    pv = np.vstack([render(a), render(out)])
    Image.fromarray(pv).resize((pv.shape[1] * 3, pv.shape[0] * 3), Image.NEAREST).save(PREVIEW)
    kept = (out != 0).sum() / max(1, (a != 0).sum())
    print('pixeles de fuego que quedan: %.0f%% (%d -> %d)' % (100 * kept, (a != 0).sum(), (out != 0).sum()))


if __name__ == '__main__':
    main()
