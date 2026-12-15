#!/usr/bin/env python3
# =============================================================================
# gen_april_l12.py (15/10) -- April atada de la sala del 1-2 en PAL2
# =============================================================================
# Fuente (de Gustavo): res/sprites/APRIL PALETA CHAMAS.png (162x105), April
# con la paleta del fuego y los foot soldiers (morado + naranja), que en el 1-2
# es PAL2. Antes usaba la hoja vieja en PAL1 (tortugas) y salia con colores
# cambiados, porque PAL1 cambia segun la tortuga elegida.
#
# Salida: res/sprites/april_l12.png, 64x72 = 2 frames de 32x72. La figura queda
# en el mismo lugar de la celda que en la hoja vieja (filas 0..63, pies en la
# 63), asi APRIL_FOOT_OFFSET y el balanceo de scenes.c no cambian.
# (15/12) SOMBRA: las filas 64..71 son una fila de tiles mas, para la sombra
# negra tramada (un ajedrez de pixeles, elipse de SHADOW_RX x SHADOW_RY) que
# se dibuja DEBAJO de la figura: solo pisa los pixeles transparentes. Es el
# slot 15 de PAL2, el negro (en el 1-2 PAL2' lo conserva, ver pal_l12.py).
# Va en el generador y no en el arte para que valga con cualquier hoja nueva
# del artista.
#
# Uso: python3 tools/gen_april_l12.py
# =============================================================================
import os
import sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pal_l12

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
SRC = os.path.join(SPR, 'april_paleta_chamas_new.png')   # (10/12) arte nuevo del artista (antes 'APRIL PALETA CHAMAS.png')
DST = os.path.join(SPR, 'april_l12.png')

# (x, y) de la esquina de cada celda de 32x64 en la fuente: la figura queda
# en x 2..30 / 4..29 de la celda y los pies en la fila 63, como antes.
CELLS = [(26, 22), (61, 22)]
CELL_W, CELL_H = 32, 72     # (15/12) 64 de figura + 8 de sombra (una fila de tiles mas)
FIG_H = 64
SHADOW = 15                 # slot del negro en PAL2
SHADOW_RX, SHADOW_RY = 13, 4
SHADOW_CY = 62              # fila del centro de la elipse (los pies terminan en la 63)


def add_shadow(cell):
    """Sombra negra tramada (ajedrez) debajo de la figura de una celda. cell: CELL_H x CELL_W de indices."""
    feet = np.nonzero(cell[FIG_H - 6:FIG_H].any(axis=0))[0]     # columnas con algo en las 6 filas de los pies
    cx = (int(feet.min()) + int(feet.max())) / 2.0
    n = 0
    for y in range(CELL_H):
        for x in range(CELL_W):
            if ((x - cx) / SHADOW_RX) ** 2 + ((y - SHADOW_CY) / SHADOW_RY) ** 2 > 1.0:
                continue
            if (x + y) % 2 == 0 and cell[y, x] == 0:
                cell[y, x] = SHADOW
                n += 1
    return n


def main():
    src = Image.open(SRC)
    # (10/12) paleta del artista -> PAL2 del 1-2 (tools/pal_l12.py)
    a, pal2l12, approx = pal_l12.remap(np.array(src), pal_l12.pal_of(src))
    print("aproximados al pasar a PAL2':", approx)
    out = np.zeros((CELL_H, CELL_W * len(CELLS)), np.uint8)
    for i, (x, y) in enumerate(CELLS):
        out[:FIG_H, i * CELL_W:(i + 1) * CELL_W] = a[y:y + FIG_H, x:x + CELL_W]
    figpx = (out != 0).sum()
    # nada de la fuente puede quedar afuera de las celdas
    # (10/12) las filas 0..7 de la hoja nueva son la muestra de la paleta del artista: no son figura
    assert (a[8:] != 0).sum() == figpx, 'la figura no entra en las celdas'
    assert pal2l12[SHADOW] == (0, 0, 0), 'el slot %d de PAL2 ya no es negro' % SHADOW
    for i in range(len(CELLS)):
        print('sombra frame %d: %d pixeles' % (i, add_shadow(out[:, i * CELL_W:(i + 1) * CELL_W])))
    pal_l12.save(out, pal2l12, DST)
    print('->', os.path.relpath(DST, ROOT))


if __name__ == '__main__':
    main()
