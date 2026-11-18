#!/usr/bin/env python3
# =============================================================================
# gen_krang_flame.py (18/11) -- el "fueguito" de la cabeza de Krang (arcade)
# =============================================================================
# Entrada : res/sprites/krang_flame_src.png (64x64 RGBA, arte del artista: dos
#           frames de llama arriba y dos domos rosas abajo -- los domos no se usan)
# Salida  : res/sprites/krang_flame_gen.png  64x32 indexado en la paleta de
#           krang_head (PAL2), dos frames de 32x32:
#             frame 0: llama ancha (30x29)     frame 1: llama fina (18x32)
#           Cada llama va centrada en X y pegada ARRIBA de su celda: el borde
#           superior (la parte ancha) queda justo bajo la cabeza.
# Colores : cada color del arte pasa al indice mas cercano de la paleta de
#           Krang (RGB) -- blanco/amarillo/naranja/salmon/rojo salen solos.
# Uso     : python3 tools/gen_krang_flame.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPR = os.path.join(ROOT, 'res', 'sprites')

# (x0, y0, x1, y1) de cada llama dentro del arte original
BOXES = [(1, 0, 31, 29), (39, 0, 57, 32)]


def main():
    src = np.array(Image.open(os.path.join(SPR, 'krang_flame_src.png')).convert('RGBA'))
    pal = Image.open(os.path.join(SPR, 'krang_head_gen.png')).getpalette()[:48]
    pal_rgb = np.array(pal, np.int32).reshape(16, 3)
    out = np.zeros((32, 64), np.uint8)
    for f, (x0, y0, x1, y1) in enumerate(BOXES):
        crop = src[y0:y1, x0:x1]
        h, w = crop.shape[:2]
        ox = f * 32 + (32 - w) // 2
        for y in range(h):
            for x in range(w):
                r, g, b, a = (int(v) for v in crop[y, x])
                if a < 128:
                    continue
                d = ((pal_rgb[1:] - (r, g, b)) ** 2).sum(axis=1)
                out[y, ox + x] = 1 + int(d.argmin())
    im = Image.fromarray(out, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    path = os.path.join(SPR, 'krang_flame_gen.png')
    im.save(path, transparency=0)
    print('krang_flame_gen.png 64x32, indices usados:', sorted(set(out.flatten().tolist())))


if __name__ == '__main__':
    main()
