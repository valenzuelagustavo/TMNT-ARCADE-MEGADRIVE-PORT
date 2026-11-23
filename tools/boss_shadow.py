#!/usr/bin/env python3
# =============================================================================
# boss_shadow.py (22/10) -- sombra a los pies de los jefes (Bebop, Rocksteady)
# =============================================================================
# Los dos jefes vienen sin sombra y "flotaban" sobre el piso. En sus hojas
# generadas (gen_bebop_sheet.py, gen_rocksteady_sheet.py) los pies estan
# apoyados en el BORDE DE ABAJO de cada celda (la linea del piso), asi que la
# sombra es una elipse plana centrada en esa linea:
#
#   - color SHADOW_IDX: el gris oscuro (107,107,107) de la paleta que
#     comparten con April (ningun otro gris es mas oscuro);
#   - SOLO en pixeles transparentes: queda detras del personaje (los pies la
#     tapan en el medio y asoma a los costados);
#   - ancho = lo que ocupan las ultimas FEET_ROWS filas del dibujo (piernas, o
#     el cuerpo entero si esta tirado) + SHADOW_PAD por lado, hasta SHADOW_MAX;
#     alto SHADOW_H filas, pegada al borde de abajo;
#   - siempre en la linea del piso, aunque el frame tenga los pies en el aire
#     (la patada, el salto): la sombra marca donde esta parado de verdad.
#
# Uso (desde los generadores, antes de guardar):
#     import boss_shadow
#     grid = boss_shadow.add(grid, cell_w, cell_h)
# =============================================================================
import numpy as np

SHADOW_IDX = 2      # gris oscuro de la paleta compartida de los jefes
SHADOW_H = 5        # filas
SHADOW_PAD = 6      # px de mas a cada lado de los pies
SHADOW_MIN = 24     # ancho minimo (px)
SHADOW_MAX = 72     # ancho maximo (px)
FEET_ROWS = 10      # filas de abajo del dibujo que cuentan como "los pies"


def add(grid, cw, ch, idx=SHADOW_IDX, floor=None, dither=False, skip_rows=(), w_min=None, w_max=None, h=None,
        fixed_rows=(), cx_fixed=None, w_fixed=None):
    """Devuelve una copia de la grilla (indices, 0 = transparente) con la
    sombra en cada celda que tenga dibujo.
    (22/11) Opciones nuevas (Mouser boss): floor = fila de la celda donde esta el piso (la sombra queda
    centrada en esa linea; por defecto, pegada al borde de abajo); dither = tablero de ajedrez en el borde
    y macizo en el centro; skip_rows = filas de celdas SIN sombra (las del salto: va aparte); w_min/w_max/h
    = ancho minimo/maximo y alto propios.
    (23/11) fixed_rows + cx_fixed + w_fixed: en esas filas la sombra tiene SIEMPRE el mismo centro (columna de la celda) y
    el mismo ancho, en vez de seguir a los pies de cada cuadro (al caminar quedaba latiendo / corriendose de un cuadro al otro)."""
    out = grid.copy()
    wmin = SHADOW_MIN if w_min is None else w_min
    wmax = SHADOW_MAX if w_max is None else w_max
    sh = SHADOW_H if h is None else h
    R, C = grid.shape[0] // ch, grid.shape[1] // cw
    for r in range(R):
        for c in range(C):
            if r in skip_rows:
                continue
            cell = out[r * ch:(r + 1) * ch, c * cw:(c + 1) * cw]
            art = cell != 0
            ys = np.nonzero(art.any(1))[0]
            if len(ys) == 0:
                continue
            bot = ys[-1]
            feet = art[max(0, bot - FEET_ROWS + 1):bot + 1]
            xs = np.nonzero(feet.any(0))[0]
            x0, x1 = xs[0], xs[-1]
            w = int(np.clip(x1 - x0 + 1 + 2 * SHADOW_PAD, wmin, wmax))
            cx = (x0 + x1) / 2.0
            if r in fixed_rows:
                cx = float(cx_fixed)
                w = int(w_fixed)
            rx = w / 2.0
            ry = sh / 2.0
            if floor is None:
                cy = ch - ry                   # centro: media altura arriba del borde
                yA = ch - sh
            else:
                cy = floor + 0.5               # centrada en la linea del piso
                yA = int(floor + 0.5 - ry + 0.5)
            for y in range(yA, min(ch, yA + sh)):
                dy = (y + 0.5 - cy) / ry
                if abs(dy) >= 1:
                    continue
                hw = rx * np.sqrt(1 - dy * dy)
                a = int(np.floor(cx - hw + 0.5))
                b = int(np.ceil(cx + hw - 0.5))
                a, b = max(0, a), min(cw - 1, b)
                row = cell[y, a:b + 1]
                if dither:
                    for xx in range(a, b + 1):
                        core = abs(xx - cx) <= 0.45 * hw and abs(dy) <= 0.45
                        if (core or ((xx + y) & 1) == 0) and cell[y, xx] == 0:
                            cell[y, xx] = idx
                else:
                    row[row == 0] = idx
    return out
