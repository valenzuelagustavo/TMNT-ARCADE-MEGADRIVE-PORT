# -*- coding: utf-8 -*-
"""
align_white_rows.py (09/11) -- alinea los cuadros que Gustavo dibujo/pego a mano en la hoja MEGA del soldado
blanco (foot_soldier_white_mega.png, celdas 152x96, pies en (76, 88)):
  fila 12 = pared (2 cuadros), fila 13 = baja por la pared + explosion boca abajo (8), fila 14 = salto del escalon (3).
Esos cuadros son recoloreos de los del purple (foot_soldier_purple_13x13.png: filas 22, 23 y 18, celdas de 104x104,
pies en (52, 96)) pero estaban colocados a ojo: varios se salian de su celda (la fila 13 cuadros 4 y 5 cruzaban el
borde) y los cuerpos tumbados quedaban 7 px por encima del piso de las demas filas del blanco.
Aca cada cuadro (cada "isla" de pixeles de la fila, con SUS colores) se mueve a la posicion que tiene respecto de los
pies en el purple: (dx, dy) = (+24, -8) => x 76 - 52, y 88 - 96. Unica excepcion: el cuadro del aire del salto
(medio 90 px de alto) no entra con los pies en 88, se baja lo justo para que su borde superior sea y=0.
No toca otras filas. Idempotente. Despues correr tools/sync_white_wall_rows.py (mega -> arcade).
Uso: python3 tools/align_white_rows.py
"""
from pathlib import Path
import numpy as np
from PIL import Image
S = Path(__file__).resolve().parent.parent / 'res/sprites'
CW, CH, FX, FY = 152, 96, 76, 88
PCW, PCH, PFX, PFY = 104, 104, 52, 96
DX, DY = FX - PFX, FY - PFY
# (fila del blanco, fila del purple, columnas del purple de cada cuadro)
ROWS = [(12, 22, [0, 1]), (13, 23, list(range(8))), (14, 18, [1, 2, 3])]


def runs_of(strip):
    cols = strip.any(0); out = []; st = None
    for x, v in enumerate(cols):
        if v and st is None: st = x
        if not v and st is not None: out.append((st, x - 1)); st = None
    if st is not None: out.append((st, len(cols) - 1))
    return out


def main():
    im = Image.open(S / 'foot_soldier_white_mega.png'); a = np.array(im)
    p = np.array(Image.open(S / 'soldiers' / 'foot_soldier_purple_13x13.png'))
    for wr, pr, pcs in ROWS:
        strip = a[wr * CH:(wr + 1) * CH]
        runs = runs_of(strip > 0)
        assert len(runs) == len(pcs), (wr, runs)
        new = np.zeros_like(strip)
        for k, ((x0, x1), pc) in enumerate(zip(runs, pcs)):
            blk = strip[:, x0:x1 + 1]
            ys, xs = np.nonzero(blk); y0, y1 = ys.min(), ys.max(); w = x1 - x0 + 1
            cell = p[pr * PCH:(pr + 1) * PCH, pc * PCW:(pc + 1) * PCW]
            py, px = np.nonzero(cell)
            assert (py.max() - py.min(), px.max() - px.min() + 1) == (y1 - y0, w), (wr, k, 'no coincide con el purple')
            ty = py.min() + DY            # borde superior destino
            tx = px.min() + DX            # borde izquierdo destino
            ty = max(ty, 0)               # cuadro alto del salto: que no se salga por arriba
            ty = min(ty, CH - 1 - (y1 - y0))
            assert 0 <= tx and tx + w <= CW, (wr, k, tx, w)
            new[ty:ty + (y1 - y0) + 1, k * CW + tx:k * CW + tx + w] = blk[y0:y1 + 1]
            print('fila %d cuadro %d: x %d-%d y %d-%d -> celda %d x %d-%d y %d-%d' % (
                wr, k, x0, x1, y0, y1, k, tx, tx + w - 1, ty, ty + y1 - y0))
        assert (new > 0).sum() == (strip > 0).sum(), (wr, 'cambio la cantidad de pixeles')
        a[wr * CH:(wr + 1) * CH] = new
    o = Image.fromarray(a, 'P'); o.putpalette(im.getpalette())
    o.save(S / 'foot_soldier_white_mega.png', transparency=0, bits=4)


if __name__ == '__main__':
    main()
