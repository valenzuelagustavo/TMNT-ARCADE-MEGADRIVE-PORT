#!/usr/bin/env python3
# =============================================================================
# add_foot_extra_rows.py - foot soldier MORADO: 5 animaciones nuevas del catalogo (02/12)
# =============================================================================
# FUENTE: res/sprites/foot_soldier_purple_13x13-sheet.png (catalogo con rotulos, celdas de 104x104).
# SALIDA en res/sprites/foot_soldier_purple_13x13.png (idempotente, siempre desde la fuente), filas nuevas:
#   26 MISSILE      4 cuadros  catalogo fila 2,  cols 4-7   (bomba sobre la cabeza: 0-2 marcha, 3 apunta/tira)
#   27 GUARD_WALK   3 cuadros  catalogo fila 0,  cols 0-2   (camina con la guardia alta)
#   28 GETUP_BACK   5 cuadros  catalogo fila 5,  cols 11-15 (se levanta si cayo de espaldas)
#   29 GETUP_FRONT  5 cuadros  catalogo fila 23, cols 9-13  (se levanta si cayo boca abajo)
#   30 JUMP_ENTER   3 cuadros  catalogo fila 11, cols 2-4   (cruza una ventana de frente, sin patada)
#   31 TUBE_HANG    2 cuadros  catalogo fila 22, cols 2-3   (colgado de las tuberias del sewer, avanzando; un solo
#                              corrimiento vertical: los pies del cuadro mas bajo a y = 100, sin sombra)
#   32 JUMP_UP      1 cuadro   catalogo fila 13, col 1      (en el aire al saltar a una plataforma / salir del agua)
# ALINEACION: se borra el rotulo (y < 22);
#   * VERTICAL: por cuadro, el pixel mas bajo (sombra) a y = FLOOR_Y (100); en JUMP_ENTER, UN solo corrimiento
#     para toda la animacion (el salto conserva su altura relativa);
#   * HORIZONTAL (un corrimiento por animacion): MISSILE / GUARD_WALK / JUMP_ENTER, el centro de los pies
#     promedio = el de la caminata de frente; los GETUP, el centro del 1er cuadro (tirado) = el del cuadro
#     "tirado" de la caida (fila 5 cuadro 1 de espaldas, fila 23 cuadro 2 boca abajo).
# Uso:  python3 tools/add_foot_extra_rows.py [--preview]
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
WALK_ROW = 1
HELD_ROW, CIRCLE_ROW = 24, 25

# (fila destino, nombre, fila catalogo, col ini, col fin, modo horizontal, vertical comun)
ANIMS = [
    (26, 'MISSILE',     2, 4, 7,   'feet', False),
    (27, 'GUARD_WALK',  0, 0, 2,   'feet', False),
    (28, 'GETUP_BACK',  5, 11, 15, ('lie', 5, 1), False),
    (29, 'GETUP_FRONT', 23, 9, 13, ('lie', 23, 2), False),
    (30, 'JUMP_ENTER',  11, 2, 4,  'feet', True),
    (31, 'TUBE_HANG',   22, 2, 3,  'feet', True),
    (32, 'JUMP_UP',     13, 1, 1,  'feet', True),
]

src = Image.open(os.path.join(SPR, 'foot_soldier_purple_13x13-sheet.png'))
dst_path = os.path.join(SPR, 'soldiers', 'foot_soldier_purple_13x13.png')
dst = Image.open(dst_path)
assert src.getpalette()[:48] == dst.getpalette()[:48]
s, d = np.array(src), np.array(dst)
assert d.shape[0] // CELL >= CIRCLE_ROW + 1, 'faltan las filas 24/25 (add_foot_held_row.py / add_foot_circle_up_rows.py)'


def cell(x, r, c):
    return x[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL].copy()


def feet_cx(c):
    ys, xs = np.nonzero(c)
    m = ys >= ys.max() - FEET_ROWS + 1
    return (xs[m].min() + xs[m].max()) / 2.0


def bbox_cx(c):
    ys, xs = np.nonzero(c)
    return (xs.min() + xs.max()) / 2.0


