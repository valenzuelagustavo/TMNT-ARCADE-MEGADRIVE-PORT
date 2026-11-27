# -*- coding: utf-8 -*-
"""
gen_dojo_scorpion.py (27/11) -- el ESCORPION del Dojo (5-2)
=============================================================
"ESCORPIAO.png" (del artista, 450x205) trae arriba la paleta (16 colores, indice 0 = transparente)
y 7 cuadros que miran a la DERECHA, cada uno con su sombra (damero de negro) abajo:

    fila 1:  camina A, camina B, golpeado (rebotando hacia atras), dispara (la bola en la punta de
             la cola) + la BALA suelta (27x8) a la derecha
    fila 2:  cola de latigazo: 0 cola en alto, 1 cola cayendo, 2 cola estirada (el golpe)

Se recorta cada cuadro y se lo pone en una celda de CELL_W x CELL_H con el CENTRO DE LA SOMBRA en el
medio de la celda (X) y la ultima fila de la sombra en la ultima fila de la celda: asi todos los
cuadros comparten el mismo punto de apoyo y espejar el sprite (HFlip) no lo corre.
Se conserva la paleta del artista (el nivel la carga en PAL3 mientras dura la oleada).

    dojo_scorpion.png   3 columnas x 4 filas de celdas CELL_W x CELL_H:
                          fila 0 camina (2)   fila 1 golpeado (1)   fila 2 dispara (1)   fila 3 latigazo (3)
    dojo_scbullet.png   32x8 la bala (mira a la derecha)

Uso:  python3 tools/gen_dojo_scorpion.py
"""
import os
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
SRC = 'ESCORPIÃO.png'

# Caja de cada cuadro en la hoja (x0, y0, x1, y1 inclusivos), centro X de la sombra y su ultima fila (medidos).
FRAMES = [
    # (fila, columna, caja,               shadow_cx, shadow_bottom)
    (0, 0, (0,   12, 105,  89),  46,  84),     # camina A
    (0, 1, (106, 12, 205,  89), 152,  84),     # camina B
    (1, 0, (212, 12, 290, 106), 264, 100),     # golpeado
    (2, 0, (300, 10, 421,  95), 365,  92),     # dispara
    (3, 0, (0,   90, 125, 200),  68, 195),     # latigazo 0
    (3, 1, (132, 106, 240, 200), 187, 195),    # latigazo 1
    (3, 2, (255, 102, 400, 200), 304, 192),    # latigazo 2
]
BULLET = (423, 31, 449, 38)
CELL_W, CELL_H = 176, 112
ANCHOR_X, ANCHOR_Y = CELL_W // 2, CELL_H - 1


def main():
    sheet = Image.open(os.path.join(D, SRC))
    assert sheet.mode == 'P', 'la hoja tiene que ser indexada'
    pal = sheet.getpalette()
    W, H = sheet.size
    px = sheet.load()
    out = Image.new('P', (3 * CELL_W, 4 * CELL_H), 0)
    out.putpalette(pal)
    op = out.load()
    for (row, col, (x0, y0, x1, y1), scx, sb) in FRAMES:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                v = px[x, y]
                if v == 0:
                    continue
                cx = col * CELL_W + ANCHOR_X + (x - scx)
                cy = row * CELL_H + ANCHOR_Y + (y - sb)
                assert col * CELL_W <= cx < (col + 1) * CELL_W and row * CELL_H <= cy < (row + 1) * CELL_H, \
                    'se sale de la celda (%d,%d): x=%d y=%d' % (row, col, x, y)
                op[cx, cy] = v
    out.save(os.path.join(D, 'dojo_scorpion.png'))

    bx0, by0, bx1, by1 = BULLET
    b = Image.new('P', (32, 8), 0)
    b.putpalette(pal)
    bp = b.load()
    for y in range(by0, by1 + 1):
        for x in range(bx0, bx1 + 1):
            if px[x, y] != 0:
                bp[x - bx0, y - by0] = px[x, y]
    b.save(os.path.join(D, 'dojo_scbullet.png'))
    print('dojo_scorpion.png %dx%d (celda %dx%d), dojo_scbullet.png 32x8' % (out.width, out.height, CELL_W, CELL_H))


if __name__ == '__main__':
    main()
