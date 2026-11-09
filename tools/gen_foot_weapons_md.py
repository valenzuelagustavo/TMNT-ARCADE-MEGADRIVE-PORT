# -*- coding: utf-8 -*-
"""
gen_foot_weapons_md.py (08/11) -- hojas del juego de los foot soldiers con arma, con los cuadros del ARCADE
Parte de foot_<tipo>_sheet_md.png (tools/rip_arcade_foot_weapons.py + tools/gen_foot_sheet_arcade.py --pal),
elige los cuadros de cada fila del juego (SPEC), los ESPEJA (el arcade mira a la izquierda, el juego a la
derecha) y los acomoda en celdas parejas con los pies en (W/2, FY). Imprime el tamano de celda y los pies.
Uso: python3 tools/gen_foot_weapons_md.py [tipo ...]   (white knife yellow gun fan hammer spear)
"""
import json, sys
from pathlib import Path
import numpy as np
from PIL import Image
ROOT = Path(__file__).resolve().parent.parent
A = ROOT / 'res/images/rip_arcade'
S = ROOT / 'res/sprites'
R = lambda n, *f: (n, list(f))
def seq(n, a, b=None): return [(n, i) for i in range(a, (b if b is not None else a) + 1)]
def fr(*items):
    out = []
    for it in items: out += it if isinstance(it, list) else [it]
    return out
SPEC = {
 # tipo: (carpeta del arcade, archivo de salida, filas)
 'white': ('sword', 'foot_soldier_white_gen.png', [
    seq('sword_ready', 0),                                             # 0 IDLE
    seq('sword_soldier', 0, 4),                                        # 1 WALK (5f, igual que antes)
    seq('sword_soldier_1', 0, 7),                                      # 2 WALK_UP
    seq('low_slash_sword', 0, 4),                                      # 3 SLASH_LONG: tajo bajo / estocada (5f x 4 ticks)
    seq('slash_sword', 0, 4),                                          # 4 SLASH_MID: tajo (5f x 4 ticks)
    seq('jump_slash_sword', 0, 2),                                     # 5 (sin uso: era SLASH_MID2)
    fr(seq('leaping_slash_sword_start', 0, 1), seq('leaping_slash_sword_leap', 0, 2)),   # 6 JUMP
    [('leaping_slash_sword_leap', 3), ('leaping_slash_sword_fly', 0)], # 7 AIR_SLASH
    seq('flinch_back_sword', 0, 3),                                    # 8 HIT
    [('die', 1), ('die', 3), ('die', 5), ('die', 8)],                  # 9 EXPLODE
    [('crouch', 0), ('jump_kick', 0), ('jump_kick', 1), ('jump_kick', 2)],  # 10 KICK
    seq('flinch_reel_sword', 0, 3),                                    # 11
 ]),
 'knife': ('knife', 'foot_soldier_knife_gen.png', [
    seq('knife_soldier_6', 0),                                         # 0 IDLE
    seq('knife_soldier', 0, 7),                                        # 1 WALK
    seq('knife_soldier_1', 0, 7),                                      # 2 WALK_UP
    seq('throw_knife', 0, 5),                                          # 3 THROW (6f x 5 = 30 ~ 31 cuadros)
    seq('knife_stab', 0, 2),                                           # 4 STAB
    seq('high_kick_knife', 0, 4),                                      # 5 KICK: patada alta (5f)
    seq('flinch_back_knife', 0, 3),                                    # 6 HIT
    [('die', 1), ('die', 3), ('die', 5), ('die', 8)],                  # 7 EXPLODE
    [('knife_crouch', 0)] + seq('jump_kick_knife', 0, 2),              # 8 FLYKICK
    seq('flinch_bent_knife', 0, 3),                                    # 9
 ]),
 'yellow': ('boomerang', 'Foot_Soldier_Yellow_boomerang.png', [
    seq('walk', 0),                                                    # 0 IDLE
    fr(seq('boomerang_throw_wind_up', 0, 4), seq('boomerang_throw_aim', 1, 4)),  # 1 THROW (9f)
    seq('boomerang_throw_wait', 0),                                    # 2 GUARD
    seq('walk', 0, 4),                                                 # 3 WALK (5f)
    seq('walk', 0, 3),                                                 # 4 WALK_UP (4f)
    [('die', 0), ('die', 2), ('die', 4), ('die', 6), ('die', 7), ('die', 8)],   # 5 EXPLODE (6f)
    seq('flinch_back', 1),                                             # 6 HIT_1
    seq('flinch_bent', 1),                                             # 7 HIT_2
    seq('flinch_reel', 1),                                             # 8 HIT_3
    seq('jab', 0, 3),                                                  # 9 JAB (arcade, igual que el naranja)
    seq('chop', 0, 3),                                                 # 10 CHOP
    seq('swing', 0, 3),                                                # 11 SWING
    seq('high_kick', 0, 4),                                            # 12 HIGHKICK (5f)
    [('crouch', 0)] + seq('jump_kick', 0, 2),                          # 13 KICK (agachado + patada voladora)
    seq('flinch_back', 0, 3),                                          # 9
 ]),
 'gun': ('gun', 'foot_gun_gen.png', [
    seq('gun_soldier', 0),                                             # 0 IDLE
    seq('gun_soldier', 0, 6),                                          # 1 WALK (7f)
    seq('gun_soldier_1', 0, 7),                                        # 2 WALK_UP
    seq('shoot_gun', 0, 3) + [('gun_crouch_walk', 0)],                 # 3 SHOOT (4 cuadros que giran + agachado final)
    seq('gun_swing', 0, 4),                                            # 4 BUTT (pega en el 4to)
    seq('flinch_back_gun', 0),                                         # 5 HIT
    [('die', 1), ('die', 3), ('die', 5), ('die', 7), ('die', 8)],      # 6 EXPLODE (5f)
    fr(seq('shuffle_step', 0, 3), seq('shuffle_turn', 0, 1)),          # 7 TAUNT
    seq('flinch_bent_gun', 0, 3),                                      # 8
 ]),
 # (09/11) el del ABANICO (kind 07; en la ROM y en rip_arcade se llama 'axe'): mismas filas que el fusil
 # (FAN_ANIM_* = GUN_ANIM_* en enemy.h) para reusar su codigo; tira 3 ondas (foot_fan_fx).
 'fan': ('axe', 'foot_fan_gen.png', [
    seq('axe_soldier', 0),                                             # 0 IDLE
    seq('axe_soldier', 0, 7),                                          # 1 WALK
    seq('axe_soldier_1', 0, 7),                                        # 2 WALK_UP
    seq('throw_axes', 0, 4) + [('axe_crouch_walk', 0)],                # 3 THROW (5f + agachado final)
    seq('high_kick_axe', 0, 4),                                        # 4 KICK (patada alta)
    seq('flinch_back_axe', 0),                                         # 5 HIT
    [('die', 1), ('die', 3), ('die', 5), ('die', 7), ('die', 8)],      # 6 EXPLODE (5f)
    fr(seq('shuffle_step', 0, 3), seq('shuffle_turn', 0, 1)),          # 7 TAUNT
    seq('flinch_bent_axe', 0, 3),                                      # 8
 ]),
 'hammer': ('hammer', 'foot_hammer_gen.png', [
    seq('hammer_soldier', 0),                                          # 0 IDLE
    seq('hammer_soldier', 0, 7),                                       # 1 WALK
    seq('hammer_soldier_1', 0, 7),                                     # 2 WALK_UP
    [('smash_hammer', i) for i in (0, 1, 2, 3, 4, 6)],                 # 3 SWING (6f, pega en 4to y 5to)
    seq('flinch_back_hammer', 0, 2),                                   # 4 HIT
    seq('die', 0, 8),                                                  # 5 EXPLODE (9f, 4 ticks a mano)
    seq('flinch_bent_hammer', 0, 3),                                   # 6
 ]),
 'spear': ('spear', 'foot_spear_gen.png', [
    seq('spear_soldier', 0),                                           # 0 IDLE
    seq('spear_soldier', 0, 7),                                        # 1 WALK
    seq('spear_soldier_1', 0, 7),                                      # 2 WALK_UP
    [('spear_thrust', i) for i in (0, 1, 2, 2, 1)],                    # 3 THRUST (pega en el 3ro y 4to)
    [('spear_throw', i) for i in (0, 0, 1, 2, 3, 4)],                  # 4 THROW (sale al empezar el 4to)
    seq('flinch_back_spear', 0),                                       # 5 HIT
    seq('die', 0, 8),                                                  # 6 EXPLODE (9f, 4 ticks a mano)
    seq('flinch_bent_spear', 0, 3),                                    # 7
 ]),
}
def load(folder):
    j = json.load(open(A / ('foot_%s/foot_%s_sheet_md.json' % (folder, folder))))
    im = Image.open(A / ('foot_%s/foot_%s_sheet_md.png' % (folder, folder)))
    p = im.getpalette()[:48]; im.info['transparency'] = 0
    return j, im, p
