#!/usr/bin/env python3
# =============================================================================
# strip_foot_from_held.py - borra el foot de la fila ANIM_HELD de las 4 tortugas (02/12)
# =============================================================================
# El foot soldier que sujeta a la tortuga ahora es un sprite aparte (ver add_foot_held_row.py y
# player.c: heldFootFollow). Las piezas visibles del foot (fila 24 de foot_soldier_purple_13x13.png)
# calzan EXACTO sobre los cuadros viejos de ANIM_HELD (fila 18 de cada hoja): este script borra de cada
# cuadro los pixeles que cubre la pieza, desplazada FOOT_OFF[tortuga][cuadro] = (dx, 7) (medido buscando
# el desplazamiento con mas colores iguales: cobertura 100% y el 2do mejor, a la mitad de aciertos).
# Los huecos que quedan en la tortuga (donde el foot estaba por delante: brazos) los rellena el foot,
# que va DETRAS: la imagen final es la misma que antes. Para retocar la tortuga (rellenar esos huecos),
# editar la fila 18; la tabla de abajo es la MISMA que heldFootOX en res/player.c.
# Idempotente (borrar dos veces da lo mismo). Uso:  python3 tools/strip_foot_from_held.py
# =============================================================================
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DIR = os.path.join(ROOT, 'res', 'sprites')
CELL = 104
HELD_ROW = 18
FOOT_ROW = 24
DY = 7
FOOT_OFF = {            # dx del foot en la celda de la tortuga, por cuadro 0..3
    'leo':  (-9, -9, -9, 7),
    'mike': (-6, -6, -6, 1),
    'don':  (-3, -3, -2, 6),
    'raph': (-6, -6, -6, -6),
}

foot = np.array(Image.open(os.path.join(DIR, 'soldiers', 'foot_soldier_purple_13x13.png')))
assert foot.shape[0] // CELL > FOOT_ROW, 'falta la fila 24 en la hoja del foot: correr add_foot_held_row.py'
for name, offs in FOOT_OFF.items():
    path = os.path.join(DIR, 'players', name + '_new_13x13.png')
    im = Image.open(path)
    a = np.array(im)
    tot = 0
    for k in range(4):
        f = foot[FOOT_ROW * CELL:(FOOT_ROW + 1) * CELL, k * CELL:(k + 1) * CELL] > 0
        ys, xs = np.nonzero(f)
        yy, xx = ys + DY, xs + offs[k]
        ok = (yy >= 0) & (yy < CELL) & (xx >= 0) & (xx < CELL)
        cell = a[HELD_ROW * CELL:(HELD_ROW + 1) * CELL, k * CELL:(k + 1) * CELL]
        tot += int((cell[yy[ok], xx[ok]] > 0).sum())
        cell[yy[ok], xx[ok]] = 0
    res = Image.fromarray(a, 'P')
    res.putpalette(im.getpalette())
    res.save(path, transparency=0, optimize=False)
    print(name, ': borrados', tot, 'pixeles del foot en ANIM_HELD')
