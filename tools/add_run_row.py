#!/usr/bin/env python3
# =============================================================================
# add_run_row.py - fila ANIM_RUN en las hojas de las 4 tortugas (02/12)
# =============================================================================
# CARRERA (solo Mega Mode, ver player.c): 4 cuadros nuevos que se dibujan al final de la PRIMERA
# fila de cada hoja (la de la pose de espera):
#   cuadros 0-2 = correr (loop) | cuadro 3 = golpe con el cuerpo (embestida)
# En la fila 0 no pueden quedarse: la fila 0 (ANIM_IDLE) la reproduce sola la auto-animacion en
# varios lugares (menus, escenas) y correria los cuadros de carrera como si fueran la espera.
# Este script los MUEVE a la fila 32 (ANIM_RUN) y deja la fila 0 como antes.
#   columnas (0 = primera) de los 4 cuadros en la fila 0:
#       Leo 6-9 | Mike 4-7 | Don 5-8 | Raph 3-6      (los de la espera ocupan las anteriores)
# Idempotente: si la hoja ya tiene la fila 32 y los 4 cuadros siguen en la fila 0 (los volviste a
# pintar ahi), pisa la fila 32 con ellos; si la fila 0 ya no los tiene, no toca nada.
# Para retocar los cuadros despues: editar la FILA 32 (cuadros 0-3) directamente.
# Uso:  python3 tools/add_run_row.py
# =============================================================================
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DIR = os.path.join(ROOT, 'res', 'sprites', 'players')
CELL = 104
ROW = 32                 # ANIM_RUN
RUN_COLS = {'leo': 6, 'mike': 4, 'don': 5, 'raph': 3}   # primera columna de los 4 cuadros
N = 4

for name, c0 in RUN_COLS.items():
    path = os.path.join(DIR, name + '_new_13x13.png')
    im = Image.open(path)
    a = np.array(im)
    rows = a.shape[0] // CELL
    assert rows in (ROW, ROW + 1), (name, rows)
    cells = [a[0:CELL, (c0 + k) * CELL:(c0 + k + 1) * CELL] for k in range(N)]
    has = [bool(c.any()) for c in cells]
    if not all(has):
        if rows == ROW + 1:
            print(name, ': ya tiene la fila', ROW, 'y la fila 0 no trae cuadros nuevos -> sin cambios')
            continue
        raise SystemExit('%s: faltan cuadros en la fila 0 (cols %d-%d): %s' % (name, c0, c0 + N - 1, has))
    if a.shape[1] // CELL > c0 + N and a[0:CELL, (c0 + N) * CELL:].any():
        print(name, ': aviso, hay arte en la fila 0 despues de los 4 cuadros (no se toca)')
    o = np.zeros((CELL * (ROW + 1), a.shape[1]), np.uint8)
    o[:a.shape[0]] = a
    o[ROW * CELL:(ROW + 1) * CELL, :] = 0
    for k in range(N):
        o[ROW * CELL:(ROW + 1) * CELL, k * CELL:(k + 1) * CELL] = cells[k]
        o[0:CELL, (c0 + k) * CELL:(c0 + k + 1) * CELL] = 0
    res = Image.fromarray(o, 'P')
    res.putpalette(im.getpalette())
    res.save(path, transparency=0, optimize=False)
    print(name, ': 4 cuadros de la fila 0 (cols %d-%d) -> fila %d; hoja %s' % (c0, c0 + N - 1, ROW, res.size))
