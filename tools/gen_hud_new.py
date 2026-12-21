#!/usr/bin/env python3
# =============================================================================
# gen_hud_new.py -- HUD de partida NUEVO del artista (08/12)
# =============================================================================
# FUENTE: res/images/hud/new hud.png (arte del artista, 400x690, indexado sobre la
# paleta de las tortugas = PAL1). Se usan:
#   - la grilla de marcos "solo barra" (x 15/113/211/306, y 422/468): marco 1UP y 2UP, una
#     columna por tortuga (Leo, Mike, Don, Raph);
#   - la grilla "PRESS START" (y 243): el marco 2UP vacio con la cabecita y el cartel;
#   - el marco "TOP" (x 161..238, y 48..70): el puntaje mas alto de la partida.
# El contenido que cambia en partida (vidas "00", el numerito de arriba a la derecha y la
# barra de vida) NO va en el sprite: se borra del marco y lo dibuja scenes.c con tiles.
#
# SALIDAS (res/)
#   images/hud/hud_1p.png   80x128   marco 1UP: 4 filas de 80x32, una por tortuga (0 Leo .. 3 Raph)
#   images/hud/hud_2p.png   160x384  (09/12: 2 cuadros por fila, el 2do = PRESS START en blanco) marco 2UP: filas 0..3 = marco con la tortuga 0..3 (celda 80x48,
#                                    el pie vacio); filas 4..7 = marco VACIO con cabecita y
#                                    "PRESS START" (invitacion del P2) de esa tortuga
#   images/hud/hud_top.png  88x96    marco TOP (85x23 en celda de 88x24): 4 filas, el cartel "TOP" en el color de la
#                                    tortuga que va ganando
#   sprites/hp_bar.png      32x704   barra de vida, 4 tortugas x 11 frames de 32x16 (igual que antes,
#                                    pero con la geometria del arte nuevo: ver BAR_*)
#   images/hud/hud_lives.png   8x160 digitos de las vidas, verdes, 10 de 8x16 (1x2 tiles)
#   images/hud/hud_cont.png    8x320 digito chico de arriba a la derecha (continues), 4 tortugas x 10 de 8x8
#   images/hud/hud_top_digits.png 8x80  digitos del TOP, 10 de 8x8 (blanco con sombra azul)
#
# DIGITOS: el arte solo trae el "0" (y el "9" chico). Los digitos 0-9 de vidas son un PLACEHOLDER
# dibujado a mano aca (VIDAS_GLYPHS, 6x9 como el "0" del arte); los del continue y los del TOP salen
# de la fuente del HUD (font_tmnt_arcade_2.png) recoloreada. Cuando el artista mande los reales,
# reemplazar los *_GLYPHS / la fuente y volver a correr.
#
# GEOMETRIA (ver src/hud.h): los marcos van en X = 37 (P1), 205 (P2) y 118 (TOP), Y = 0 (P1 / P2 / TOP dejan
# libres los 32 px de cada borde para los retratos del continue); las posiciones dentro del marco
# (en pixeles del arte, marco de 78x32):
#   cartel nUP   x 7..21, y 0..12        (queda en el sprite)
#   vidas "00"   x 19..34, y 16..27      -> tiles col base+3 y base+4, filas 2-3
#   continues    x 59..66, y 8..15       -> tile col base+8, fila 1
#   barra        x 38..66 (offset 3 en el bloque de 4 tiles que arranca en la col base+5), y 16..25
#   TOP (85x23)  digitos: 4 tiles en las cols 20..23, fila 1 (x 42..73 del marco)
# Uso:  python3 tools/gen_hud_new.py
# =============================================================================
import os
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
HUD = os.path.join(ROOT, 'res', 'images', 'hud')
SRC = os.path.join(HUD, 'new hud.png')
FONT = os.path.join(ROOT, 'res', 'images', 'font', 'font_tmnt_arcade_2.png')
BAROUT = os.path.join(ROOT, 'res', 'sprites', 'hp_bar.png')

BLACK = 1
COLX = (15, 113, 211, 306)                      # columnas del arte: Leo, Mike, Don, Raph
ROW_BARONLY = (422, 468)                        # marcos 1UP, 2UP "solo barra" (78x32)
ROW_INVITE_2P = 243                             # marco 2UP con cabecita y PRESS START (78x45)
TOP_X, TOP_Y, TOP_W, TOP_H = 154, 48, 85, 24    # marco TOP (sin el "FREE PLAY"; el cartel arranca 7 px adentro). (09/12) 24: la fila 23 es la linea negra de sombra de abajo del marco
TOP_CELL_W = 88
FRAME_W, FRAME_H = 78, 32
INVITE_TEXT_Y = 32                              # (09/12) fila (de la celda de 48) desde la que esta el cartel PRESS START (y 33..44)
CELL_W = 80

