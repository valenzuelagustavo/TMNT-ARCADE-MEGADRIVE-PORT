# -*- coding: utf-8 -*-
"""
sync_white_wall_rows.py (09/11) -- lleva a la hoja del ARCADE del foot soldier blanco lo que se dibujo
a mano en la hoja MEGA (foot_soldier_white_mega.png):
  * fila 9 (muerte): 6 cuadros en vez de 4 (se sumaron dos explosiones; el aro punteado paso al final);
  * fila 12 (NUEVA, WHITE_ANIM_WALL): 2 cuadros, de espaldas contra la pared / el borde de la pantalla.
La hoja mega es el recoloreo de la del arcade (gen_foot_mega_recolor.py: 11 borde->12, 12->13, 13->14),
asi que el camino inverso (12->11, 13->12, 14->13) es exacto. Tambien limpia 12 pixeles sueltos que
quedaron arriba de la celda 4 de la fila 10.
Uso: python3 tools/sync_white_wall_rows.py     (despues, gen_foot_mega_recolor.py deja todo coherente)
"""
from pathlib import Path
import numpy as np
from PIL import Image
S = Path(__file__).resolve().parent.parent / 'res/sprites'
CW, CH = 152, 96
g = Image.open(S / 'foot_soldier_white_gen.png'); m = Image.open(S / 'foot_soldier_white_mega.png')
ga, ma = np.array(g), np.array(m)
ma[10 * CH:10 * CH + CH, 4 * CW:5 * CW] = 0            # pixeles sueltos
inv = ma.copy()
inv[ma == 12] = 11; inv[ma == 13] = 12; inv[ma == 14] = 13
rows = ma.shape[0] // CH
out = np.zeros((rows * CH, ga.shape[1]), np.uint8)
out[:ga.shape[0]] = ga
out[9 * CH:10 * CH] = inv[9 * CH:10 * CH]
out[12 * CH:13 * CH] = inv[12 * CH:13 * CH]
def save(a, p, ref):
    im = Image.fromarray(a, 'P'); im.putpalette(ref.getpalette())
    im.save(p, transparency=ref.info.get('transparency', 0))
save(out, S / 'foot_soldier_white_gen.png', g)
save(ma, S / 'foot_soldier_white_mega.png', m)
print('gen', out.shape, 'mega', ma.shape)