def cell(j, im, row, f):
    cw, ch = j['cell_w'], j['cell_h']; r = j['rows'][row]['row']
    return im.crop((f * cw, r * ch, (f + 1) * cw, (r + 1) * ch))
def main():
    for t in (sys.argv[1:] or list(SPEC)):
        folder, out, rows = SPEC[t]
        j, im, pal = load(folder)
        frames = []
        for r in rows:
            frames.append([cell(j, im, n, f).transpose(Image.FLIP_LEFT_RIGHT) for n, f in r])
        fx, fy = j['feet_x'], j['feet_y']; ext = top = bot = 0
        for r in frames:
            for c in r:
                a = np.array(c.convert('RGBA'))[:, :, 3]
                if not a.any(): continue
                ys, xs = np.nonzero(a)
                ext = max(ext, fx - xs.min(), xs.max() + 1 - (j['cell_w'] - fx) + (j['cell_w'] - fx) - fx + fx - fx if False else max(fx - xs.min(), xs.max() + 1 - fx))
                top = max(top, fy - ys.min()); bot = max(bot, ys.max() + 1 - fy)
        W = (2 * ext + 7) // 8 * 8; FY = (top + 7) // 8 * 8; H = FY + (bot + 7) // 8 * 8
        cols = max(len(r) for r in frames)
        sheet = Image.new('P', (W * cols, H * len(frames)), 0)
        sheet.putpalette(pal + [0] * (768 - len(pal)))
        for ri, r in enumerate(frames):
            for ci, c in enumerate(r):
                box = (fx - W // 2, fy - FY, fx - W // 2 + W, fy - FY + H)
                sheet.paste(c.crop(box), (ci * W, ri * H))
        # backup de la hoja vieja
        dst = S / out; bk = S / 'orig' / (dst.stem + '_antes_arcade.png')
        bk.parent.mkdir(exist_ok=True)
        if dst.exists() and not bk.exists(): bk.write_bytes(dst.read_bytes())
        sheet.info['transparency'] = 0
        sheet.save(dst, transparency=0, bits=4)
        print('%-7s %-34s celda %dx%d  pies (%d,%d)  filas %d  cols %d  frames/fila %s' % (
            t, out, W, H, W // 2, FY, len(frames), cols, [len(r) for r in frames]))
if __name__ == '__main__':
    main()
