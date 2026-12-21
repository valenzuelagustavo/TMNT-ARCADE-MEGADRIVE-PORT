#!/usr/bin/env python3
# =============================================================================
# gen_april_l12.py -- April atada de la sala del 1-2, en PAL0 (la paleta de la sala)
# =============================================================================
# (15/12) ARTE NUEVO del artista: res/sprites/april_sala_15cores.png (122x84, indexado). Esta pintada con LA MISMA paleta de
# 15 colores que la sala (res/images/lvl_1_scene/sala_april_nuevo_15cores.png): los indices de la hoja SON los de PAL0 del 1-2
# (la tira de muestras de las filas 0..7 lo muestra), asi que April se dibuja con la paleta del fondo (PAL0) y no pasa por la
# PAL2 de los foot soldiers (antes habia que aproximarle colores y tocar dos slots de PAL2, ver pal_l12.py). Para eso el
# artista saco el celeste de la paleta (ahora es el color de fondo, PAL0[0], ver gen_nivel1_2_artista.py) y puso sus dos
# tonos de piel. La hoja ya trae SU sombra tramada (pixeles de ajedrez en el indice 9, el gris mas oscuro: PAL0 no tiene
# negro), asi que no se dibuja ninguna otra.
#
# Salida: res/sprites/april_l12.png, 80x72 = 2 frames de 40x72 (5x9 tiles). En cada frame los PIES (el borde de abajo de las
# botas, sin contar la sombra) quedan en la fila 63 y su centro en la columna 16, que es donde estaban en la hoja anterior
# (32x64): asi APRIL_FOOT_OFFSET y el balanceo de scenes.c no cambian. Lo que sobra por abajo (filas 64..71) es la sombra.
# La paleta de la salida es la de bg_nivel1_2.png (la de PAL0).
#
# Uso: python3 tools/gen_april_l12.py   (despues de tools/gen_nivel1_2_artista.py: toma la paleta del fondo ya generado)
# =============================================================================
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
SRC = os.path.join(SPR, 'april_sala_15cores.png')
BG = os.path.join(ROOT, 'res', 'images', 'lvl_1_scene', 'bg_nivel1_2.png')
DST = os.path.join(SPR, 'april_l12.png')

HEADER_ROWS = 8             # tira de muestras de la paleta: no es figura
SHADOW = 9                  # indice de la sombra tramada (gris oscuro)
CELL_W, CELL_H = 40, 72
FEET_ROW, FEET_COL = 63, 16


def runs(mask):
    out, start = [], None
    for i, v in enumerate(mask):
        if v and start is None:
            start = i
        if not v and start is not None:
            out.append((start, i - 1))
            start = None
    if start is not None:
        out.append((start, len(mask) - 1))
    return out


def main():
    src = Image.open(SRC)
    assert src.mode == 'P'
    a = np.array(src).astype(np.uint8)
    bg = Image.open(BG)
    assert src.getpalette()[3:48] == bg.getpalette()[3:48], 'la paleta de April no es la del fondo'
    a[:HEADER_ROWS] = 0
    frames = runs(a.any(axis=0))
    assert len(frames) == 2, 'se esperaban 2 frames, hay %d' % len(frames)
    out = np.zeros((CELL_H, CELL_W * 2), np.uint8)
    for i, (x0, x1) in enumerate(frames):
        f = a[:, x0:x1 + 1]
        body = (f != 0) & (f != SHADOW)
        ys = np.nonzero(body.any(axis=1))[0]
        bot = int(ys.max())                          # borde de abajo de las botas
        feet = np.nonzero(body[max(0, bot - 9):bot + 1].any(axis=0))[0]
        cx = (int(feet.min()) + int(feet.max())) / 2.0
        dy = FEET_ROW - bot
        dx = int(round(FEET_COL - cx))
        n = 0
        for y, x in zip(*np.nonzero(f)):
            ty, tx = y + dy, x + dx
            assert 0 <= ty < CELL_H and 0 <= tx < CELL_W, 'frame %d no entra en la celda (%d,%d)' % (i, tx, ty)
            out[ty, i * CELL_W + tx] = f[y, x]
            n += 1
        print('frame %d: x %d..%d, pies fila %d centro %.1f -> %d pixeles, desplazado (%d,%d)' % (i, x0, x1, bot, cx, n, dx, dy))
    im = Image.fromarray(out, 'P')
    im.putpalette(bg.getpalette())
    im.save(DST, transparency=0)
    print('->', os.path.relpath(DST, ROOT))


if __name__ == '__main__':
    main()
