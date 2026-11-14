#!/usr/bin/env python3
# =============================================================================
# add_flip_row.py - fila ANIM_WALL_FLIP en las hojas de las 4 tortugas (14/11)
# =============================================================================
# La VOLTERETA CONTRA LA PARED del arcade (turtle_wall_jump, ver player.c): 6 cuadros.
#   0 apoyada en la pared (8 cuadros del juego) | 1-4 vuelta de espaldas en el aire |
#   5 pisando el piso.
# Entrada: res/sprites/turtle_flip.png (RGBA, 4 filas de 71 px: Leo, Mike, Don, Raph;
#          6 cuadros por fila, columnas FLIP_COLS) y res/sprites/leo_flip.png (la fila
#          de Leo ya con los indices de la paleta de las tortugas: manda sobre la de
#          turtle_flip).
# Mike, Don y Raph vienen con los colores del arcade: cada color pasa al indice de la
# paleta comun (MAPS). Sobre esa paleta: 8 verde claro, 5 verde, 2 verde oscuro, 3
# caparazon, 4 gris oscuro, 10 gris, 13 blanco, 7 amarillo, 6 marron, 1 negro, y las
# mascaras: Leo 9 azul, Mike 15 naranja, Don 12/11 violeta, Raph 14 rojo (+15).
# La SOMBRA del cuadro 5 (el ovalo gris del piso, 114-127 px) se borra: el juego ya dibuja
# la suya (jump_shadow) mientras la tortuga esta en el aire.
# Colocacion (igual para las 4, con los cuadros de Leo como patron):
#   * cuadros 0-4: el CENTRO del cuerpo (verdes + caparazon) en x=52 de la celda de
#     104x104; el piso de la celda es y=95, y todos bajan DY px respecto de su lugar en la
#     fila de origen (asi se mantiene lo que sube y baja la tortuga entre cuadros);
#   * cuadro 5: los pies (lo mas bajo del cuerpo) en y=95, centrado en x=52.
#   * La pared esta a la DERECHA del cuadro 0 (arte original: mira a la derecha, se
#     patea hacia la izquierda): la punta del pie del cuadro 0 queda FLIP_WALL_DX px a la
#     derecha del centro (constante FLIP_WALL_DX de res/player.h). Pared a la izquierda:
#     el juego espeja.
# Salida: agrega la FILA 31 a res/sprites/players/{leo,mike,don,raph}_new_13x13.png
# (idempotente: reconstruye siempre la fila 31, exige las 31 anteriores).
# Uso:  python3 tools/add_flip_row.py [--preview]
# =============================================================================
import os
import sys

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SPR = os.path.join(ROOT, 'res', 'sprites')
DIR = os.path.join(SPR, 'players')
CELL = 104
ROW = 31                 # ANIM_WALL_FLIP
FEET_Y = 95
DY = 29                  # cuadros 0-4: de la fila de origen a la celda
ROW_H = 71               # alto de cada fila de turtle_flip.png
FLIP_COLS = [(1, 73), (86, 147), (169, 221), (243, 299), (332, 374), (409, 463)]
BODY = (2, 3, 5, 8)      # verdes + caparazon: el "cuerpo" que ancla cada cuadro
SHADOW_IDX = 4
TURTLES = ('leo', 'mike', 'don', 'raph')

# color del arcade (RGB) -> indice de la paleta de las tortugas, por tortuga
COMMON = {
    (165, 222, 0): 8, (107, 165, 0): 5, (0, 107, 0): 2, (0, 0, 0): 1,
    (115, 99, 0): 3, (123, 82, 82): 3,
    (87, 87, 87): 4, (99, 99, 82): 4, (107, 107, 107): 4, (115, 115, 107): 4,
    (165, 165, 165): 10, (156, 156, 107): 10, (198, 198, 148): 10,
    (214, 214, 214): 13, (231, 231, 231): 13, (255, 255, 255): 13, (173, 148, 214): 13,
    (173, 123, 0): 6, (189, 123, 0): 6, (198, 123, 0): 6, (148, 123, 0): 6, (173, 148, 0): 6,
    (148, 90, 0): 6, (165, 107, 57): 6, (198, 132, 123): 6, (206, 148, 140): 6,
    (181, 132, 107): 6,
    (189, 189, 189): 10, (90, 82, 74): 4,
    (255, 206, 0): 7, (231, 181, 0): 7, (247, 173, 0): 7, (181, 156, 0): 3, (189, 156, 0): 3,
}
MAPS = {
    'mike': {**COMMON, (255, 206, 0): 15, (255, 189, 0): 7, (222, 165, 0): 7, (255, 115, 0): 15},
    'don':  {**COMMON, (231, 0, 255): 12, (189, 0, 148): 11},
    'raph': {**COMMON, (255, 115, 0): 15, (156, 0, 132): 14},
}
ROWS_SRC = {'mike': 1, 'don': 2, 'raph': 3}


