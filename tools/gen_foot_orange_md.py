# -*- coding: utf-8 -*-
"""
gen_foot_orange_md.py (08/11) -- hoja del juego del foot soldier NARANJA (shuriken), del arcade
==============================================================================================
Arma res/sprites/Foot_Soldier_Orange_new.png (la que carga enemies.res como
foot_soldier_orange) con los cuadros del ARCADE: toma la hoja completa ya pasada
a la paleta del juego (tools/rip_arcade_foot.py + tools/gen_foot_sheet_arcade.py
--pal, en res/images/rip_arcade/foot_orange/foot_orange_sheet_md.png), elige las
filas que usa enemy.c, las espeja (el arcade mira a la IZQUIERDA, el juego a la
DERECHA) y las acomoda en celdas de 104x104 con los pies en (52, 96), la misma
grilla de antes (ENEMY_SPRITE_W/H_ORANGE, ENEMY_FOOT_OFFSET_ORANGE).

Filas (ORANGE_ANIM_* en enemy.h), (animacion del arcade, cuadros):
   0 IDLE        walk 0                 9 LEDGE      walk 0, crouch_to_hop 2, hop_up 1, crouch_to_hop 2
   1 WALK        walk 0-7              10 HIT2       flinch_bent 0-3
   2 WALK_UP     walk 0-7              11 HIT3       flinch_reel 0-3
   3 SHURIKEN    throw_shuriken 0-4    12 SWING      swing 0-3
   4 PUNCH_FRONT jab 0-3               13 HIGHKICK   high_kick 0-4
   5 UPPERCUT    chop 0-3              14 GUARD      crouch 0
   6 EXPLODE     knocked_back_fly 1-2 (vuela, tirado), die 0-8
   7 HIT         flinch_back 0-4       15 RUN        dash 0-7
   8 KICK        crouch 0, jump_kick 0-2               16 WALL  wall_spin 0-1 (12 px mas arriba)
                                                       17 WALL_SLIDE wall_slide_down 0-2
Uso:  python3 tools/gen_foot_orange_md.py
"""
import json
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'res/images/rip_arcade/foot_orange'
OUT = ROOT / 'res/sprites/Foot_Soldier_Orange_new.png'
CW, CH, FX, FY = 104, 104, 52, 96

ROWS = [
    [('walk', 0)],
    [('walk', i) for i in range(8)],
    [('walk', i) for i in range(8)],
    [('throw_shuriken', i) for i in range(5)],
    [('jab', i) for i in range(4)],
    [('chop', i) for i in range(4)],
    [('knocked_back_fly', 1), ('knocked_back_fly', 2)] + [('die', i) for i in range(9)],
    [('flinch_back', i) for i in range(5)],
    [('crouch', 0)] + [('jump_kick', i) for i in range(3)],
    [('walk', 0), ('crouch_to_hop', 2), ('hop_up', 1), ('crouch_to_hop', 2)],
    [('flinch_bent', i) for i in range(4)],
    [('flinch_reel', i) for i in range(4)],
    [('swing', i) for i in range(4)],
    [('high_kick', i) for i in range(5)],
    [('crouch', 0)],
    [('dash', i) for i in range(8)],
    [('wall_spin', 0), ('wall_spin', 1)],
    [('wall_slide_down', i) for i in range(3)],
]
LIFT = {'wall_spin': 12}     # px mas arriba en la celda (el que no entra abajo)


def main():
    src = Image.open(SRC / 'foot_orange_sheet_md.png')
    pal = src.getpalette()[:48]
    a = np.array(src)
    m = json.load(open(SRC / 'foot_orange_sheet_md.json'))
    scw, sch, sfx, sfy = m['cell_w'], m['cell_h'], m['feet_x'], m['feet_y']
    ncol = max(len(r) for r in ROWS)
    out = np.zeros((CH * len(ROWS), CW * ncol), np.uint8)
    for r, frames in enumerate(ROWS):
        for c, (name, f) in enumerate(frames):
            sr = m['rows'][name]['row']
            cell = a[sr * sch:(sr + 1) * sch, f * scw:(f + 1) * scw][:, ::-1]   # espejo
            fx = scw - 1 - sfx                                                   # pies espejados
            ys, xs = np.where(cell > 0)
            dx = c * CW + FX - fx
            dy = r * CH + FY - sfy - LIFT.get(name, 0)
            for y, x in zip(ys, xs):
                X, Y = x + dx, y + dy
                assert c * CW <= X < (c + 1) * CW and r * CH <= Y < (r + 1) * CH, (name, f, x, y)
                out[Y, X] = cell[y, x]
    im = Image.fromarray(out, 'P')
    im.putpalette(pal)
    im.save(OUT, transparency=0, bits=4)
    print(OUT.name, im.size, '%d filas' % len(ROWS))


if __name__ == '__main__':
    main()
