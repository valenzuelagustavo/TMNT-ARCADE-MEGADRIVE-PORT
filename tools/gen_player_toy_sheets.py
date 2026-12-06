#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_player_toy_sheets.py (06/12) -- hojas de las tortugas con la paleta de prueba "MODELO toy.png" (del artista)
=================================================================================================================
Entrada : res/sprites/players/{leo,raph,don,mike}_new_13x13.png  (hojas actuales, paleta vieja)
          res/sprites/players/MODELO toy.png                      (franja de paleta + una pose de cada tortuga)
Salida  : res/sprites/players/{leo,raph,don,mike}_toy_13x13.png   (mismo tamano, modo P, transparencia 0)
Las hojas actuales NO se tocan y el juego sigue usando las viejas (chars.res no cambia): esto es una prueba de color.

PALETA de las 4 hojas = la franja del modelo, en SU orden (indice 0 transparente, 1..15):
   1 gris-verde (piel Leo)   2 verde (piel Raph)   3 verde claro (piel Don)   4 verde medio (piel Mike)
   5 verde oscuro  6 marron  7 oliva oscuro  8 arena (plastron)  9 azul  10 rojo  11 violeta  12 naranja
   13 gris  14 blanco  15 negro
Como la franja trae las 4 pieles y los 4 acentos, las cuatro hojas pueden compartir UNA paleta.

COMO SE RECOLOREA: por cada tortuga, un indice viejo -> un indice nuevo (tabla por tortuga: cada una tiene su piel).
Tabla sacada comparando, pixel a pixel, la pose del modelo con el cuadro de la hoja vieja que tiene la MISMA silueta
(coincide 100 %). Excepciones por contexto (en las hojas viejas un mismo indice hace dos cosas):
  - indice viejo 4 (gris oscuro): la SOMBRA del piso (componente grande y ancha) -> negro; el sombreado de las
    munequeras / rodilleras / bandana (toca el indice de acento de esa tortuga) -> el acento; el resto (armas) -> gris.
  - indice viejo 7 (amarillo): solo en Mike tambien es el naranja claro del acento: si su zona (7+15 conectados)
    tiene algun 15 es acento -> naranja; si no, es plastron -> arena.
Don: el modelo lo pinta de AZUL (indices 9), pero la paleta trae el violeta (11): se usa el VIOLETA (DON_ACCENT abajo).

SOMBRA (06/12): tramado TOTAL (tablero de ajedrez, un pixel negro y uno transparente), como la de los foot soldiers y la de
Slash. Antes de este cambio era una mancha negra solida.

SEGUNDA SALIDA = LAS HOJAS DEL JUEGO (modo de color TOYS): res/sprites/players/{leo,raph,don,mike}_toys_13x13.png, los MISMOS
dibujos pero con los colores en los indices de PAL1 del juego en vez de los de la franja del modelo. PAL1 lo comparten el HUD, los
efectos, el skate, etc., que usan estos indices con el color de cada tortuga (9 azul, 11/12 violeta de Don, 14 rojo, 15 naranja,
7 amarillo, 10 gris, 13 blanco): se dejo cada color en su indice de siempre y las tres pieles distintas caen en los tres
indices que sobraban (4, 8, 12). Ver GAME_SLOT (misma tabla en res/player.c, turtleToysPal). Tambien deja
res/sprites/jump_shadow_toys.png (la sombra del salto: el gris del indice 4 ahora es una piel, asi que va negra tramada).

