#!/usr/bin/env python3
# =============================================================================
# gen_sgdk_logo_shine.py (26/11) -- logo de SGDK con el resplandor del logo de SEGA
# =============================================================================
# Entrada (arte de Gustavo, NO se toca):
#     res/images/title_scene/sgdk_logo.png    120x58, 8 colores (el logo quieto)
# Salida (la que compila rescomp):
#     res/sprites/sgdk_logo_shine_gen.png     1440x32: 15 cuadros de 96x32
#     (tambien una vista previa animada en out/sgdk_logo_shine_preview.gif)
#
# COMO ES EL EFECTO DEL LOGO DE SEGA (analizado cuadro a cuadro en
# res/sprites/logo_sega_14_5.png): es una ROTACION DE PALETA. Cada franja
# diagonal de las letras recorre siempre el mismo ciclo de 6 colores
#     azul oscuro (0,0,144) -> azul (0,0,216) -> NEGRO (la raya diagonal) ->
#     azul medio (0,72,216) -> (0,108,176) -> celeste (0,144,216) -> vuelta
# con un paso por cuadro; como franjas vecinas estan a un paso de distancia en
# el ciclo (se verifico: en el SEGA y en el SGDK casi todos los saltos de color
# entre pixeles vecinos son de +-1 en el ciclo), el resultado es una raya negra
# y un brillo que "viajan" por las letras. El celeste ademas destella
# (0,180,216) / (0,219,255) a mitad de camino. El contorno blanco pasa por
# gris (176,180,176) los 2 primeros cuadros del resplandor.
#
# Los 15 cuadros copian la estructura del SEGA:
#     0     silueta negra
#     1     contorno gris oscuro sobre relleno negro
#     2-3   relleno azul oscuro (las franjas claras se encienden de a poco),
#           contorno azul, la raya negra ya marcada
#     4-14  el ciclo girando, termina EXACTO en el logo de Gustavo (cuadro 14 =
#           sgdk_logo.png), asi que la escena puede dejarlo ahi.
#
# Para poder usar la MISMA PALETA que el logo de SEGA (PAL0 de la intro) los
# cuadros se indexan con la paleta de res/sprites/logo_sega_14_5.png (16
# colores; incluye los destellos). Los colores del logo de Gustavo estan todos
# en ella.
#
# Celda de 96x32 (12x4 tiles): el dibujo (91x31 px) queda en x 2..92, y 1..31.
#
# Uso:  python3 tools/gen_sgdk_logo_shine.py
# =============================================================================
import os
import sys

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "res", "images", "title_scene", "sgdk_logo.png")
PAL_SRC = os.path.join(ROOT, "res", "sprites", "logo_sega_14_5.png")
DST = os.path.join(ROOT, "res", "sprites", "sgdk_logo_shine_gen.png")
GIF = os.path.join(ROOT, "out", "sgdk_logo_shine_preview.gif")

CROP = (14, 15, 110, 47)        # x0, y0, x1, y1 del recorte (96x32)
FRAMES = 15
LOOP0 = 4                       # primer cuadro del ciclo girando
OUTLINE = (216, 216, 216)       # el contorno (y los huecos) del logo de Gustavo

CYCLE = [(0, 0, 144), (0, 0, 216), (32, 36, 32), (0, 72, 216), (0, 108, 176), (0, 144, 216)]
BLACK_POS = 2                   # posicion de la raya negra en el ciclo
BRIGHT_POS = 5                  # el celeste: el que destella
# destello del celeste, por cuadro (colores de la paleta del SEGA); el cuadro 14 vuelve al celeste normal
GLINT = {4: (0, 144, 216), 5: (0, 130, 231), 6: (0, 180, 216), 7: (0, 219, 255), 8: (0, 219, 255),
         9: (0, 180, 216), 10: (0, 130, 231), 11: (0, 144, 216), 12: (0, 130, 231), 13: (0, 144, 216),
         14: (0, 144, 216)}
# fundido de entrada (colores de la paleta del SEGA)
F_BLACK = (32, 36, 32)          # idx 2 de la paleta del SEGA = el gris casi negro
F_DARK = (0, 0, 104)
F_DARK2 = (0, 72, 104)
F_OUT_BLUE = (0, 108, 176)
F_OUT_GREY = (176, 180, 176)
WHITE = (216, 216, 216)


