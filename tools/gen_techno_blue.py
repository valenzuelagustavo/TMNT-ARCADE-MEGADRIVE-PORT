#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# =============================================================================
# gen_techno_blue.py (13/12) -- las dos zonas azules del principio del Technodrome (8-1) pasan al indice 12
# =============================================================================
# El artista dejo dos mascaras en res/images/lvl_8_techno/ con los pixeles azules que tendrian que animarse:
#   asst_blue_1.png  (47x18)  en (49, 110)   el foso azul plano de la izquierda
#   asset_blue_2.png (107x19) en (272, 119)  el trapecio azul rayado del piso
# (indice 1 de cada PNG = pixel a animar). En el mapa esos pixeles son el indice 2 de la paleta (#001063), el mismo azul
# oscuro que usan otros 17 mil pixeles del mapa (el techo, etc.), asi que no se podia animar sin tocar todo lo demas.
# Como el juego ya anima la paleta del mapa (level8_1.c, techPalStep) y el indice 12 (azul #007BAD, ~2.300 px casi todos
# en el pozo del final) late a contramano del rojo, los pixeles de las mascaras se repintan al indice 12 y se animan
# con la rampa que ya existe: no hace falta tocar el codigo ni cargar sprites.
#
# Entrada y salida: techno_map.bin / techno_tiles.bin (los que deja gen_level8_1.py + gen_techno_door.py); despues
# vuelve a empaquetar techno_blocks.bin / techno_bidx.bin (pack_techno_map.py).
# Idempotente: si los pixeles ya estan en 12 no hace nada. Solo agrega tiles NUEVOS (los viejos quedan: otras celdas
# del mapa pueden usarlos). Uso: python3 tools/gen_techno_blue.py   (gen_level8_1.py ya lo llama)
# =============================================================================
import os
import struct
import sys

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_8_techno')
W, H = 584, 352
SRC_IDX = 2          # #001063 en pal_techno
DST_IDX = 12         # #007BAD: el azul que late en level8_1.c (techPalStep, nc[12])
MASKS = [            # (archivo, x, y) en pixeles del mapa
    ('asst_blue_1.png', 49, 110),
    ('asset_blue_2.png', 272, 119),
]


def main():
    mp = list(struct.unpack('>%dH' % (W * H), open(os.path.join(D, 'techno_map.bin'), 'rb').read()))
    raw = open(os.path.join(D, 'techno_tiles.bin'), 'rb').read()
    tiles = []
    for i in range(len(raw) // 32):
        d = raw[i * 32:(i + 1) * 32]
        t = []
        for y in range(8):
            row = []
            for b in d[y * 4:y * 4 + 4]:
                row += [b >> 4, b & 15]
            t.append(tuple(row))
        tiles.append(tuple(t))
    index = {t: i for i, t in enumerate(tiles)}
    ntiles0 = len(tiles)

    # pixeles a repintar: {(x, y)}
    todo = set()
    for fn, ox, oy in MASKS:
        im = Image.open(os.path.join(D, fn))
        w, h = im.size
        px = im.load()
        for y in range(h):
            for x in range(w):
                if px[x, y] == 1:
                    todo.add((ox + x, oy + y))

    def pix(x, y):
        return tiles[mp[(y >> 3) * W + (x >> 3)]][y & 7][x & 7]

    bad = [(x, y, pix(x, y)) for x, y in todo if pix(x, y) not in (SRC_IDX, DST_IDX)]
    if bad:
        print('ERROR: %d pixeles de las mascaras no son el indice %d ni el %d (cambio el mapa?): %s'
              % (len(bad), SRC_IDX, DST_IDX, bad[:5]))
        sys.exit(1)

    cells = {}
    for x, y in todo:
        cells.setdefault((x >> 3, y >> 3), []).append((x & 7, y & 7))
    changed = px_changed = 0
    for (c, r), pts in sorted(cells.items()):
        old = tiles[mp[r * W + c]]
        rows = [list(row) for row in old]
        for x, y in pts:
            if rows[y][x] == SRC_IDX:
                rows[y][x] = DST_IDX
                px_changed += 1
        new = tuple(tuple(row) for row in rows)
        if new == old:
            continue
        if new not in index:
            index[new] = len(tiles)
            tiles.append(new)
        mp[r * W + c] = index[new]
        changed += 1
    if not changed:
        print('techno_blue: ya estaba aplicado (%d pixeles en el indice %d)' % (len(todo), DST_IDX))
        return
    assert len(tiles) < 4096
    with open(os.path.join(D, 'techno_tiles.bin'), 'wb') as f:
        for t in tiles:
            for row in t:
                f.write(bytes(((row[k] << 4) | row[k + 1]) for k in range(0, 8, 2)))
    with open(os.path.join(D, 'techno_map.bin'), 'wb') as f:
        f.write(struct.pack('>%dH' % (W * H), *mp))
    print('techno_blue: %d pixeles del indice %d al %d, %d celdas, %d tiles nuevos (%d en total)'
          % (px_changed, SRC_IDX, DST_IDX, changed, len(tiles) - ntiles0, len(tiles)))
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import pack_techno_map
    pack_techno_map.main()


if __name__ == '__main__':
    main()