def shift(c, dx, dy):
    o = np.zeros_like(c)
    ys, xs = np.nonzero(c)
    ty, tx = ys + dy, xs + dx
    ok = (ty >= 0) & (ty < CELL) & (tx >= 0) & (tx < CELL)
    assert ok.all(), 'el cuadro se sale de la celda'
    o[ty, tx] = c[ys, xs]
    return o


def clean(c, name, k):
    # quita restos sueltos del rotulo del catalogo: componentes chicos (< 12 px) lejos de la figura
    from scipy import ndimage
    lab, n = ndimage.label(c > 0, structure=np.ones((3, 3)))
    if n < 2:
        return c
    sizes = ndimage.sum(c > 0, lab, range(1, n + 1))
    big = int(np.argmax(sizes)) + 1
    by, bx = np.nonzero(lab == big)
    for i in range(1, n + 1):
        if i == big or sizes[i - 1] >= 12:
            continue
        ys, xs = np.nonzero(lab == i)
        dist = min(abs(ys.mean() - by.min()), abs(ys.mean() - by.max())) if not (by.min() <= ys.mean() <= by.max()) else 0
        dx = 0 if bx.min() <= xs.mean() <= bx.max() else min(abs(xs.mean() - bx.min()), abs(xs.mean() - bx.max()))
        if max(dist, dx) > 6:
            print('  %s cuadro %d: quito %d px sueltos en (%d,%d)' % (name, k, len(ys), xs.mean(), ys.mean()))
            c[lab == i] = 0
    return c


walk_cx = float(np.mean([feet_cx(cell(d, WALK_ROW, k)) for k in range(8)]))

nrows = max(a[0] for a in ANIMS) + 1
o = np.zeros((CELL * max(d.shape[0] // CELL, nrows), d.shape[1]), np.uint8)
o[:d.shape[0]] = d
built = {}
for (row, name, sr, c0, c1, hmode, vcommon) in ANIMS:
    cells = []
    for k in range(c0, c1 + 1):
        c = cell(s, sr, k)
        c[:LABEL_Y] = 0
        c = clean(c, name, k)
        assert c.any(), '%s: cuadro vacio (col %d)' % (name, k)
        cells.append(c)
    if hmode == 'feet':
        dx = int(round(walk_cx - float(np.mean([feet_cx(c) for c in cells]))))
    else:
        _, rr, kk = hmode
        ref = cell(d, rr, kk)
        dx = int(round(bbox_cx(ref) - bbox_cx(cells[0])))
    if vcommon:
        low = max(int(np.nonzero(c)[0].max()) for c in cells)
        dys = [FLOOR_Y - low] * len(cells)
    else:
        dys = [FLOOR_Y - int(np.nonzero(c)[0].max()) for c in cells]
    out = [shift(c, dx, dy) for c, dy in zip(cells, dys)]
    o[row * CELL:(row + 1) * CELL] = 0
    for k, c in enumerate(out):
        o[row * CELL:(row + 1) * CELL, k * CELL:(k + 1) * CELL] = c
    built[name] = out
    print('fila %d %-12s %d cuadros | dx %+d | dy %s' % (row, name, len(out), dx, dys))

res = Image.fromarray(o, 'P')
res.putpalette(dst.getpalette())
res.save(dst_path, transparency=0, optimize=False)
print('hoja', res.size)

if '--preview' in sys.argv:
    pal = np.array(src.getpalette()[:48]).reshape(16, 3)
    bg = np.array([40, 40, 90], np.uint8)
    rows_img = []
    for (row, name, *_r) in ANIMS:
        cs = built[name]
        im = np.zeros((CELL, 5 * CELL, 3), np.uint8) + bg
        for k, c in enumerate(cs):
            sl = im[:, k * CELL:(k + 1) * CELL]
            sl[c > 0] = pal[c[c > 0]]
        im[FLOOR_Y, :] = (255, 0, 255)
        rows_img.append(im)
    prev = np.concatenate(rows_img, axis=0)
    Image.fromarray(prev).resize((prev.shape[1] * 2, prev.shape[0] * 2), Image.NEAREST).save(
        os.path.join(ROOT, '.tmp_claude', 'foot_extra_preview.png'))