def main():
    sg = Image.open(SRC)
    if sg.mode != "P":
        sys.exit("El logo de SGDK tiene que ser indexado")
    a = np.asarray(sg)
    sp = np.array(sg.getpalette()[:24]).reshape(8, 3)
    rgb = sp[a]
    art = a != 0
    x0, y0, x1, y1 = CROP
    ys, xs = np.nonzero(art)
    if xs.min() < x0 or xs.max() >= x1 or ys.min() < y0 or ys.max() >= y1:
        sys.exit("El dibujo no entra en el recorte %s (bbox x %d..%d, y %d..%d)"
                 % (CROP, xs.min(), xs.max(), ys.min(), ys.max()))
    rgb = rgb[y0:y1, x0:x1]
    art = art[y0:y1, x0:x1]
    h, w = art.shape

    pos = {c: i for i, c in enumerate(CYCLE)}
    outline = np.zeros((h, w), bool)
    ph = np.full((h, w), -1, np.int32)          # posicion en el ciclo de cada pixel de relleno
    for y in range(h):
        for x in range(w):
            if not art[y, x]:
                continue
            c = tuple(int(v) for v in rgb[y, x])
            if c == OUTLINE:
                outline[y, x] = True
            elif c in pos:
                ph[y, x] = pos[c]
            else:
                sys.exit("Color %s en (%d,%d) fuera del ciclo del resplandor" % (c, x, y))

    # paleta de salida = la del logo de SEGA
    ref = Image.open(PAL_SRC)
    rp = np.array(ref.getpalette()[:48]).reshape(16, 3)
    idx_of = {}
    for j in range(15, 1, -1):                    # 0 y 1 son negros: el 0 es el transparente
        idx_of[tuple(int(v) for v in rp[j])] = j
    idx_of.setdefault((0, 0, 0), 1)

    def put(frame, mask, col):
        if col not in idx_of:
            sys.exit("El color %s no esta en la paleta del SEGA" % (col,))
        frame[mask] = idx_of[col]

    fill = art & ~outline
    slash = fill & (ph == BLACK_POS)
    light = fill & np.isin(ph, (3, 4, 5))
    frames = []
    for t in range(FRAMES):
        f = np.zeros((h, w), np.uint8)
        if t == 0:
            f[art] = 1                            # silueta negra
        elif t == 1:
            f[fill] = 1
            put(f, outline, F_BLACK)
        elif t in (2, 3):
            put(f, fill, F_DARK)
            if t == 3:
                put(f, light, F_DARK2)
            put(f, slash, F_BLACK)
            put(f, outline, F_OUT_BLUE)
        else:
            put(f, outline, F_OUT_GREY if t < LOOP0 + 2 else WHITE)
            p = (ph - (FRAMES - 1 - t)) % 6       # el cuadro 14 = el logo de Gustavo
            for k in range(6):
                col = CYCLE[k]
                if k == BRIGHT_POS:
                    col = GLINT[t]
                put(f, fill & (p == k), col)
        frames.append(f)

    # el ultimo cuadro tiene que ser el logo de Gustavo, pixel por pixel
    last = frames[-1]
    for y in range(h):
        for x in range(w):
            if art[y, x]:
                want = tuple(int(v) for v in rgb[y, x])
                got = tuple(int(v) for v in rp[last[y, x]])
                if got != want:
                    sys.exit("El cuadro 14 no coincide con sgdk_logo.png en (%d,%d): %s vs %s"
                             % (x, y, got, want))

    sheet = np.zeros((h, w * FRAMES), np.uint8)
    for t, f in enumerate(frames):
        sheet[:, t * w:(t + 1) * w] = f
    img = Image.fromarray(sheet, "P")
    img.putpalette(ref.getpalette())
    img.save(DST, transparency=0)
    print("%s  %dx%d  (%d cuadros de %dx%d)" % (os.path.basename(DST), sheet.shape[1], h, FRAMES, w, h))

    os.makedirs(os.path.dirname(GIF), exist_ok=True)
    pal = rp.astype(np.uint8)
    ims = []
    for f in frames:
        rgbf = pal[f]
        rgbf[f == 0] = (0, 0, 0)
        ims.append(Image.fromarray(rgbf, "RGB").resize((w * 4, h * 4), Image.NEAREST))
    ims[0].save(GIF, save_all=True, append_images=ims[1:], duration=[67] * (FRAMES - 1) + [900], loop=0)
    print("vista previa:", GIF)


if __name__ == "__main__":
    main()
