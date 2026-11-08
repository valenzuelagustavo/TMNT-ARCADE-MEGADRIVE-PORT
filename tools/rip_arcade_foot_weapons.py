# -*- coding: utf-8 -*-
"""
rip_arcade_foot_weapons.py (08/11) -- foot soldiers con arma, del arcade
Para cada tipo saca (con tools/rip_arcade_foot.py) las animaciones comunes del foot soldier
(con el COLOR del tipo) mas el bloque de animaciones propio del tipo (recorrido en orden desde su
direccion de inicio; cada animacion termina en un tiempo 0 seguido de 0x80+puntero = 6 bytes, u
otro byte = 2 bytes) y sus proyectiles. Despues arma las hojas con gen_foot_sheet_arcade.py.
Tipos (kind del arcade, color): sword 01/7, hammer 02/5, knife 03/7, spear 05/4, axe 07/5, gun 09/5,
boomerang 0B/6 (barehanded + sus animaciones de boomerang).
Uso: python3 tools/rip_arcade_foot_weapons.py [tipo ...]
"""
import json, os, re, subprocess, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
PORT = Path.home() / 'mnt/Gustavo/Downloads/tmnt-port-1.0.5'
ZIP = Path.home() / 'mnt/mame/roms/tmnt.zip'
sys.path.insert(0, str(PORT / 'tools'))
import tmnt_rom as rom, struct
prog = rom.build_program(rom.load_set(str(ZIP)))
def s16(a): return struct.unpack('>h', prog[a:a + 2])[0]
def scan(a, stop):
    out = []
    while a < stop:
        st = a
        if prog[a] == 0 and prog[a + 1] != 0xFF:
            e = a + 10 + (8 if s16(a + 8) >= 0 else 0)
        else:
            while prog[a] != 0: a += 10 + (8 if s16(a + 8) >= 0 else 0)
            e = a + (6 if prog[a + 1] & 0x80 else 2)
        out.append(st); a = e
    return out
LAB = {}
for l in open(PORT / 'src/ram.h'):
    m = re.match(r'#define (\w+)_animation_ADDRESS 0x([0-9A-F]+)u', l)
    if m: LAB[int(m.group(2), 16)] = m.group(1).replace('enemy_', '')
# tipo: (color, inicio, fin, [(direccion de proyectil/objeto, color|None)...])
T = {
 'sword':     (7, 0x055722, 0x055A24, []),
 'hammer':    (5, 0x057B46, 0x057CD6, []),
 'knife':     (7, 0x056F42, 0x057260, []),
 'spear':     (4, 0x055C60, 0x055ECE, []),
 'axe':       (5, 0x0575AA, 0x057806, []),
 'gun':       (5, 0x056A08, 0x056BDA, []),
 'boomerang': (6, 0x055ABE, 0x055C60, []),
}
# los proyectiles (knife_start, spear_start, axe_start, gun_shot_*, boomerang_*) estan dentro de los bloques:
# van con su propio color (null)
PROJ = {'knife_start', 'knife_struck', 'spear_start', 'spear_struck', 'axe_start', 'gun_shot_start',
        'gun_shot_struck', 'gun_shot_burst', 'boomerang_start', 'boomerang_struck'}
def main():
    want = sys.argv[1:] or list(T)
    for name in want:
        col, a, b, _ = T[name]
        adds = []; cur = 'x'; k = 0
        for st in scan(a, b):
            if st in LAB: cur = LAB[st]; k = 0
            nm = cur if k == 0 else '%s_%d' % (cur, k); k += 1
            adds.append([nm, st, None if cur in PROJ else col])
        f = tempfile.NamedTemporaryFile('w', suffix='.json', delete=False); json.dump(adds, f); f.close()
        out = ROOT / 'res/images/rip_arcade' / ('foot_' + name)
        env = dict(os.environ, FOOT_COL=str(col), FOOT_NAME=name, FOOT_ADD=f.name)
        subprocess.run([sys.executable, str(ROOT / 'tools/rip_arcade_foot.py'), str(out), str(PORT), str(ZIP)], env=env, check=True,
                       stdout=subprocess.DEVNULL)
        r = subprocess.run([sys.executable, str(ROOT / 'tools/gen_foot_sheet_arcade.py'), name], capture_output=True, text=True)
        print(name, len(adds), 'anims propias;', r.stdout.strip().splitlines()[-2] if r.stdout else r.stderr[-300:])
if __name__ == '__main__':
    main()