def src_rows():
    """Devuelve {tortuga: array HxW de indices (0 = transparente)} con las filas de 71 px."""
    rgba = np.array(Image.open(os.path.join(SPR, 'turtle_flip.png')).convert('RGBA'))
    out = {}
    leo = np.array(Image.open(os.path.join(SPR, 'leo_flip.png')))
    full = np.zeros((ROW_H, rgba.shape[1]), np.uint8)
    full[:leo.shape[0], :leo.shape[1]] = leo
    out['leo'] = full
    for name, r in ROWS_SRC.items():
        a = rgba[r * ROW_H:(r + 1) * ROW_H]
        idx = np.zeros(a.shape[:2], np.uint8)
        for y in range(a.shape[0]):
            for x in range(a.shape[1]):
                if a[y, x, 3] == 0:
                    continue
                c = tuple(int(v) for v in a[y, x, :3])
                if c not in MAPS[name]:
                    raise SystemExit('color sin mapa en %s: %s (x=%d y=%d)' % (name, c, x, y))
                idx[y, x] = MAPS[name][c]
        out[name] = idx
    return out


def drop_shadow(f):
    """Borra del cuadro 5 el ovalo de sombra (componente gris oscuro ancho y bajo)."""
    lab, n = ndi.label(f == SHADOW_IDX, structure=np.ones((3, 3)))
    for i in range(1, n + 1):
        ys, xs = np.nonzero(lab == i)
        if ys.min() >= 55 and xs.max() - xs.min() >= 15:
            f[lab == i] = 0
    return f


def layout(leo):
    """Desplazamientos (dx por cuadro) sacados de los cuadros de Leo, y la punta del pie."""
    dxs = []
    for k, (x0, x1) in enumerate(FLIP_COLS):
        f = leo[:, x0:x1 + 1].copy()
        if k == 5:
            f = drop_shadow(f)
        by, bx = np.nonzero(np.isin(f, BODY))
        if k == 5:
            cx = (bx.min() + bx.max()) / 2.0 + x0       # centro del ancho del cuerpo
        else:
            cx = bx.mean() + x0                         # centro de masa
        dxs.append(int(round(52 - cx)))
    return dxs


def build(name, idx, dxs):
    out = np.zeros((CELL, CELL * 6), np.uint8)
    for k, (x0, x1) in enumerate(FLIP_COLS):
        f = idx[:, x0:x1 + 1].copy()
        if k == 5:
            f = drop_shadow(f)
        ys, xs = np.nonzero(f)
        dy = DY
        if k == 5:   # pies (lo mas bajo del cuerpo) en el piso
            by, _ = np.nonzero(np.isin(f, BODY))
            dy = FEET_Y - int(by.max())
        for y, x in zip(ys, xs):
            cy = y + dy
            tx = x + x0 + dxs[k]
            if not (0 <= tx < CELL and 0 <= cy < CELL):
                raise SystemExit('%s cuadro %d se sale de la celda: x=%d y=%d' % (name, k, tx, cy))
            out[cy, tx + k * CELL] = f[y, x]
    return out


def main():
    rows = src_rows()
    dxs = layout(rows['leo'])
    f0 = rows['leo'][:, FLIP_COLS[0][0]:FLIP_COLS[0][1] + 1]
    by, bx = np.nonzero(np.isin(f0, BODY))
    tip = int(bx.max() + FLIP_COLS[0][0] + dxs[0]) - 52
    print('dx por cuadro', dxs, '| punta del pie del cuadro 0 a +%d px del centro' % tip)
    prev = []
    for name in TURTLES:
        path = os.path.join(DIR, name + '_new_13x13.png')
        im = Image.open(path)
        nrows = im.height // CELL
        assert nrows >= ROW, (name, nrows)
        a = np.array(im)[:ROW * CELL]
        o = np.zeros((CELL * (ROW + 1), a.shape[1]), np.uint8)
        o[:a.shape[0]] = a
        o[ROW * CELL:] = 0
        strip = build(name, rows[name], dxs)
        o[ROW * CELL:ROW * CELL + CELL, :strip.shape[1]] = strip
        res = Image.fromarray(o, 'P')
        res.putpalette(im.getpalette())
        res.save(path, transparency=0, optimize=False)
        print(name, 'fila', ROW, '->', res.size)
        if '--preview' in sys.argv:
            s = Image.fromarray(strip, 'P'); s.putpalette(im.getpalette())
            bg = Image.new('RGBA', s.size, (40, 40, 90, 255)); bg.alpha_composite(s.convert('RGBA'))
            prev.append(bg)
    if prev:
        w = prev[0].width; h = sum(p.height for p in prev)
        sheet = Image.new('RGBA', (w, h)); y = 0
        for p in prev:
            sheet.paste(p, (0, y)); y += p.height
        sheet.resize((w * 2, h * 2), Image.NEAREST).save(os.path.join(ROOT, '_to_delete', 'flip_preview.png'))


if __name__ == '__main__':
    main()
