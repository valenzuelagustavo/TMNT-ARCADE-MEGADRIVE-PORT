#!/usr/bin/env python3
"""Retratos del CONTINUE / seleccion de tortuga (32x32 por tortuga) a partir del arte nuevo.

Entrada : res/images/hud/retratos_continue_artista.png (217x77, paleta de las tortugas; la franja de
          arriba son muestras de color; abajo 4 retratos con marco blanco: Mike, Leo, Don, Raph).
Salida  : res/images/hud/frames_hud.png (32x128), filas en orden de PERSONAJE: 0 Leo, 1 Mike, 2 Don, 3 Raph.
Cada retrato mide 31x32 (el de Raph esta 1 fila mas abajo en el original): va pegado a la izquierda de su
celda de 32x32 y la columna 31 queda transparente (indice 0). Misma paleta que el frames_hud.png anterior.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'res/images/hud/retratos_continue_artista.png'
DST = ROOT / 'res/images/hud/frames_hud.png'

# (x0, y0) de cada retrato en el original, por orden de aparicion: Mike, Leo, Don, Raph
BOXES = {'Mike': (30, 21), 'Leo': (71, 21), 'Don': (114, 21), 'Raph': (155, 22)}
ORDER = ['Leo', 'Mike', 'Don', 'Raph']       # filas de frames_hud.png

def main():
    src = Image.open(SRC)
    assert src.mode == 'P'
    a = np.array(src)
    out = np.zeros((128, 32), np.uint8)
    for r, name in enumerate(ORDER):
        x0, y0 = BOXES[name]
        tile = a[y0:y0 + 32, x0:x0 + 31]
        # control: debajo y a la derecha del recorte no debe quedar nada del retrato
        assert (a[y0 + 32:y0 + 34, x0:x0 + 31] == 0).all(), name
        assert (a[y0:y0 + 32, x0 + 31:x0 + 33] == 0).all(), name
        assert (a[y0 - 1, x0:x0 + 31] == 0).all(), name
        out[r * 32:(r + 1) * 32, 0:31] = tile
    im = Image.fromarray(out, 'P')
    im.putpalette(src.getpalette())
    im.save(DST, transparency=0)
    print('ok', DST, im.size)

if __name__ == '__main__':
    main()