# (relleno, sombra) del cartel y color del numerito de cada tortuga (= gen_hud_select.py)
LABEL_COL = {0: (9, 11), 1: (7, 15), 2: (12, 11), 3: (14, 15)}
BAR_COL = {
    0: [11, 11, 9, 9, 9, 9, 13, 13, 13, 13],
    1: [15, 15, 7, 7, 7, 7, 13, 13, 13, 13],
    2: [11, 11, 12, 12, 12, 12, 13, 13, 13, 13],
    3: [14, 14, 15, 15, 15, 15, 13, 13, 13, 13],
}
BAR_W, BAR_H, BAR_FRAMES = 32, 16, 11
BAR_X0, BAR_Y0, BAR_TALL = 3, 0, 10             # primera barra (offset en el bloque de 4 tiles) y alto
GREEN = 8

# Rectangulos (x0, x1, y0, y1; x1 / y1 EXCLUIDOS) del contenido que dibuja el codigo.
ERASE_1P = [(18, 36, 15, 27), (59, 73, 3, 15), (36, 69, 14, 27)]
ERASE_TOP = [(36, 82, 4, 20)]


def save(path, arr, pal):
    im = Image.fromarray(arr, 'P')
    im.putpalette(pal + [0] * (768 - len(pal)))
    im.save(path, transparency=0)
    print('%-34s %dx%d' % (os.path.relpath(path, ROOT), arr.shape[1], arr.shape[0]))


def erase(a, rects):
    for x0, x1, y0, y1 in rects:
        a[y0:y1, x0:x1] = 0


# Digitos de vidas (PLACEHOLDER): 6x9, trazos verticales de 2 px y horizontales de 1 px como el "0" del arte.
VIDAS_GLYPHS = [
    ".####.|##..##|##..##|##..##|##..##|##..##|##..##|##..##|.####.",
    "..##..|.###..|..##..|..##..|..##..|..##..|..##..|..##..|.####.",
    ".####.|##..##|....##|...##.|..##..|.##...|##....|##....|######",
    ".####.|##..##|....##|..###.|....##|....##|....##|##..##|.####.",
    "...##.|..###.|.####.|##.##.|##.##.|######|...##.|...##.|...##.",
    "######|##....|##....|#####.|....##|....##|....##|##..##|.####.",
    ".####.|##..##|##....|#####.|##..##|##..##|##..##|##..##|.####.",
    "######|....##|....##|...##.|...##.|..##..|..##..|..##..|..##..",
    ".####.|##..##|##..##|.####.|##..##|##..##|##..##|##..##|.####.",
    ".####.|##..##|##..##|##..##|.#####|....##|....##|##..##|.####.",
]


def lives_digits():
    """10 digitos de 8x16 (1x2 tiles): el glifo de 6x9 en x 1..6, y 0..8 (el marco deja y 16..27 para ellos)."""
    out = np.zeros((160, 8), np.uint8)
    for d, g in enumerate(VIDAS_GLYPHS):
        rows = g.split('|')
        cell = out[d * 16:(d + 1) * 16]
        # (09/12) SIN recuadro negro: el arte solo trae el digito verde con una sombra negra de 1 px a la derecha y abajo
        # (el resto es transparente). Primero la sombra y despues el verde encima.
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == '#':
                    for dy, dx in ((0, 1), (1, 0), (1, 1)):
                        cell[y + dy, 1 + x + dx] = BLACK
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == '#':
                    cell[y, 1 + x] = GREEN
    return out


def font_digit(fa, d):
    """Digito d de la fuente del HUD (tile 8x8, indices 13 = cuerpo, 11 = sombra)."""
    t = 16 + d
    return fa[0:8, t * 8:(t + 1) * 8]


def cont_digits(fa):
    out = np.zeros((320, 8), np.uint8)
    for t in range(4):
        fill = LABEL_COL[t][0]
        for d in range(10):
            g = font_digit(fa, d)
            cell = out[(t * 10 + d) * 8:(t * 10 + d + 1) * 8]
            cell[g == 13] = fill
            cell[g == 11] = BLACK
    return out


def top_digits(fa):
    out = np.zeros((80, 8), np.uint8)
    for d in range(10):
        g = font_digit(fa, d)
        cell = out[d * 8:(d + 1) * 8]
        cell[g == 13] = 13
        cell[g == 11] = 9
    return out


