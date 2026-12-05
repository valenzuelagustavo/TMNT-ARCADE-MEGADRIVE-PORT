#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_player_palette_guide.py (04/12) -- paletas de PREVISUALIZACION para el artista (esquema de paletas por jugador)
==================================================================================================================
Esquema (ver DEVLOG 260/261 y la guia para el artista):
  indice 0        transparente
  indices 1..11   COMPARTIDOS por las 4 tortugas (contorno, verdes, marrones, grises, amarillo, blanco, 1 libre)
  indices 12, 13  acento (bandana, muñequeras, rodilleras...) del JUGADOR 1: 12 = luz, 13 = sombra/base
  indices 14, 15  idem del JUGADOR 2: 14 = luz, 15 = sombra/base
El artista pinta UNA sola version (la del P1, acento en 12/13); la del P2 sale de intercambiar 12<->14 y 13<->15
(tools/gen_player_p2_sheets.py).

Este script deja en res/sprites/players/paleta_jugadores/ paletas .gpl (Aseprite / GIMP), por modo (MEGA / ARCADE):
  <MODO>_SOLO_<TORTUGA>.gpl      para PINTAR: el acento de esa tortuga en 12/13 (la hoja del P1); 14/15 en gris
  <MODO>_<P1>_<P2>.gpl           las 6 parejas del juego (LEO_DON, LEO_RAPH, LEO_MIKE, DON_RAPH, DON_MIKE, RAPH_MIKE)
  (4 + 6 = 10 archivos por modo, 20 en total)
mas guia_indices.png (la tabla de indices con colores) y pareja_<modo>.png (las 6 parejas lado a lado).
En cada pareja el jugador 1 es el PRIMERO del nombre (acento en 12/13) y el 2 el segundo (14/15).
Los colores finales se ajustan en el juego sin tocar las hojas: esto es solo para mirar y pintar.

