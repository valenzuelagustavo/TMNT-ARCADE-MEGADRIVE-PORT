#!/usr/bin/env python3
"""Genera src/level7_1_belt.h: las 12 fases de la CINTA TRANSPORTADORA de la fabrica (4-1).

La cinta del fondo (res/images/lvl_7_factory/bg_factory.png) son rayas diagonales de periodo 12 px en UNA fila de
tiles (fila 4 = y 32..39). Con IMAGE ... NONE ALL rescomp la deja en 5 tiles unicos (solo usados ahi, sin flips):
  - tx 66..79: el triple A,B,C que se repite cada 24 px (3 tiles) -> las rayas
  - tx 65 y tx 80: los dos extremos, con el marco de la cinta (solo se animan los pixeles de rayas)
El juego (level7_1.c, beltStep71) reescribe esos 5 tiles en VRAM cada 3 cuadros con las rayas corridas 1 px a la
derecha (stage_bg.c: sbgPokeCell). Aca se calculan las 12 fases (k = 0..11 px).

Los pixeles son los indices de color del PNG (rescomp los conserva: verificado contra el tileset de rescomp).
Uso: python3 tools/gen_factory_belt.py
"""
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'res', 'images', 'lvl_7_factory', 'bg_factory.png')
OUT = os.path.join(ROOT, 'src', 'level7_1_belt.h')

TY = 4                       # fila de tiles
TX_FIRST, TX_LAST = 65, 80   # extremos (animados solo en las columnas de rayas)
TX_PER0, TX_PER1 = 66, 79    # tramo periodico (24 px = 3 tiles)
PERIOD = 12
EDGE_L_COLS = range(5, 8)    # tx 65: columnas de rayas
EDGE_R_COLS = range(0, 2)    # tx 80: columnas de rayas

img = Image.open(SRC)
assert img.mode == 'P'
A = np.array(img)
Y0 = TY * 8
X0 = TX_PER0 * 8
base = A[Y0:Y0 + 8, X0:X0 + PERIOD].copy()                   # 8 x 12: una vuelta de las rayas
# el tramo 66..79 tiene que ser periodico
for u in range((TX_PER1 - TX_PER0 + 1) * 8):
    assert (A[Y0:Y0 + 8, X0 + u] == base[:, u % PERIOD]).all(), 'la cinta no es periodica en x=%d' % (X0 + u)


def tile_px(tx):
    return A[Y0:Y0 + 8, tx * 8:tx * 8 + 8].copy()


def phase_tile(tx, k):
    """Tile de la celda tx con las rayas corridas k px a la derecha."""
    t = tile_px(tx)
    out = t.copy()
    for c in range(8):
        u = (tx - TX_PER0) * 8 + c                           # x relativo al inicio del tramo periodico
        if tx == TX_FIRST:
            if c not in EDGE_L_COLS:
                continue
            stripe = t[:, c] == base[:, u % PERIOD]
        elif tx == TX_LAST:
            if c not in EDGE_R_COLS:
                continue
            stripe = t[:, c] == base[:, u % PERIOD]
        else:
            stripe = np.ones(8, bool)
        for r in range(8):
            if stripe[r]:
                out[r, c] = base[r, (u - k) % PERIOD]
    return out


def pack(t):
    words = []
    for r in range(8):
        v = 0
        for c in range(8):
            v = (v << 4) | (int(t[r, c]) & 15)
        words.append(v)
    return words


KINDS = [TX_FIRST, TX_PER0, TX_PER0 + 1, TX_PER0 + 2, TX_LAST]
for tx in KINDS:
    assert (phase_tile(tx, 0) == tile_px(tx)).all(), 'la fase 0 de tx %d no es el arte original' % tx
# las celdas del tramo periodico comparten tile: la fase tiene que depender solo de (tx - 66) % 3
for tx in range(TX_PER0, TX_PER1 + 1):
    k = TX_PER0 + (tx - TX_PER0) % 3
    for ph in range(PERIOD):
        assert (phase_tile(tx, ph) == phase_tile(k, ph)).all()

lines = []
lines.append('// GENERADO por tools/gen_factory_belt.py -- no editar a mano.')
lines.append('// Fases de la cinta transportadora del fondo de la fabrica (ver level7_1.c, beltStep71).')
lines.append('#ifndef _LEVEL7_1_BELT_H_')
lines.append('#define _LEVEL7_1_BELT_H_')
lines.append('#include <genesis.h>')
lines.append('#define BELT_ROW      %d     // fila de tiles del fondo' % TY)
lines.append('#define BELT_PHASES   %d    // px de corrimiento (periodo de las rayas)' % PERIOD)
lines.append('#define BELT_KINDS    %d     // tiles distintos' % len(KINDS))
lines.append('// Columna del fondo que representa a cada clase (sus celdas repetidas usan el mismo tile).')
lines.append('static const u16 beltCol[BELT_KINDS] = { %s };' % ', '.join(str(x) for x in KINDS))
lines.append('// [clase][fase][fila]: 8 u32 por tile, 4 bpp, el pixel de la izquierda en el nibble alto (formato SGDK).')
lines.append('static const u32 beltTile[BELT_KINDS][BELT_PHASES][8] = {')
for tx in KINDS:
    lines.append('    {  // columna %d' % tx)
    for ph in range(PERIOD):
        w = pack(phase_tile(tx, ph))
        lines.append('        { %s },' % ', '.join('0x%08X' % x for x in w))
    lines.append('    },')
lines.append('};')
lines.append('#endif')
with open(OUT, 'w', newline='\n') as f:
    f.write('\n'.join(lines) + '\n')
print('escrito', OUT, '(%d clases x %d fases)' % (len(KINDS), PERIOD))

if '--preview' in sys.argv:
    W = (TX_LAST - TX_FIRST + 1) * 8
    prev = np.zeros((PERIOD * 10, W), np.uint8)
    for ph in range(PERIOD):
        for tx in range(TX_FIRST, TX_LAST + 1):
            if tx == TX_FIRST or tx == TX_LAST:
                t = phase_tile(tx, ph)
            else:
                t = phase_tile(TX_PER0 + (tx - TX_PER0) % 3, ph)
            prev[ph * 10:ph * 10 + 8, (tx - TX_FIRST) * 8:(tx - TX_FIRST) * 8 + 8] = t
    p = Image.fromarray(prev, 'P')
    p.putpalette(img.getpalette())
    p = p.resize((W * 4, PERIOD * 40), Image.NEAREST)
    p.save(os.path.join(ROOT, '.tmp_claude', 'belt_phases.png'))