def main():
    im = Image.open(SRC)
    assert im.mode == 'P', 'el PNG fuente tiene que ser indexado'
    a = np.array(im)
    pal = im.getpalette()[:48]
    fim = Image.open(FONT)
    fa = np.array(fim)

    # --- marcos 1UP ---
    sheet = np.zeros((FRAME_H * 4, CELL_W), np.uint8)
    for t in range(4):
        cell = a[ROW_BARONLY[0]:ROW_BARONLY[0] + FRAME_H, COLX[t]:COLX[t] + FRAME_W].copy()
        erase(cell, ERASE_1P)
        sheet[t * FRAME_H:(t + 1) * FRAME_H, 0:FRAME_W] = cell
    save(os.path.join(HUD, 'hud_1p.png'), sheet, pal)

    # --- marcos 2UP: 4 normales + 4 invitacion (celdas de 80x48) ---
    CH = 48
    sheet = np.zeros((CH * 8, CELL_W), np.uint8)
    for t in range(4):
        cell = a[ROW_BARONLY[1]:ROW_BARONLY[1] + FRAME_H, COLX[t]:COLX[t] + FRAME_W].copy()
        erase(cell, ERASE_1P)
        sheet[t * CH:t * CH + FRAME_H, 0:FRAME_W] = cell
        inv = a[ROW_INVITE_2P:ROW_INVITE_2P + 45, COLX[t]:COLX[t] + FRAME_W]
        sheet[(4 + t) * CH:(4 + t) * CH + 45, 0:FRAME_W] = inv
    # (09/12) PRESS START con BRILLO: cada celda gana un 2do cuadro (a la derecha, x 80..159). En las filas de invitacion
    # (4..7) es el mismo marco con las letras del cartel (y >= INVITE_TEXT_Y de la celda) en BLANCO (indice 13; el contorno
    # negro queda); en las filas 0..3 (la tortuga ya entro) el 2do cuadro queda vacio y no se usa. scenes.c (hudInviteTick)
    # alterna los dos cuadros a mano (el sprite es time 0).
    wide = np.zeros((CH * 8, CELL_W * 2), np.uint8)
    wide[:, 0:CELL_W] = sheet
    for t in range(4):
        r0 = (4 + t) * CH
        shine = sheet[r0:r0 + CH].copy()
        txt = shine[INVITE_TEXT_Y:CH]
        txt[txt > 1] = 13
        wide[r0:r0 + CH, CELL_W:2 * CELL_W] = shine
    sheet = wide
    save(os.path.join(HUD, 'hud_2p.png'), sheet, pal)

    # --- marco TOP: el cartel en el color de cada tortuga ---
    TH = 24
    sheet = np.zeros((TH * 4, TOP_CELL_W), np.uint8)
    top = a[TOP_Y:TOP_Y + TOP_H, TOP_X:TOP_X + TOP_W].copy()
    erase(top, ERASE_TOP)
    for t in range(4):
        c = top.copy()
        fill, shade = LABEL_COL[t]
        c[:12][top[:12] == 12] = fill               # el cartel (y 0..11) es de relleno 12 (violeta)
        c[:14][top[:14] == 11] = shade
        sheet[t * TH:t * TH + TOP_H, 0:TOP_W] = c
    save(os.path.join(HUD, 'hud_top.png'), sheet, pal)

    # --- barra de vida (32x16 por frame, 4 tortugas x 11) ---
    bar = np.zeros((BAR_H * BAR_FRAMES * 4, BAR_W), np.uint8)
    for t in range(4):
        for f in range(BAR_FRAMES):
            lit = 10 - f
            y = (t * BAR_FRAMES + f) * BAR_H
            fr = bar[y:y + BAR_H]
            for i in range(lit):
                bx = BAR_X0 + 3 * i
                fr[BAR_Y0:BAR_Y0 + BAR_TALL, bx:bx + 2] = BAR_COL[t][i]
                if i < lit - 1:
                    fr[BAR_Y0:BAR_Y0 + BAR_TALL, bx + 2] = BLACK
    save(BAROUT, bar, pal)

    save(os.path.join(HUD, 'hud_lives.png'), lives_digits(), pal)
    save(os.path.join(HUD, 'hud_cont.png'), cont_digits(fa), pal)
    save(os.path.join(HUD, 'hud_top_digits.png'), top_digits(fa), pal)


if __name__ == '__main__':
    main()
