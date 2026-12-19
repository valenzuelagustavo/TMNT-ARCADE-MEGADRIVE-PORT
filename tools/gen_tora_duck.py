#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================================
# gen_tora_duck.py (19/12) -- la fila 5 de snow_tora.png: Tora AGACHADO (sale por la puerta de la perforadora)
# =============================================================================
# El hueco de la perforadora (73 px) es mas bajo que Tora (81 px con el 90%): sale con la cabeza baja.
#   cuadro 0 : el arte del artista (tora_duck_src.png, RGBA con los colores de la paleta de la hoja). Pies en la fila de abajo y
#              +18 px en X, igual que el cuadro 0 de la caminata (pies de x 25..73 -> 27..74).
#   cuadros 1-3 : los pasos con la cabeza baja. Se arman con el torso/cabeza/brazos del cuadro 0 (filas < SEAM) y las PIERNAS de
#              los cuadros 1, 2 y 3 de la caminata (filas >= SEAM), asi el ciclo 0-1-2-3 es el de la caminata normal.
# Lee la hoja de caminata (filas 0-4) de snow_tora.png y reescribe el archivo con la fila 5 (624 px de alto). Es idempotente.
# Uso: python3 tools/gen_tora_duck.py   (gen_snow_boss.py lo llama despues de armar la hoja)
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_central_park')
CELL = 104
SEAM = 73          # fila donde se une el torso agachado con las piernas de la caminata (los pantalones coinciden ahi)
DX, DY = 18, 16    # corrimiento del arte (76x95) dentro de la celda


def main():
    src = Image.open(os.path.join(D, 'snow_tora.png'))
    a = np.array(src)
    pal = np.array(src.getpalette()[:48]).reshape(16, 3)
    art = np.array(Image.open(os.path.join(D, 'tora_duck_src.png')).convert('RGBA')).astype(int)
    duck = np.zeros((CELL, CELL), np.uint8)
    for y, x in zip(*np.nonzero(art[..., 3] > 0)):
        d = ((pal[1:] - art[y, x, :3]) ** 2).sum(1)
        assert d.min() == 0, 'color fuera de la paleta en tora_duck_src.png'
        duck[y + DY, x + DX] = d.argmin() + 1
    row = np.zeros((CELL, CELL * 4), np.uint8)
    row[:, 0:CELL] = duck
    for k in (1, 2, 3):
        walk = a[0:CELL, k * CELL:(k + 1) * CELL]
        c = row[:, k * CELL:(k + 1) * CELL]
        c[:SEAM] = duck[:SEAM]
        c[SEAM:] = walk[SEAM:]
    out = np.vstack([a[:5 * CELL], row])
    im = Image.fromarray(out, 'P')
    im.putpalette(src.getpalette())
    im.info['transparency'] = 0
    im.save(os.path.join(D, 'snow_tora.png'), optimize=False, transparency=0)
    print('snow_tora.png', im.size, 'fila 5 (agachado): 4 cuadros')


if __name__ == '__main__':
    main()
