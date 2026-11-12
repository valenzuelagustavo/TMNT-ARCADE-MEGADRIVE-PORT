#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_pizza_box.py (12/11) -- la caja de PIZZA unica: res/sprites/pizza.png -> res/sprites/pizza_box.png
=========================================================================================================
pizza.png (hoja de Gustavo) ya viene en la PALETA DE LAS TORTUGAS (la de leo_player, PAL1): franja de colores
arriba (y 0-7) y 4 cuadros sueltos abajo (y 18-62: cerrada, abriendo, abierta, abierta con "ENERGY"). Cada
cuadro se alinea por el borde izquierdo de la caja en x=4 de una celda de 40x48 (contenido en las filas
2..46); la hoja sale de 160x48 con los MISMOS bordes que tenian l21_pizza / sewer / garage / fw / factory, asi
el codigo de cada nivel (posiciones, cajas de recogida) no cambia. Se dibuja con PAL1 en todos los niveles.

Uso (desde la raiz):  python tools/gen_pizza_box.py
"""
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'sprites', 'pizza.png')
OUT = os.path.join(ROOT, 'res', 'sprites', 'pizza_box.png')
TOP = 18            # primera fila de los cuadros (arriba hay la franja de colores)
H = 45              # alto del contenido


def main():
    im = Image.open(SRC)
    a = np.array(im)
    cols = np.nonzero((a[TOP:] != 0).any(0))[0]
    segs, s0, pv = [], cols[0], cols[0]
    for c in cols[1:]:
        if c > pv + 1:
            segs.append((s0, pv)); s0 = c
        pv = c
    segs.append((s0, pv))
    if len(segs) != 4:
        sys.exit('pizza.png: esperaba 4 cuadros, hay %d' % len(segs))
    cells = []
    for a0, a1 in segs:
        cell = np.zeros((48, 40), np.uint8)
        w = a1 - a0 + 1
        cell[2:2 + H, 4:4 + w] = a[TOP:TOP + H, a0:a1 + 1]
        cells.append(cell)
    out = Image.fromarray(np.hstack(cells), 'P')
    out.putpalette(im.getpalette())
    out.save(OUT, transparency=0)
    print('listo: %s' % os.path.relpath(OUT, ROOT))


if __name__ == '__main__':
    main()
