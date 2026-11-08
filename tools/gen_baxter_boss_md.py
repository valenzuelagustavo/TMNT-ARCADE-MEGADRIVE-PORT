# =============================================================================
# gen_baxter_boss_md.py (08/11) -- hoja de la nave de BAXTER con los cuadros del arcade
# Lee res/images/rip_arcade/baxter/ (tools/rip_arcade_stockman.py) y arma
# res/sprites/baxter_boss.png en la paleta de Baxter que ya tiene el PNG (la comparten las
# ratas y la explosion, PAL3): cada color del arcade pasa al mas cercano de esa paleta.
# Celda 64x72, pies (origen del objeto) en (32, 52). Filas (4 cuadros las dos primeras):
#   0 vuela (4 cuadros unicos: la secuencia del arcade es 0 1 2 3 2 3 2 3 a 3 ticks)
#   1 suelta el Mouser (0 1 2 1 2 3 0: 3,4,4,4,4,3,3 ticks)
#   2 golpeado (0 = destello rojo 8 ticks, 1 = normal)
# El arte del arcade mira como esta (no se espeja). Uso: python3 tools/gen_baxter_boss_md.py
# =============================================================================
import json, os
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
A = os.path.join(ROOT, 'res/images/rip_arcade/baxter')
DST = os.path.join(ROOT, 'res/sprites/baxter_boss.png')
BAK = os.path.join(ROOT, 'res/sprites/orig/baxter_boss_antes_arcade.png')
ROWS = [('fly', 4), ('drop', 4), ('hurt', 2)]
j = json.load(open(os.path.join(A, 'baxter_anims.json')))
cw, ch = j['fly']['cell_w'], j['fly']['cell_h']
ref = Image.open(DST)
if not os.path.exists(BAK):
    os.makedirs(os.path.dirname(BAK), exist_ok=True)
    ref.save(BAK)
pal = np.array(ref.getpalette()[:48], np.int32).reshape(-1, 3)
sheet = np.zeros((len(ROWS) * ch, 4 * cw), np.uint8)
for r, (name, n) in enumerate(ROWS):
    im = np.array(Image.open(os.path.join(A, 'baxter_%s.png' % name)).convert('RGBA'))
    for f in range(n):
        cell = im[:, f * cw:(f + 1) * cw]
        for y in range(ch):
            for x in range(cw):
                R, G, B, a = (int(v) for v in cell[y, x])
                if a < 128: continue
                d = ((pal[1:] - np.array([R, G, B])) ** 2).sum(1)
                sheet[r * ch + y, f * cw + x] = 1 + int(np.argmin(d))
o = Image.fromarray(sheet, 'P'); o.putpalette(ref.getpalette()); o.info['transparency'] = 0
o.save(DST, transparency=0, bits=4)
print('baxter_boss.png %dx%d celda %dx%d' % (sheet.shape[1], sheet.shape[0], cw, ch))
