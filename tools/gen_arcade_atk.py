#!/usr/bin/env python3
"""(29/11) Ventanas de golpe del COMBO del arcade, leidas de la ROM (MAME tmnt.zip) con tmnt_rom.py de la
decompilacion tmnt-port 1.0.5 (BSD-3, Sebastian Toyos). Imprime la tabla arcWin[] de res/player.c.
Uso: python3 tools/gen_arcade_atk.py <carpeta tmnt-port-1.0.5> <tmnt.zip>
Cada animacion es una lista de cuadros (time, box de ataque). Un cuadro con attack_depth >= 0 trae
attack_x/y/width/height: el golpe conecta si |x_enemigo - x_tortuga| <= attack_x + attack_width + media anchura del
enemigo, o sea ALCANCE = attack_x + attack_width (desde el centro). Se emite como ventanas {t0,t1,alcance} en ticks
desde el inicio del golpe (cuadros contiguos con el mismo alcance se unen)."""
import sys, struct, os
port, zp = sys.argv[1], sys.argv[2]
sys.path.insert(0, os.path.join(port, 'tools'))
import tmnt_rom as rom
prog = rom.build_program(rom.load_set(zp))
s16 = lambda a: struct.unpack('>h', prog[a:a+2])[0]
u32 = lambda a: struct.unpack('>I', prog[a:a+4])[0]
# nuestro golpe -> estado del arcade (turtle_set_state 0x300+move): A1, A2, KICK, A3, A4
STATE = [0, 2, 6, 1, 4]
NAMES = ['Leo', 'Mike', 'Don', 'Raph']
MOVES = ['A1', 'A2', 'KICK', 'A3', 'A4']
MAXW = 5
print('// {t0, t1, alcance}: ticks desde el inicio del golpe [t0,t1). t1 == 0 = fin de la lista.')
print('#define ARC_WIN_MAX %d' % MAXW)
print('static const AtkWin arcWin[4][ARC_MOVES - 1][ARC_WIN_MAX] = {')
for k in range(4):
    tab = u32(u32(0x208C0 + 4*k) + 12)
    print('    {   // %s' % NAMES[k])
    for mv, st in zip(MOVES, STATE):
        f = u32(tab + 4*st); t = 0; segs = []
        while prog[f] != 0:
            tm = prog[f]; ad = s16(f+8)
            if ad >= 0:
                r = s16(f+10) + s16(f+14)
                if segs and segs[-1][1] == t and segs[-1][2] == r: segs[-1][1] = t + tm
                else: segs.append([t, t + tm, r])
                f += 18
            else:
                f += 10
            t += tm
        assert len(segs) <= MAXW, (NAMES[k], mv, segs)
        cells = ', '.join('{%d,%d,%d}' % tuple(s) for s in segs) + (', ' if segs else '') + ', '.join(['{0,0,0}'] * (MAXW - len(segs)))
        print('        { %s },  // %s (estado %d, %d ticks)' % (cells, mv, st, t))
    print('    },')
print('};')
