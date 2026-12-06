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
                out[y, x] = BLACK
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
        print(who, im.size, 'indices usados:', sorted(int(v) for v in np.unique(D) if v))


if __name__ == '__main__':
    main()
