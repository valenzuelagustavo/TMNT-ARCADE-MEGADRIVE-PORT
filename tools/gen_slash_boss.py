#!/usr/bin/env python3
# =============================================================================
# gen_slash_boss.py (04/12) -- la GRANADA de Slash (jefe del final de The Sewer, src/slash_boss.c)
# =============================================================================
# El cuerpo de Slash NO se genera: el SPRITE slash_boss lee directo res/sprites/players/slash_new_13x13.png
# (celdas de 104x104, 8 filas: 0 emerge, 1 idle, 2 espada, 3 brazo, 4 bola, 5 caminar, 6 bloqueo, 7 golpeado).
#
# La granada: res/images/lvl_3_sewer/granade.png (arte de Gustavo, UN cuadro de hasta 16x16, con la
# punta hacia arriba) se pasa a la paleta de Slash (PAL3: el SPRITE no trae paleta propia, usa la de la hoja
# de Slash) por color mas cercano y se arma una tira de 4 cuadros de 16x16 girando de a 90 grados.
# Si granade.png no existe se dibuja una granada de PRUEBA (una piña verde) para que el juego compile y se vea algo.
# Salida: res/images/lvl_3_sewer/slash_grenade.png (64x16, 4 cuadros de 2x2 tiles; slash_grenade en level3_1_far.res).
#
# La SOMBRA (slash_shadow.png, 04/12): UNA elipse negra (indice 1 de la paleta de Slash) con dithering TOTAL
# (tablero de ajedrez), en 4 tamanos que se achican con la altura (tira de 4 cuadros de 64x16 = 8x2 tiles).
#
# Uso: python3 tools/gen_slash_boss.py   (necesita Pillow)
# =============================================================================
import os
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SHEET = os.path.join(ROOT, 'res', 'sprites', 'players', 'slash_new_13x13.png')
D = os.path.join(ROOT, 'res', 'images', 'lvl_3_sewer')
CELL = 16


def placeholder():
    """Granada de prueba con indices de la paleta de Slash (1 negro, 2/5/8 verdes, 10 gris, 13 blanco, 15 amarillo)."""
    im = Image.new('P', (CELL, CELL), 0)
    d = ImageDraw.Draw(im)
    d.ellipse((2, 5, 13, 15), fill=5, outline=1)
    for x in (5, 8, 11):                      # cuadricula de la piña
        d.line((x, 6, x, 14), fill=2)
    for y in (8, 11):
        d.line((3, y, 12, y), fill=2)
    d.ellipse((3, 6, 6, 9), fill=8)           # brillo
    d.point((4, 7), fill=13)
    d.rectangle((6, 2, 9, 5), fill=10, outline=1)   # tapa
    d.line((10, 3, 14, 4), fill=1)            # palanca
    d.line((10, 2, 13, 3), fill=10)
    d.point((11, 1), fill=15)                 # anilla
    d.point((12, 1), fill=15)
    return im


def from_art(path, pal):
    src = Image.open(path).convert('RGBA')
    if src.width > CELL or src.height > CELL:
        raise SystemExit('granade.png mide %dx%d: tiene que entrar en %dx%d' % (src.width, src.height, CELL, CELL))
    cols = [(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) for i in range(16)]
    out = Image.new('P', (CELL, CELL), 0)
    ox, oy = (CELL - src.width) // 2, CELL - src.height - (CELL - src.height) // 2
    for y in range(src.height):
        for x in range(src.width):
            r, g, b, a = src.getpixel((x, y))
            if a < 128:
                continue
            best = min(range(1, 16), key=lambda i: (cols[i][0] - r) ** 2 + (cols[i][1] - g) ** 2 + (cols[i][2] - b) ** 2)
            out.putpixel((ox + x, oy + y), best)
    return out


SH_W = 64
SH_H = 16
SH_SIZES = ((58, 12), (48, 10), (38, 8), (28, 6))     # (ancho, alto) de la elipse por cuadro: 0 = en el piso


def shadow_strip(pal):
    strip = Image.new('P', (SH_W * len(SH_SIZES), SH_H), 0)
    strip.putpalette(pal)
    for k, (w, h) in enumerate(SH_SIZES):
        cx, cy = SH_W // 2 - 0.5, SH_H // 2 - 0.5
        for y in range(SH_H):
            for x in range(SH_W):
                dx, dy = (x - cx) / (w / 2.0), (y - cy) / (h / 2.0)
                if dx * dx + dy * dy <= 1.0 and (x + y) % 2 == 0:     # tablero: negro / transparente
                    strip.putpixel((k * SH_W + x, y), 1)
    return strip


def main():
    sheet = Image.open(SHEET)
    assert sheet.mode == 'P'
    pal = sheet.getpalette()
    art = os.path.join(D, 'granade.png')
    base = from_art(art, pal) if os.path.exists(art) else placeholder()
    print('granada:', 'granade.png' if os.path.exists(art) else 'PLACEHOLDER (falta granade.png)')
    strip = Image.new('P', (CELL * 4, CELL), 0)
    strip.putpalette(pal)
    base.putpalette(pal)
    for k in range(4):
        fr = base.rotate(-90 * k, resample=Image.NEAREST)
        strip.paste(fr, (CELL * k, 0))
    strip.save(os.path.join(D, 'slash_grenade.png'), transparency=0)
    print('slash_grenade.png', strip.size)
    sh = shadow_strip(pal)
    sh.save(os.path.join(D, 'slash_shadow.png'), transparency=0)
    print('slash_shadow.png', sh.size)


if __name__ == '__main__':
    main()
