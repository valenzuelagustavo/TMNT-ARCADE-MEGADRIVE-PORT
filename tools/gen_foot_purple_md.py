# -*- coding: utf-8 -*-
"""
gen_foot_purple_md.py (08/11) -- hoja del juego del foot soldier MORADO, del arcade
==================================================================================
Como tools/gen_foot_orange_md.py: arma res/sprites/foot_soldier_purple_13x13.png
(foot_soldier en enemies.res) con los cuadros del ARCADE, desde la hoja completa
ripeada y pasada a la paleta del juego (res/images/rip_arcade/foot_purple/
foot_purple_sheet_md.png, ver tools/gen_foot_sheet_arcade.py purple --pal=...),
espejados (el arcade mira a la izquierda) en celdas de 104x104 con los pies en
(52, 96). Se respetan los indices ENEMY_ANIM_* de siempre (0..18) y se agregan
5 filas.

Lo que el arcade NO tiene para el kind 00 (romper la puerta, tirar la dinamita
desde la escalera, salir por la alcantarilla) sale de la hoja VIEJA (celdas de
64x80, pies abajo al medio: va 20 px a la derecha y 16 abajo) con cada cuadro
DOBLE (la hoja nueva va a FAST 4 y esas filas estaban tomadas a 8: cuadro k ->
2k y 2k+1; ver initEnemyDoorSpawn / initEnemyElevatorSpawn / manholeStep).
La hoja vieja queda en res/sprites/orig/foot_soldier_purple_13x13_antes_arcade.png.

Filas:  0 IDLE walk 0 | 1 WALK walk | 2 KICK crouch + jump_kick | 3 PUNCH chop
  4 WALK_UP walk | 5 EXPLODE knocked_back_fly 1-2 + die | 6 PUNCH_FRONT jab
  7 BREAK_DOOR (vieja x2) | 8-10 HIT flinch_back / bent / reel | 11 GIRO shuffle_turn
  12 GUARD crouch (x3) | 13 STANCE shuffle_start 2 | 14 GRAB grab (oculto en el agarre, ver ROWS) | 15 VOLTERETA run_in (x2)
  16 TNT (vieja x2) | 17 MANHOLE (vieja x2) | 18 LEDGE | 19 SWING | 20 HIGHKICK
  21 RUN dash | 22 WALL wall_spin | 23 WALL_SLIDE wall_slide_down
Uso:  python3 tools/gen_foot_purple_md.py
"""
import json
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'res/images/rip_arcade/foot_purple'
OUT = ROOT / 'res/sprites/soldiers/foot_soldier_purple_13x13.png'
OLD = ROOT / 'res/sprites/orig/foot_soldier_purple_13x13_antes_arcade.png'
CW, CH, FX, FY = 104, 104, 52, 96
OW, OH, ODX, ODY = 64, 80, 20, 16          # la vieja: celda y corrimiento a la nueva


def x2(lst):
    return [x for x in lst for _ in range(2)]


ROWS = [
    [('walk', 0)],
    [('walk', i) for i in range(8)],
    [('crouch', 0)] + [('jump_kick', i) for i in range(3)],
    [('chop', i) for i in range(4)],
    [('walk', i) for i in range(8)],
    [('knocked_back_fly', 1), ('knocked_back_fly', 2)] + [('die', i) for i in range(9)],
    [('jab', i) for i in range(4)],
    x2([('OLD7', i) for i in range(5)]),
    [('flinch_back', i) for i in range(5)],
    [('flinch_bent', i) for i in range(4)],
    [('flinch_reel', i) for i in range(4)],
    [('shuffle_turn', 0), ('shuffle_turn', 1)],
    [('crouch', 0)] * 3,
    [('shuffle_start', 2)],
    [('grab', i) for i in range(8)],   # (08/11) NO dejarla vacia: rescomp saltea las filas vacias y corre
                                       # los indices de las anims; el soldier se oculta por codigo (enemy.c)
    x2([('run_in', i) for i in range(7)]),
    x2([('OLD16', i) for i in range(13)]),
    x2([('OLD17', i) for i in range(6)]),
    [('walk', 0), ('crouch_to_hop', 2), ('hop_up', 1), ('crouch_to_hop', 2)],
    [('swing', i) for i in range(4)],
    [('high_kick', i) for i in range(5)],
    [('dash', i) for i in range(8)],
    [('wall_spin', 0), ('wall_spin', 1)],
    [('wall_slide_down', i) for i in range(3)],
]
LIFT = {'wall_spin': 12}


def main():
    if not OLD.exists():
        OLD.parent.mkdir(exist_ok=True)
        Image.open(OUT).save(OLD)
    old = np.array(Image.open(OLD))
    src = Image.open(SRC / 'foot_purple_sheet_md.png')
    pal = src.getpalette()[:48]
    assert pal == Image.open(OLD).getpalette()[:48], 'la paleta no es la del juego'
    a = np.array(src)
    m = json.load(open(SRC / 'foot_purple_sheet_md.json'))
    scw, sch, sfx, sfy = m['cell_w'], m['cell_h'], m['feet_x'], m['feet_y']
    ncol = max(len(r) for r in ROWS)
    out = np.zeros((CH * len(ROWS), CW * ncol), np.uint8)
    for r, frames in enumerate(ROWS):
        for c, (name, f) in enumerate(frames):
            if name == 'EMPTY':
                continue
            if name.startswith('OLD'):
                orow = int(name[3:])
                cell = old[orow * OH:(orow + 1) * OH, f * OW:(f + 1) * OW]
                dx, dy = c * CW + ODX, r * CH + ODY
            else:
                sr = m['rows'][name]['row']
                cell = a[sr * sch:(sr + 1) * sch, f * scw:(f + 1) * scw][:, ::-1]
                fx = scw - 1 - sfx
                dx = c * CW + FX - fx
                dy = r * CH + FY - sfy - LIFT.get(name, 0)
            ys, xs = np.where(cell > 0)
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
