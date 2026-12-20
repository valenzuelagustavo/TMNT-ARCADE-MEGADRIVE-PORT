# -*- coding: utf-8 -*-
"""
fix_taladro_interior.py (20/12) -- el interior de la capsula del taladro del 1-2 (lo que se ve al abrirse la puerta: arco rojo
granate, color 8 = (4,0,0)) pasa al gris casi negro del interior de la biblioteca de la sala (color 9 = (1,1,1), el mismo de
bg_nivel1_2.png). Solo fila 1, cuadros 1..5 (puerta hundiendose / abierta), y solo dentro de la caja del arco.
(20/12) Tambien los BORDES DEL COSTADO (las tiras granate izquierda y derecha de la capsula, y=EDGE_Y0..EDGE_Y1) pasan al gris
oscuro, en la fila 1 cuadros 0..5 y en la fila 0 cuadro 8 (la capsula cerrada). El granate del escombro de la base y del aro de
arriba (color 8) no se toca.
Uso: python3 tools/fix_taladro_interior.py [ENTRADA.png [SALIDA.png]]   (por defecto res/sprites/taladro_capsula_v2.png en el lugar)
Es idempotente. Lo llama tools/gen_nivel1_2_artista.py despues de armar la hoja.
"""
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
DEF = os.path.join(ROOT, 'res', 'sprites', 'taladro_capsula_v2.png')
W, H = 96, 120
RED, DARK = 8, 9
BOX = (15, 22, 52, 102)           # x0, y0, x1, y1 (x1/y1 excluidos) dentro de la celda: el hueco del arco
FRAMES = range(1, 6)              # fila 1: cerrada=0, puerta hundiendose 1..4, abierta 5
EDGE_Y0, EDGE_Y1 = 11, 100        # (20/12) alto de las tiras de los costados (sin el aro de arriba ni el escombro de la base)
EDGE_CELLS = [(1, f) for f in range(0, 6)] + [(0, 8)]   # (fila, cuadro)


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else DEF
    dst = sys.argv[2] if len(sys.argv) > 2 else src
    im = Image.open(src)
    a = np.array(im)
    p = im.getpalette()
    q9 = lambda i: tuple(int(v) >> 5 for v in p[i * 3:i * 3 + 3])
    if q9(RED) != (4, 0, 0) or q9(DARK) != (1, 1, 1):
        print('paleta distinta a la de la sala: no se toca'); return
    n = 0
    x0, y0, x1, y1 = BOX
    for f in FRAMES:
        cell = a[H + y0:H + y1, f * W + x0:f * W + x1]      # vista
        m = cell == RED
        n += int(m.sum())
        cell[m] = DARK
    ne = 0
    for r, f in EDGE_CELLS:
        cell = a[r * H + EDGE_Y0:r * H + EDGE_Y1, f * W:(f + 1) * W]
        m = cell == RED
        m[:, x0:x1] = False                 # el interior del arco ya se hizo arriba (y en los cuadros 0 y 8 no hay)
        ne += int(m.sum())
        cell[m] = DARK
        top = a[r * H:r * H + EDGE_Y0, f * W:(f + 1) * W]          # tramo de las tiras que sube hasta el aro (solo los costados)
        m = top == RED
        m[:, 16:66] = False                                           # las rayas del aro quedan
        ne += int(m.sum())
        top[m] = DARK
    print('bordes del costado: %d pixeles granate -> gris oscuro' % ne)
    out = Image.fromarray(a, 'P')
    out.putpalette(p)
    out.save(dst, transparency=0)
    print('interior de la capsula: %d pixeles granate -> gris oscuro' % n)


if __name__ == '__main__':
    main()
