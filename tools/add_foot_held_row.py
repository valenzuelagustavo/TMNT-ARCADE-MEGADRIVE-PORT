#!/usr/bin/env python3
# =============================================================================
# add_foot_held_row.py - el foot soldier MORADO sujetando a una tortuga, como sprite propio (02/12)
# =============================================================================
# Antes el agarre por la espalda se dibujaba DENTRO de la fila ANIM_HELD de las hojas de las tortugas
# (con el foot incluido) y el sprite del foot se ocultaba. Ahora el foot se dibuja aparte, detras de la
# tortuga (player.c: heldFootFollow), con la fila ENEMY_ANIM_HELD (24) de su hoja.
#
# FUENTE: res/sprites/foot_soldier_purple_13x13-sheet.png, grupo "Holding_Raph": fila 2, columnas 8-11
# (3 cuadros del agarre + el del golpe en pleno agarre). Son las partes VISIBLES del foot (cabeza, brazos,
# piernas, con huecos donde lo tapa la tortuga). Se borra el rotulo de texto del cuadro 0 (y < 22).
# SALIDA: agrega la FILA 24 (cuadros 0-3) a res/sprites/foot_soldier_purple_13x13.png (idempotente).
#
# Uso:  python3 tools/add_foot_held_row.py
# Despues: python3 tools/strip_foot_from_held.py   (borra el foot de ANIM_HELD de las 4 tortugas)
# =============================================================================
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SPR = os.path.join(ROOT, 'res', 'sprites')
CELL = 104
SRC_ROW, SRC_COL0, N = 2, 8, 4
ROW = 24                 # ENEMY_ANIM_HELD
LABEL_Y = 22             # arriba de esto solo hay texto del rotulo

src = Image.open(os.path.join(SPR, 'foot_soldier_purple_13x13-sheet.png'))
dst_path = os.path.join(SPR, 'soldiers', 'foot_soldier_purple_13x13.png')
dst = Image.open(dst_path)
assert src.getpalette()[:48] == dst.getpalette()[:48], 'las paletas de las dos hojas no coinciden'
s = np.array(src)
d = np.array(dst)
rows = d.shape[0] // CELL
assert rows in (ROW, ROW + 1), rows

o = np.zeros((CELL * (ROW + 1), d.shape[1]), np.uint8)
o[:ROW * CELL] = d[:ROW * CELL]
for k in range(N):
    c = s[SRC_ROW * CELL:(SRC_ROW + 1) * CELL, (SRC_COL0 + k) * CELL:(SRC_COL0 + k + 1) * CELL].copy()
    c[:LABEL_Y] = 0
    o[ROW * CELL:(ROW + 1) * CELL, k * CELL:(k + 1) * CELL] = c
res = Image.fromarray(o, 'P')
res.putpalette(dst.getpalette())
res.save(dst_path, transparency=0, optimize=False)
print('fila', ROW, 'escrita; hoja', res.size)