Uso (desde la raiz):  python tools/gen_player_toy_sheets.py
"""
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
DIR = os.path.join(ROOT, 'res', 'sprites', 'players')
MODEL = os.path.join(DIR, 'MODELO toy.png')
CELL = 104

# indices nuevos
SKIN_LEO, SKIN_RAPH, SKIN_DON, SKIN_MIKE = 1, 2, 3, 4
MIDGREEN = 2             # verde medio (73,109,36): es tambien la piel de Raph
DKGREEN, BROWN, OLIVE, TAN, BLUE, RED, PURPLE, ORANGE, GREY, WHITE, BLACK = 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
DON_ACCENT = PURPLE      # el modelo lo pinta con BLUE; cambiar aca si el artista lo quiere asi

# por tortuga: indice viejo -> indice nuevo (4 y 7 se resuelven por contexto abajo)
BASE = {1: BLACK, 2: DKGREEN, 6: BROWN, 10: GREY, 13: WHITE}
TURTLE = {
    'leo':  {**BASE, **{3: OLIVE, 5: MIDGREEN, 8: SKIN_LEO,  9: BLUE}},
    'raph': {**BASE, **{3: OLIVE, 5: OLIVE, 8: SKIN_RAPH}},
    'don':  {**BASE, **{3: OLIVE, 5: MIDGREEN, 8: SKIN_DON}},
    'mike': {**BASE, **{3: OLIVE, 5: MIDGREEN, 8: SKIN_MIKE}},
}
# acentos viejos (los de cada tortuga) y los demas, por color: 9 azul, 11/12 violeta, 14 rojo oscuro, 15 naranja
ACCENT_OLD = {'leo': (9,), 'raph': (14, 15), 'don': (11, 12), 'mike': (15,)}
ACCENT_NEW = {'leo': BLUE, 'raph': RED, 'don': DON_ACCENT, 'mike': ORANGE}
COLOR_MAP = {9: BLUE, 11: PURPLE, 12: PURPLE, 14: RED, 15: ORANGE}       # los que sobran (por color)


def model_palette():
    m = np.array(Image.open(MODEL).convert('RGBA'))
    pal = [(0, 0, 0)]
    for k in range(15):
        pal.append(tuple(int(v) for v in m[5, 8 + k * 8 + 4, :3]))     # franja: 8 px por color desde x=8
    return pal


def components(mask):
    """Componentes conexos (8 vecinos) de una mascara; devuelve lista de listas de (y, x)."""
    H, W = mask.shape
    seen = np.zeros_like(mask, bool)
    out = []
    for y0, x0 in zip(*np.where(mask)):
        if seen[y0, x0]:
            continue
        st = [(y0, x0)]
        seen[y0, x0] = True
        comp = []
        while st:
            y, x = st.pop()
            comp.append((y, x))
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < H and 0 <= xx < W and mask[yy, xx] and not seen[yy, xx]:
                        seen[yy, xx] = True
                        st.append((yy, xx))
        out.append(comp)
    return out


MIKE_SMALL = 10          # zona de 7 (sin 15) de hasta tantos px = naranja claro suelto del acento de Mike
NEAR_R = 2               # radio (px) para decidir que un 4 viejo es sombreado del acento

def near(cell, y, x, idxs):
    y0, y1, x0, x1 = max(0, y - NEAR_R), min(cell.shape[0], y + NEAR_R + 1), max(0, x - NEAR_R), min(cell.shape[1], x + NEAR_R + 1)
    return bool(np.isin(cell[y0:y1, x0:x1], idxs).any())


def recolor_cell(cell, who):
    tbl = TURTLE[who]
    out = np.zeros_like(cell)
    for old in np.unique(cell):
        if old == 0:
            continue
        sel = cell == old
        if old in tbl:
            out[sel] = tbl[old]
        elif old in ACCENT_OLD[who]:
            out[sel] = ACCENT_NEW[who]
        elif old not in (4, 7):
            out[sel] = COLOR_MAP.get(int(old), GREY)
    acc_old = ACCENT_OLD[who]
    # --- indice 4: sombra / acento / arma --------------------------------------------------------
    low_all = int(np.where(cell > 0)[0].max()) if cell.any() else 0   # fila mas baja de todo el dibujo
    for comp in components(cell == 4):
        ys = [p[0] for p in comp]
        xs = [p[1] for p in comp]
        # sombra: mancha grande (60+ px: la elipse de cuando cae / salta) o chata (<= 10 filas) de 25+ px (tambien suelta, cuando salta o cae), o un pedazo que toca el borde
        # de abajo de TODO el dibujo (los pies tapan parte de la mancha y la parten en trozos)
        h = max(ys) - min(ys) + 1
        is_shadow = len(comp) >= 60 or (len(comp) >= 25 and h <= 10) or (len(comp) >= 6 and max(ys) >= low_all - 1 and h <= 5)
        for y, x in comp:
            if is_shadow:
                out[y, x] = BLACK if (x + y) % 2 == 0 else 0     # tramado total (tablero de ajedrez)
            elif near(cell, y, x, acc_old):
                out[y, x] = ACCENT_NEW[who]
            else:
                out[y, x] = GREY
    # --- indice 7: plastron / (Mike) naranja claro ----------------------------------------------
    for comp in components((cell == 7) | ((cell == 15) if who == 'mike' else False)):
        has15 = who == 'mike' and (any(cell[y, x] == 15 for y, x in comp) or
                                (len(comp) <= MIKE_SMALL and any(near(cell, y, x, (15,)) for y, x in comp)))
        for y, x in comp:
            if cell[y, x] == 7:
                out[y, x] = ORANGE if has15 else TAN
    return out


# indice de la franja del modelo (1..15) -> indice de PAL1 del juego
GAME_SLOT = {1: 12, 2: 5, 3: 8, 4: 4, 5: 2, 6: 6, 7: 3, 8: 7, 9: 9, 10: 14, 11: 11, 12: 15, 13: 10, 14: 13, 15: 1}


def game_palette(pal):
    out = [(0, 0, 0)] * 16
    for sw, slot in GAME_SLOT.items():
        out[slot] = pal[sw]
    return out


def to_game(D):
    lut = np.zeros(256, np.uint8)
    for sw, slot in GAME_SLOT.items():
        lut[sw] = slot
    return lut[D]


def save_p(arr, pal16, path):
    im = Image.fromarray(arr, 'P')
    im.putpalette([c for rgb in pal16 for c in rgb] + [0] * (768 - 48))
    im.save(path, transparency=0)


def jump_shadow_toys(gpal):
    # la sombra del salto (jump_shadow.png, indice 4 de PAL1) -> negro (indice 1) tramado
    src = np.array(Image.open(os.path.join(ROOT, 'res', 'sprites', 'jump_shadow.png')))
    out = np.zeros_like(src)
    for y, x in zip(*np.where(src == 4)):
        if (x + y) % 2 == 0:
            out[y, x] = 1
    save_p(out, gpal, os.path.join(ROOT, 'res', 'sprites', 'jump_shadow_toys.png'))


def main():
    pal = model_palette()
    flat = [c for rgb in pal for c in rgb] + [0] * (768 - 48)
    for who in ('leo', 'raph', 'don', 'mike'):
        src = Image.open(os.path.join(DIR, '%s_new_13x13.png' % who))
        S = np.array(src)
        D = np.zeros_like(S)
        H, W = S.shape
        for r in range(H // CELL):
            for c in range(W // CELL):
                cell = S[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL]
                if cell.any():
                    D[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] = recolor_cell(cell, who)
        im = Image.fromarray(D, 'P')
        im.putpalette(flat)
        dst = os.path.join(DIR, '%s_toy_13x13.png' % who)
        im.save(dst, transparency=0)
        if who != 'don':   # (06/12) la hoja de juego de Don es la del artista (don_new_13x13_COMIC.png), no se pisa
            save_p(to_game(D), game_palette(pal), os.path.join(DIR, '%s_toys_13x13.png' % who))
        if who == 'mike':
            jump_shadow_toys(game_palette(pal))
        print(who, im.size, 'indices usados:', sorted(int(v) for v in np.unique(D) if v))


if __name__ == '__main__':
    main()
