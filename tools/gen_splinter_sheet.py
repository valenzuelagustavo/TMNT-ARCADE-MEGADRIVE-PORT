#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_splinter_sheet.py (13/12) - SPLINTER jugable (PRUEBA): hoja de 13x13 tiles armada con SUS DOS CUADROS
==========================================================================================================
Fuente: res/sprites/players/splinter_src.png (arte del artista, paleta de las tortugas: la misma que leo_new_13x13.png).
  arriba = parado senalando con el baston; abajo = patada con el arco blanco.
Salidas:
  res/sprites/players/splinter_13x13.png   misma grilla que leo_new_13x13.png (33 filas = PlayerAnim, hasta 10 cuadros): cada
                                           celda NO vacia de la hoja de Leo lleva una de estas poses; las vacias quedan vacias
                                           (asi las anims tienen la misma cantidad de cuadros, incluido el VACIO del manhole)
  src/splinter_offsets.c                   splinterFrameDXTab[anim][cuadro]: cuanto correr el sprite en X para que el CUERPO quede
                                           quieto entre poses (lo usa playerFrameDX de res/player.c; hace falta porque la patada
                                           se extiende 64 px hacia adelante y la celda es de 104)
Poses (la logica de golpes es la de Leo, charIndex 0: solo cambia el dibujo):
  parado      casi todo (caminar: alterna 0 / 2 px de altura para que se note que se mueve)
  (todas las poses se reducen a SCALE = 70 %, indice mas frecuente por zona)
  patada      los cuadros de ataque donde el alcance de Leo (playerAtkReachMax) es >= KICK_MIN_REACH
  acostado    ANIM_KO, y ANIM_GET_UP_1/2 menos el ultimo cuadro (la pose parada rotada 90 grados, cabeza hacia atras)
