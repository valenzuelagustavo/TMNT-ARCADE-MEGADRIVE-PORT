#!/usr/bin/env python3
"""Agrega la fila 5 ("CPU") a res/images/hud/char_select_badge.png.

El globo "nUP" es una celda de 32x32 por tortuga (4 cuadros) y una fila por jugador.
Esta fila nueva (anim 4) es el globo de la tortuga que maneja la CPU en el co-op CPU:
mismo globo, mismos colores por tortuga, con "CPU" escrito con la misma tipografia
que "UP" (trazo blanco + sombra de color + sombra negra). Se arma a partir de la fila
"1UP", asi que repetirlo da siempre el mismo resultado (idempotente).

Uso: python tools/gen_badge_cpu.py
"""
import os
from PIL import Image

PATH = os.path.join(os.path.dirname(__file__), '..', 'res', 'images', 'hud', 'char_select_badge.png')
im = Image.open(PATH)
assert im.mode == 'P'
pal = im.getpalette()
W = 128
src = im.crop((0, 0, W, 128))          # las 4 filas originales (1UP..4UP)
out = Image.new('P', (W, 160), 0)
out.putpalette(pal)
out.paste(src, (0, 0))
out.info['transparency'] = 0
px = out.load()
base = px

WHITE = 13   # 'd'
# Mascaras (4 de ancho x 6 de alto) de la tipografia del globo; U y P estan sacadas del arte original.
GLYPH = {
    'C': ["0110",
          "1001",
          "1000",
          "1000",
          "1001",
          "0110"],
    'P': ["1110",
          "1001",
          "1001",
          "1110",
          "1000",
          "1000"],
    'U': ["1001",
          "1001",
          "1001",
          "1001",
          "1001",
          "0110"],
}

def draw_text(ox, oy, text, shade, black, setpx):
    mask = set()
    x0 = ox
    for ch in text:
        for gy, row in enumerate(GLYPH[ch]):
            for gx, c in enumerate(row):
                if c == '1':
                    mask.add((x0 + gx, oy + gy))
        x0 += 7                      # paso de letra (igual que "UP" del original)
    s1 = {(x + 1, y) for x, y in mask} - mask
    k = set()
    for x, y in mask:
        for dx, dy in ((2, 0), (0, 1), (1, 1), (2, 1)):
            k.add((x + dx, y + dy))
    k -= mask | s1
    for p in k:  setpx(p, black)
    for p in s1: setpx(p, shade)
    for p in mask: setpx(p, WHITE)

for f in range(4):
    cx = f * 32
    body = px[cx + 4, 8]
    shade = px[cx + 16, 7]
    black = px[cx + 12, 4]           # contorno negro del globo (indice 1)
    oy = 128
    # 1) copiar la fila "1UP"
    for y in range(32):
        for x in range(32):
            px[cx + x, oy + y] = px[cx + x, y]
    def P(x, y, v): px[cx + x, oy + y] = v
    # 2) sacar el numero grande (sobresale arriba del globo) y restaurar el borde superior
    for y in range(0, 3):
        for x in range(8, 13): P(x, y, 0)
    for x in range(8, 13):
        P(x, 3, px[cx + 6, 3]); P(x, 4, px[cx + 6, 4]); P(x, 5, px[cx + 6, 5])
    # 3) vaciar el interior (todo el texto "1UP") dejando el color del cuerpo
    for y in range(6, 13):
        for x in range(3, 28): P(x, y, body)
    for x in range(3, 27):
        if x not in (14, 15): P(x, 13, body)   # 14/15: union con la punta del globo
    # 4) escribir CPU
    draw_text(6, 7, "CPU", shade, black, lambda p, v: P(p[0], p[1], v))

out.save(PATH, optimize=False, transparency=0)
print('ok', out.size)
