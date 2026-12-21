#!/usr/bin/env python3
# =============================================================================
# gen_slash_boss_shadow.py (04/12) -- SOMBRA en la hoja de Slash (jefe del final de The Sewer, src/slash_boss.c)
# =============================================================================
# Pedido de Gustavo: una sombra negra con dithering TOTAL (tablero de ajedrez), de pie a pie (no siempre un circulo),
# al estilo de las sombras de las tortugas: una elipse plana pegada al piso que cubre lo que ocupan los pies de CADA
# cuadro (separacion de las piernas incluida), detras del personaje (solo pisa pixeles transparentes).
#
# Entrada : res/sprites/players/orig/slash_new_13x13_sin_sombra.png  (la hoja de Gustavo SIN sombra; si no existe se
#           crea copiando la hoja actual, asi que correr esto dos veces no apila sombras)
# Salida  : res/sprites/players/slash_new_13x13.png (celdas de 104x104, 8 filas; indice 1 = negro de su paleta)
# Filas con sombra: 1 idle, 2 espada, 3 brazo, 5 caminar, 6 bloqueo, 7 golpeado. SIN sombra: 0 (emerge: ya trae la linea
# del agua) y 4 (la bola: salta y cae; su sombra va aparte, sprite slash_shadow, para que no viaje con ella en el aire).
# El ancho sigue a los pies de cada cuadro (ignorando los blancos/grises: el rastro de la espada y las garras); la altura
# del piso es la MISMA en toda la fila (la mediana de los pies) para que la sombra no lata al caminar.
#
# Uso: python3 tools/gen_slash_boss_shadow.py   (necesita Pillow y numpy)
# =============================================================================
import os
import shutil
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PD = os.path.join(ROOT, 'res', 'sprites', 'players')
OUT = os.path.join(PD, 'slash_new_13x13.png')
SRC = os.path.join(PD, 'orig', 'slash_new_13x13_sin_sombra.png')
PREVIEW = os.path.join(ROOT, 'tools', '_slash_shadow_prev.png')
CW = CH = 104
BLACK = 1
SKIP_COLORS = (10, 13)        # gris y blanco: rastro de la espada / garras
FRAMES = {1: 3, 2: 3, 3: 3, 5: 4, 6: 1, 7: 1}      # fila -> cuadros
FEET_ROWS = 10                # filas de abajo del dibujo que cuentan como "los pies"
PAD = 3                       # px de mas a cada lado de los pies
MIN_W = 22
SH_H = 8                      # alto de la elipse (filas)
SH_UP = 4                     # filas de la elipse por encima del piso (detras de las piernas); el resto, debajo


def main():
    if not os.path.exists(SRC):
        os.makedirs(os.path.dirname(SRC), exist_ok=True)
        shutil.copyfile(OUT, SRC)
        print('backup de la hoja sin sombra:', SRC)
    im = Image.open(SRC)
    assert im.mode == 'P'
    a = np.array(im)
    pal = im.getpalette()
    out = a.copy()
    for r, n in FRAMES.items():
        cells = [a[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW] for c in range(n)]
        bots = []
        for cell in cells:
            ys = np.nonzero((cell != 0).any(1))[0]
            bots.append(int(ys[-1]))
        floor = int(np.median(bots))            # piso de TODA la fila
        for c, cell in enumerate(cells):
            mask = (cell != 0)
            for k in SKIP_COLORS:
                mask &= (cell != k)
            lo = max(0, floor - FEET_ROWS + 1)
            feet = mask[lo:floor + 1]
            xs = np.nonzero(feet.any(0))[0]
            if len(xs) == 0:
                continue
            x0, x1 = int(xs[0]), int(xs[-1])
            w = max(MIN_W, x1 - x0 + 1 + 2 * PAD)
            cx = (x0 + x1) / 2.0
            rx, ry = w / 2.0, SH_H / 2.0
            top = floor - SH_UP + 1
            cy = top + ry - 0.5
            dst = out[r * CH:(r + 1) * CH, c * CW:(c + 1) * CW]
            for y in range(top, min(CH, top + SH_H)):
                dy = (y - cy) / ry
                if abs(dy) > 1:
                    continue
                hw = rx * np.sqrt(max(0.0, 1 - dy * dy))
                for x in range(int(np.floor(cx - hw + 0.5)), int(np.ceil(cx + hw - 0.5)) + 1):
                    if 0 <= x < CW and ((x + y) & 1) == 0 and dst[y, x] == 0:
                        dst[y, x] = BLACK
            print('fila %d cuadro %d: pies x %d..%d piso %d -> sombra %d px' % (r, c, x0, x1, floor, w))
    res = Image.fromarray(out, 'P')
    res.putpalette(pal)
    res.info['transparency'] = 0
    res.save(OUT, transparency=0)
    # vista previa (fondo azul, x2) para mirar el resultado
    rgba = res.convert('RGBA')
    bg = Image.new('RGBA', rgba.size, (60, 90, 160, 255))
    bg.alpha_composite(rgba)
    bg.resize((bg.width * 2, bg.height * 2), Image.NEAREST).save(PREVIEW)
    print('listo:', OUT)


if __name__ == '__main__':
    main()
