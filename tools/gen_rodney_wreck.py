# -*- coding: utf-8 -*-
"""
gen_rodney_wreck.py (08/11) -- la explosion de Rodney (fila 11 de res/sprites/robot_whip.png) como la del arcade.
En la ROM (enemy_rodney_destroyed_fall -> animacion 0x5879E) el robot caido NO cambia de color: sus sprites
llevan siempre la paleta 0x9C (ojo y rueda AZULES) y la explosion son sprites aparte (cuadros 0x1B80.., col 0xF)
que se suman, 9 cuadros de 2 ticks. La hoja del port tenia 3 cuadros de explosion con el cuerpo ya recoloreado
(ojo y rueda en magenta). Esto deja el cuadro 0 (el robot en el aire) y reemplaza los cuadros 1.. por los 9 de la
ROM, pasados a la paleta de la hoja (la del foot blanco, PAL3).
  python3 tools/gen_rodney_wreck.py [--port=DIR] [--zip=ROM]
El origen de la ROM (los pies) cae en x=32, y=72 de cada celda de 184x80 (la explosion mide 64 y el cuerpo del
port va centrado en x=28: 4 px de diferencia).
"""
import sys, shutil
from pathlib import Path
import numpy as np
from PIL import Image
HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
src = open(HERE / 'rip_arcade.py', encoding='utf-8').read()
opts = [a for a in sys.argv[1:] if a.startswith('--')]
sys.argv = ['rip_arcade.py', 'x', 'x', '5', '-1'] + opts
exec(src[:src.index('out=Path(args[0])')])
pals = sprite_palettes(5)
SHEET = ROOT / 'res/sprites/robot_whip.png'
ORIG = ROOT / 'res/sprites/orig/robot_whip_antes_wreck.png'
if not ORIG.exists():
    ORIG.parent.mkdir(exist_ok=True)
    shutil.copy(SHEET, ORIG)
im = Image.open(ORIG)
pal = im.getpalette()
fp = [tuple(pal[i * 3:i * 3 + 3]) for i in range(16)]
a = np.array(im)
CW, CH, ROW = 184, 80, 11
OX, OY = 32, 72
cache = {}
def idx(rgb):
    if rgb not in cache:
        cache[rgb] = min(range(1, 16), key=lambda j: sum((u - v) ** 2 for u, v in zip(fp[j], rgb)))
    return cache[rgb]
frames = frames_of(0x5879E)
assert len(frames) == 9, len(frames)
a[ROW * CH:(ROW + 1) * CH, CW:] = 0                      # fuera los cuadros viejos (queda el 0)
for k, (fa, t) in enumerate(frames):
    c = Image.new('RGBA', (320, 320), (0, 0, 0, 0))
    draw_frame(fa, -1, pals, c, 160, 240)
    cell = np.array(c.crop((160 - OX, 240 - OY, 160 - OX + CW, 240 - OY + CH)))
    out = np.zeros((CH, CW), np.uint8)
    for y in range(CH):
        for x in range(CW):
            if cell[y, x, 3] >= 128:
                out[y, x] = idx(tuple(int(v) for v in cell[y, x, :3]))
    a[ROW * CH:(ROW + 1) * CH, (k + 1) * CW:(k + 2) * CW] = out
o = Image.fromarray(a, 'P')
o.putpalette(pal)
o.save(SHEET)
print('listo: fila 11 = cuadro 0 + 9 de la ROM (2 ticks c/u)')