Uso (desde la raiz del proyecto):  python tools/gen_splinter_sheet.py
"""
import re
import numpy as np
from PIL import Image

SRC = 'res/sprites/players/splinter_src.png'
LEO = 'res/sprites/players/leo_new_13x13.png'
OUT = 'res/sprites/players/splinter_13x13.png'
OUT_C = 'src/splinter_offsets.c'
CELL = 104
FEET_ROW = 95            # fila de los pies dentro de la celda (grilla de 104, como el resto de las hojas)
BODY_X = 52              # x del cuerpo de la pose parada
KICK_BODY_X = 50         # x del cuerpo en la pose de patada (con SCALE 0.7 la pierna se extiende ~44 px a la derecha: entra en la celda de 104)
SCALE = 0.7              # (13/12) tamano de las poses respecto del arte del artista (quedaba grande al lado de los foot soldiers)
KICK_MIN_REACH = 28
# cuadros de la fuente (x0, x1, y0, y1) y x del cuerpo dentro de la fuente
IDLE_RECT, IDLE_BODY = (92, 151, 65, 128), 122
KICK_RECT, KICK_BODY = (79, 175, 152, 225), 112
ANIM_KO, ANIM_GET_UP_1, ANIM_GET_UP_2 = 20, 14, 17
ANIM_WALK_FRONT, ANIM_WALK_BACK, ANIM_RUN = 8, 9, 32


def crop(a, rect):
    x0, x1, y0, y1 = rect
    return a[y0:y1 + 1, x0:x1 + 1].copy()


def shrink(img, k):
    """Reduce a k (<1) conservando los indices de la paleta: cada pixel nuevo toma el indice MAS FRECUENTE de la zona de la fuente que cubre
    (ponderado por area); si la mayoria es transparente (0) queda transparente. Sin colores nuevos."""
    h, w = img.shape
    nh, nw = max(1, int(round(h * k))), max(1, int(round(w * k)))
    out = np.zeros((nh, nw), dtype=np.uint8)
    for y in range(nh):
        y0, y1 = y / k, (y + 1) / k
        for x in range(nw):
            x0, x1 = x / k, (x + 1) / k
            acc = {}
            for sy in range(int(y0), min(h, int(np.ceil(y1)))):
                wy = min(sy + 1, y1) - max(sy, y0)
                for sx in range(int(x0), min(w, int(np.ceil(x1)))):
                    wx = min(sx + 1, x1) - max(sx, x0)
                    v = int(img[sy, sx])
                    acc[v] = acc.get(v, 0.0) + wy * wx
            best = max(acc.items(), key=lambda t: t[1])[0]
            out[y, x] = best
    return out


def parse_hitbox():
    s = open('src/player_hitbox.c', encoding='latin1').read()
    slot = [int(v) for v in re.search(r'phbSlotOfAnim\[PHB_ANIMS\] = \{(.*?)\};', s, re.S).group(1).replace('\n', ' ').split(',') if v.strip()]
    mx = re.search(r'playerAtkReachMax\[PHB_CHARS\]\[PHB_SLOTS\]\[PHB_FRAMES\] = \{(.*?)\n\};', s, re.S).group(1)
    leo = mx.split('// mike')[0]
    rows = [[int(v) for v in m.split(',') if v.strip()] for m in re.findall(r'\{\s*(-?\d+(?:,\s*-?\d+)+)\s*\},', leo)]
    assert len(rows) == 8, len(rows)
    return slot, rows


def main():
    src = np.array(Image.open(SRC))
    leo_im = Image.open(LEO)
    leo = np.array(leo_im)
    idle = shrink(crop(src, IDLE_RECT), SCALE)
    kick = shrink(crop(src, KICK_RECT), SCALE)
    lying = np.rot90(idle, 1).copy()                      # 90 grados antihorario: la cabeza queda a la izquierda
    slot, reach = parse_hitbox()
    nrows = leo.shape[0] // CELL
    out = np.zeros_like(leo)
    dx = np.zeros((nrows, leo.shape[1] // CELL), dtype=np.int16)

    def put(r, c, img, body_x_src, body_x_cell, dy=0):
        h, w = img.shape
        x0 = body_x_cell - body_x_src            # esquina izquierda de la fuente dentro de la celda
        y0 = FEET_ROW - (h - 1) - dy
        # body_x_src se mide desde el borde izquierdo del recorte
        cell = out[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL]
        assert x0 >= 0 and x0 + w <= CELL and y0 >= 0, (r, c, x0, w, y0)
        cell[y0:y0 + h, x0:x0 + w] = img

    for r in range(nrows):
        ncols = leo.shape[1] // CELL
        used = [c for c in range(ncols) if (leo[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] != 0).any()]
        last = max(used) if used else -1
        for c in used:
            pose = 'idle'
            if r in (ANIM_KO,):
                pose = 'lying'
            elif r in (ANIM_GET_UP_1, ANIM_GET_UP_2) and c < last:
                pose = 'lying'
            elif r < len(slot) and slot[r] >= 0 and c < len(reach[slot[r]]) and reach[slot[r]][c] >= KICK_MIN_REACH:
                pose = 'kick'
            if pose == 'kick':
                put(r, c, kick, int(round((KICK_BODY - KICK_RECT[0]) * SCALE)), KICK_BODY_X)
                dx[r, c] = BODY_X - KICK_BODY_X
            elif pose == 'lying':
                put(r, c, lying, lying.shape[1] // 2, BODY_X)
            else:
                bob = 2 if (r in (ANIM_WALK_FRONT, ANIM_WALK_BACK, ANIM_RUN) and c % 2 == 1) else 0
                put(r, c, idle, int(round((IDLE_BODY - IDLE_RECT[0]) * SCALE)), BODY_X, bob)
    o = Image.fromarray(out, 'P')
    o.putpalette(leo_im.getpalette())
    o.save(OUT)
    with open(OUT_C, 'w', newline='\n') as f:
        f.write('// GENERADO POR tools/gen_splinter_sheet.py -- NO EDITAR A MANO\n')
        f.write('// (13/12) Splinter jugable (prueba): cuanto correr el sprite en X por cuadro (ver res/player.c, playerFrameDX).\n')
        f.write('#include "splinter_offsets.h"\n\n')
        f.write('const s8 splinterFrameDXTab[SPL_ANIMS][SPL_FRAMES] = {\n')
        for r in range(nrows):
            f.write('    { ' + ', '.join('%d' % v for v in dx[r][:10]) + ' },\n')
        f.write('};\n')
    print('ok', OUT, 'kick cells:', int((dx != 0).sum()))


if __name__ == '__main__':
    main()
