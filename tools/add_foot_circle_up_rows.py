#!/usr/bin/env python3
# =============================================================================
# add_foot_circle_up_rows.py - foot soldier MORADO: rodeo y caminata hacia arriba (02/12)
# =============================================================================
# FUENTE: res/sprites/foot_soldier_purple_13x13-sheet.png, fila 0 (catalogo, con rotulos de texto):
#   cols 3-8   "enemy_circle_start" (6 cuadros): guardia con el brazo adelante, rodeando a la tortuga
#   cols 9-16  "up_walking"         (8 cuadros): camina de espaldas a la camara
# SALIDA en res/sprites/foot_soldier_purple_13x13.png (idempotente, siempre desde la fuente):
#   fila 25 (ENEMY_ANIM_CIRCLE, nueva) = los 6 cuadros del rodeo
#   fila 4  (ENEMY_ANIM_WALK_UP)       = los 8 cuadros de up_walking (antes repetia la caminata de frente)
# ALINEACION (las celdas del catalogo no estan sobre la grilla del juego: pies y sombra mas arriba):
#   * se borra el rotulo (y < 22);
#   * VERTICAL por cuadro: el pixel mas bajo (la sombra) va a y = FLOOR_Y (100, como la caminata);
#   * HORIZONTAL por animacion (un solo corrimiento: se conserva el vaiven natural de los pies): el centro de
#     la zona de los pies (las 16 filas de abajo) promedio de la animacion = el de la caminata de frente.
# Uso:  python3 tools/add_foot_circle_up_rows.py [--preview]
# =============================================================================
import os
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SPR = os.path.join(ROOT, 'res', 'sprites')
CELL = 104
LABEL_Y = 22
FLOOR_Y = 100
FEET_ROWS = 16
CIRCLE_ROW, UP_ROW = 25, 4
WALK_ROW = 1            # referencia horizontal (la caminata de frente)
HELD_ROW = 24

src = Image.open(os.path.join(SPR, 'foot_soldier_purple_13x13-sheet.png'))
dst_path = os.path.join(SPR, 'soldiers', 'foot_soldier_purple_13x13.png')
dst = Image.open(dst_path)
assert src.getpalette()[:48] == dst.getpalette()[:48]
s, d = np.array(src), np.array(dst)
assert d.shape[0] // CELL >= HELD_ROW + 1, 'falta la fila 24 (add_foot_held_row.py)'


def cell(x, r, c):
    return x[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL].copy()


def feet_cx(c):
    ys, xs = np.nonzero(c)
    lo = ys.max()
    m = ys >= lo - FEET_ROWS + 1
    return (xs[m].min() + xs[m].max()) / 2.0


def shift(c, dx, dy):
    o = np.zeros_like(c)
    ys, xs = np.nonzero(c)
    ty, tx = ys + dy, xs + dx
    ok = (ty >= 0) & (ty < CELL) & (tx >= 0) & (tx < CELL)
    assert ok.all(), 'el cuadro se sale de la celda'
    o[ty, tx] = c[ys, xs]
    return o


walk_cx = float(np.mean([feet_cx(cell(d, WALK_ROW, k)) for k in range(8)]))


def build(cols):
    cells = []
    for k in cols:
        c = cell(s, 0, k)
        c[:LABEL_Y] = 0
        cells.append(c)
    cx = float(np.mean([feet_cx(c) for c in cells]))
    dx = int(round(walk_cx - cx))
    out = []
    for c in cells:
        ys, _ = np.nonzero(c)
        out.append(shift(c, dx, FLOOR_Y - int(ys.max())))
    return out, dx


circle, dxc = build(range(3, 9))
up, dxu = build(range(9, 17))
print('centro de pies de la caminata %.1f | rodeo dx %+d | arriba dx %+d' % (walk_cx, dxc, dxu))

rows = d.shape[0] // CELL
o = np.zeros((CELL * max(rows, CIRCLE_ROW + 1), d.shape[1]), np.uint8)
o[:d.shape[0]] = d
o[UP_ROW * CELL:(UP_ROW + 1) * CELL] = 0
o[CIRCLE_ROW * CELL:(CIRCLE_ROW + 1) * CELL] = 0
for k, c in enumerate(up):
    o[UP_ROW * CELL:(UP_ROW + 1) * CELL, k * CELL:(k + 1) * CELL] = c
for k, c in enumerate(circle):
    o[CIRCLE_ROW * CELL:(CIRCLE_ROW + 1) * CELL, k * CELL:(k + 1) * CELL] = c
res = Image.fromarray(o, 'P')
res.putpalette(dst.getpalette())
res.save(dst_path, transparency=0, optimize=False)
print('hoja', res.size, '| fila', UP_ROW, '=', len(up), 'cuadros | fila', CIRCLE_ROW, '=', len(circle), 'cuadros')

if '--preview' in sys.argv:
    pal = np.array(src.getpalette()[:48]).reshape(16, 3)
    walk = [cell(d, WALK_ROW, k) for k in range(8)]
    bg = np.array([40, 40, 90], np.uint8)

    def img(cells, ghost=None):
        w = len(cells) * CELL
        im = np.zeros((CELL, w, 3), np.uint8) + bg
        for k, c in enumerate(cells):
            sl = im[:, k * CELL:(k + 1) * CELL]
            if ghost is not None:
                g = ghost[k % len(ghost)]
                sl[g > 0] = (sl[g > 0] // 2 + 60)
            sl[c > 0] = pal[c[c > 0]]
        return im
    big = np.concatenate([np.pad(img(circle, walk), ((0, 0), (0, 8 * CELL - 6 * CELL), (0, 0)), constant_values=0),
                          ], axis=0)
    prev = np.concatenate([big, img(up, walk)], axis=0)
    Image.fromarray(prev).resize((prev.shape[1] * 2, prev.shape[0] * 2), Image.NEAREST).save(
        os.path.join(ROOT, '.tmp_claude', 'foot_circle_up_preview.png'))
