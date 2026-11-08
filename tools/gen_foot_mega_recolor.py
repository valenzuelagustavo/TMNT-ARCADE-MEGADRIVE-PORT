# -*- coding: utf-8 -*-
"""
gen_foot_mega_recolor.py (08/11) -- hojas MEGA MODE del martillo, la espada y el cuchillo.
Las hojas del arcade (foot_hammer_gen, foot_soldier_white_gen, foot_soldier_knife_gen)
quedan para el ARCADE MODE. Para el MEGA MODE se las recolorea (mismos cuadros y misma grilla,
solo cambia el indice de color), asi que enemies.res puede declarar las dos con la misma grilla:
  * martillo: en el arcade es naranja; se lo pasa a la gama del Purple con la correspondencia
    naranja->morado sacada de las hojas md de los foot soldiers naranja y morado (mismos cuadros):
    indice 7->3, 9->2, 10->1 (el resto igual).
  * espada y cuchillo: el blanco del arcade es mas claro que el que teniamos (orig/*_antes_arcade).
    Se baja un escalon de gris: 13->14, 12->13 y los blancos (11) del borde de cada mancha -> 12.
Salida: res/sprites/foot_hammer_mega.png, foot_soldier_white_mega.png, foot_soldier_knife_mega.png
Uso: python3 tools/gen_foot_mega_recolor.py
"""
from pathlib import Path
import numpy as np
from PIL import Image
S = Path(__file__).resolve().parent.parent / 'res/sprites'

def save(src, dst, fn):
    im = Image.open(S / src); a = np.array(im); b = fn(a)
    out = Image.fromarray(b.astype(np.uint8), 'P'); out.putpalette(im.getpalette())
    if 'transparency' in im.info: out.info['transparency'] = im.info['transparency']
    out.save(S / dst, transparency=im.info.get('transparency', 0)); print(dst, a.shape)

def hammer(a):
    b = a.copy()
    for o, p in ((7, 3), (9, 2), (10, 1)): b[a == o] = p
    return b

def whites(a):
    b = a.copy()
    w = (a == 11)
    pad = np.pad(w, 1, constant_values=False)
    inner = pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:]
    b[w & ~inner] = 12          # borde de las manchas blancas
    b[a == 12] = 13
    b[a == 13] = 14
    return b

save('foot_hammer_gen.png', 'foot_hammer_mega.png', hammer)
save('foot_soldier_white_gen.png', 'foot_soldier_white_mega.png', whites)
save('foot_soldier_knife_gen.png', 'foot_soldier_knife_mega.png', whites)
