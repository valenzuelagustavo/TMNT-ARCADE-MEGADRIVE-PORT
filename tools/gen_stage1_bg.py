#!/usr/bin/env python3
"""Convierte el BG nuevo del 1-1 (STAGE 1 NEW.png de Gustavo) al formato del juego y
reindexa door_lvl_1 / ascensor_door (comparten PAL0 con el fondo).

uso: gen_stage1_bg.py NEW.png res_dir_out [res_dir_in_sprites]
(OJO: door_lvl_1.png y ascensor_door.png del repo YA estan reindexados; para volver a correr el paso de
los sprites hay que partir de las versiones anteriores a 09/12, que estan en git)
 - NEW.png: 1376x239; las 15 filas de arriba son una tira de paleta + transparencia (se recortan)
 - indice 0 de la paleta nueva es magenta transparente: en MD el 0 es el backdrop (VDP_setBackgroundColor(0)),
   asi que se pone (94,0,10), el rojo oscuro de siempre, para que los contraescalones se vean igual.
"""
import sys, os
from PIL import Image
import numpy as np

src, out = sys.argv[1], sys.argv[2]
sprin = sys.argv[3] if len(sys.argv) > 3 else out
im = Image.open(src)
assert im.mode == 'P' and im.size == (1376, 239), (im.mode, im.size)
a = np.array(im)[15:239]
assert a.shape == (224, 1376)
assert a.max() <= 15
p = im.getpalette()
pal = [tuple(p[i*3:i*3+3]) for i in range(16)]
pal[0] = (94, 0, 10)

def save(arr, path):
    o = Image.fromarray(arr.astype(np.uint8), 'P')
    flat = []
    for c in pal: flat += list(c)
    o.putpalette(flat + [0]*(768-len(flat)))
    o.save(path, bits=4, optimize=False)

os.makedirs(out + '/images/lvl_1_scene', exist_ok=True)
save(a, out + '/images/lvl_1_scene/Stage-1_NUEVO_15-CORES.png')

# mapa viejo -> nuevo (por color exacto; los grises 102/74 -> los verdes grisaceos mas cercanos)
M = {0: 0, 4: 1, 5: 2, 7: 3, 6: 4, 10: 5, 8: 6, 9: 7, 1: 8, 2: 9, 11: 10, 12: 12, 13: 13, 14: 15}
os.makedirs(out + '/sprites', exist_ok=True)
for f in ('door_lvl_1.png', 'ascensor_door.png'):
    s = Image.open(sprin + '/sprites/' + f)
    arr = np.array(s)
    lut = np.zeros(256, np.uint8)
    for k, v in M.items(): lut[k] = v
    used = set(np.unique(arr).tolist())
    assert used <= set(M), (f, used - set(M))
    save(lut[arr], out + '/sprites/' + f)
print('ok')