Uso (desde la raiz):  python tools/gen_player_palette_guide.py
"""
import itertools
import os
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
OUT = os.path.join(ROOT, 'res', 'sprites', 'players', 'paleta_jugadores')

def vdp(c):
    """Cuantiza a la grilla de la Mega Drive (3 bits por canal: 0,36,73,109,146,182,219,255)."""
    lv = [0, 36, 73, 109, 146, 182, 219, 255]
    return tuple(lv[min(7, v >> 5)] for v in c)

# --- colores compartidos (indices 1..11) por modo -------------------------------------------------------------
# MEGA = la paleta embebida en las hojas actuales; ARCADE = turtleArcadePal de res/player.c.
SHARED = {
    'MEGA': {
        1: ((0, 0, 0),       'contorno negro'),
        2: ((0, 119, 0),     'verde oscuro'),
        3: ((87, 87, 0),     'marron oscuro / oliva'),
        4: ((87, 87, 87),    'gris oscuro'),
        5: ((87, 146, 0),    'verde medio'),
        6: ((174, 119, 0),   'marron'),
        7: ((255, 206, 0),   'amarillo (plastron, correas)'),
        8: ((119, 206, 0),   'verde claro'),
        9: ((255, 255, 255), 'BLANCO (antes en el 13)'),
        10: ((146, 146, 146), 'gris claro'),
        11: ((0, 189, 255),  'LIBRE: azul hielo / electricidad (propuesta)'),
    },
    'ARCADE': {
        1: ((0, 0, 0),       'contorno negro'),
        2: ((0, 106, 0),     'verde oscuro'),
        3: ((108, 72, 0),    'marron oscuro'),
        4: ((87, 87, 87),    'gris oscuro'),
        5: ((106, 164, 0),   'verde medio'),
        6: ((174, 119, 0),   'marron'),
        7: ((255, 206, 0),   'amarillo (plastron, correas)'),
        8: ((164, 222, 0),   'verde claro'),
        9: ((255, 255, 255), 'BLANCO (antes en el 13)'),
        10: ((146, 146, 146), 'gris claro'),
        11: ((0, 189, 255),  'LIBRE: azul hielo / electricidad (propuesta)'),
    },
}
# --- acento de cada tortuga: (luz, sombra/base). Propuesta; se ajusta en el juego. -------------------------------
ACCENT = {
    'LEO':  ((0, 182, 255), (0, 109, 219)),     # azul
    'MIKE': ((255, 146, 0), (255, 73, 0)),      # naranja
    'DON':  ((146, 36, 219), (73, 0, 146)),     # violeta
    'RAPH': ((255, 73, 0),  (219, 0, 0)),       # rojo
}
ORDER = ['LEO', 'DON', 'RAPH', 'MIKE']
PAIRS = list(itertools.combinations(ORDER, 2))   # 6 parejas (P1 = primero, P2 = segundo)

def palette(mode, t1, t2):
    pal = [(0, 0, 0)] * 16
    for i, (c, _) in SHARED[mode].items():
        pal[i] = vdp(c)
    pal[12], pal[13] = (vdp(c) for c in ACCENT[t1])
    pal[14], pal[15] = (vdp(c) for c in ACCENT[t2])
    return pal

def write_gpl(path, name, pal):
    with open(path, 'w', newline='\n') as f:
        f.write('GIMP Palette\nName: %s\nColumns: 4\n#\n' % name)
        for i, c in enumerate(pal):
            f.write('%3d %3d %3d\tindice %d\n' % (c[0], c[1], c[2], i))

def main():
    os.makedirs(OUT, exist_ok=True)
    for mode in ('MEGA', 'ARCADE'):
        for t1, t2 in PAIRS:
            write_gpl(os.path.join(OUT, '%s_%s_%s.gpl' % (mode, t1, t2)), '%s %s+%s' % (mode, t1, t2), palette(mode, t1, t2))
        for t in ORDER:
            pal = palette(mode, t, 'LEO')
            pal[14], pal[15] = (146, 146, 146), (73, 73, 73)     # el slot del P2 en gris: solo se pinta el del P1
            write_gpl(os.path.join(OUT, '%s_SOLO_%s.gpl' % (mode, t)), '%s solo %s (P1)' % (mode, t), pal)
    # guia de indices (MEGA, pareja LEO+DON)
    pal = palette('MEGA', 'LEO', 'DON')
    labels = {0: 'transparente'}
    for i, (_, l) in SHARED['MEGA'].items():
        labels[i] = l
    labels[12] = 'P1 acento: LUZ'; labels[13] = 'P1 acento: SOMBRA / base'
    labels[14] = 'P2 acento: LUZ'; labels[15] = 'P2 acento: SOMBRA / base'
    row_h, W = 34, 560
    im = Image.new('RGB', (W, 16 * row_h + 8), (40, 40, 40))
    d = ImageDraw.Draw(im)
    for i in range(16):
        y = 4 + i * row_h
        if i == 0:
            for yy in range(y, y + row_h - 4, 8):
                for xx in range(8, 8 + 60, 8):
                    d.rectangle((xx, yy, xx + 7, yy + 7), fill=(90, 90, 90) if ((xx + yy) // 8) % 2 else (60, 60, 60))
        else:
            d.rectangle((8, y, 68, y + row_h - 5), fill=pal[i], outline=(200, 200, 200))
        grp = 'compartido' if 1 <= i <= 11 else ('' if i == 0 else 'jugador')
        d.text((80, y + 6), 'indice %2d   %s' % (i, labels[i]), fill=(255, 255, 255))
        d.text((W - 90, y + 6), grp, fill=(150, 200, 150) if grp == 'compartido' else (255, 200, 120))
    im.save(os.path.join(OUT, 'guia_indices.png'))
    # las 6 parejas lado a lado, por modo
    for mode in ('MEGA', 'ARCADE'):
        sw, h = 22, 22
        im = Image.new('RGB', (len(PAIRS) * (4 * sw + 30) + 10, 16 + h * 4 + 12), (40, 40, 40))
        d = ImageDraw.Draw(im)
        for k, (t1, t2) in enumerate(PAIRS):
            pal = palette(mode, t1, t2)
            x0 = 10 + k * (4 * sw + 30)
            d.text((x0, 2), '%s + %s' % (t1, t2), fill=(255, 255, 255))
            for j, idx in enumerate((12, 13, 14, 15)):
                d.rectangle((x0 + j * sw, 18, x0 + j * sw + sw - 2, 18 + h * 2), fill=pal[idx], outline=(200, 200, 200))
            d.text((x0, 18 + h * 2 + 4), '12 13  14 15', fill=(170, 170, 170))
        im.save(os.path.join(OUT, 'parejas_%s.png' % mode.lower()))
    print('ok: %d paletas .gpl + guia_indices.png + parejas_mega/arcade.png en %s' % (2 * (len(PAIRS) + len(ORDER)), OUT))

if __name__ == '__main__':
    main()
