#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_cut_techno_turtles.py (13/12) - las tortugas saltando hacia el Technodrome (SCENE_CUT_TECHNODROME)
=====================================================================================================
Fuente (arte del artista): res/images/lvl_8_techno/1600_1604/TURTLE TECHNODROME.png
  Cuatro tortugas, 6 cuadros cada una: 0 = parada con el arma (con sombra), 1 = impulso (piernas
  estiradas), 2..5 = en el aire alejandose y achicandose (de espaldas). Todas comparten UNA paleta de
  16 colores (indice 0 transparente) = la del PNG.
Salidas (res/images/lvl_8_techno/): cut_tt_leo.png, cut_tt_mike.png, cut_tt_don.png, cut_tt_raph.png
  Tira de 6 cuadros de CELL_W x CELL_H. Cada cuadro se acomoda con el CENTRO DEL CAPARAZON (el
  componente conexo mas grande del color del caparazon) en (REF_X, REF_Y) de la celda: asi no hay saltos
  entre cuadros y el espejado (SPR_setHFlip) no mueve el cuerpo.
Orden de los ficheros = playerChar(): 0 Leo, 1 Mike, 2 Don, 3 Raph.
Uso (desde la raiz del proyecto):  python tools/gen_cut_techno_turtles.py
"""
import sys
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SRC = 'res/images/lvl_8_techno/1600_1604/TURTLE TECHNODROME.png'
DST = 'res/images/lvl_8_techno/'
SHELL = 6                     # indice (174,119,0): caparazon (y las armas de madera)
# (x0, x1, y0, y1) por cuadro, inclusive. Las dos de la derecha (Leo, Mike) vienen del mas chico al mas grande.
SHEETS = {
    'don':  [(5, 39, 21, 65), (42, 75, 20, 67), (17, 39, 72, 103), (50, 68, 76, 100), (75, 88, 79, 96), (95, 104, 81, 93)],
    'leo':  [(142, 177, 20, 64), (186, 220, 20, 67), (193, 215, 76, 107), (164, 182, 80, 104), (144, 157, 83, 100), (128, 137, 85, 97)],
    'raph': [(15, 46, 116, 160), (53, 84, 115, 162), (12, 34, 173, 204), (45, 63, 177, 201), (70, 83, 180, 197), (88, 97, 182, 194)],
    'mike': [(137, 169, 115, 159), (179, 211, 115, 162), (193, 215, 173, 204), (164, 182, 177, 201), (144, 157, 180, 197), (128, 137, 182, 194)],
}
CELL_W, CELL_H = 56, 56       # multiplos de 8 (se verifica abajo que todo entra)
REF_X, REF_Y = 28, 20         # donde cae el centro del caparazon dentro de la celda (el cuerpo sobresale mas hacia abajo)


def shell_center(sub):
    m = (sub == SHELL)
    lab, n = ndi.label(m)
    sizes = ndi.sum(m, lab, range(1, n + 1))
    big = 1 + int(np.argmax(sizes))
    ys, xs = np.nonzero(lab == big)
    return xs.mean(), ys.mean()


def main():
    im = Image.open(SRC)
    assert im.mode == 'P'
    a = np.array(im)
    pal = im.getpalette()[:48]
    # el cuadro de Leo y Mike mira a la IZQUIERDA y el de Don y Raph a la DERECHA (se espeja en el juego)
    for name, rects in SHEETS.items():
        out = np.zeros((CELL_H, CELL_W * len(rects)), dtype=np.uint8)
        for k, (x0, x1, y0, y1) in enumerate(rects):
            sub = a[y0:y1 + 1, x0:x1 + 1]
            cx, cy = shell_center(sub)
            ox = int(round(REF_X - cx)) + k * CELL_W      # donde cae la esquina sup. izq. del recorte
            oy = int(round(REF_Y - cy))
            h, w = sub.shape
            xl = ox - k * CELL_W
            assert xl >= 0 and xl + w <= CELL_W and oy >= 0 and oy + h <= CELL_H, (name, k, xl, oy, w, h)
            out[oy:oy + h, ox:ox + w] = sub
        o = Image.fromarray(out, 'P')
        o.putpalette(pal + [0] * (768 - 48))
        o.save(DST + 'cut_tt_%s.png' % name)
        print(name, o.size)


if __name__ == '__main__':
    main()
