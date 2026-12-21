#!/usr/bin/env python3
# =============================================================================
# gen_fuego_humo_sala.py (15/12) -- fuego y humo ANIMADOS de la sala del 1-2 con la paleta de la sala (PAL0)
# =============================================================================
# Fuente: res/sprites/chamas_sala_15cores.png ("CHAMAS SALA.png" del artista, 1072x239, indexado con la paleta de la sala:
# los indices SON los de PAL0). Trae UN solo cuadro de cada cosa, sin animacion:
#   - arriba (filas 15..77): la banda violeta del techo con el fleco de fuego; se repite (casi) cada 128 px;
#   - abajo (filas 177..238): las llamas del piso; se repiten cada 256 px.
# El juego los dibuja como celdas que se repiten a lo ancho del plano y se animan cambiando los tiles:
#   - fuego: celda de 64x64 (8x8 tiles) y 8 cuadros -> res/sprites/fire_strip_sala.png (64x512). La celda es de 64 px (no entra mas
#     en VRAM) y el dibujo repite a los 256, asi que se saca una ventana de 64 px y se la hace PERIODICA mezclando con puntos
#     (dither ordenado) el borde derecho con lo que hay 64 px a la izquierda, para que no se vea la costura al repetirla;
#   - humo: celda de 128x64 y 3 cuadros, que lee tools/gen_nivel1_2_artista.py (get_smoke_frames).
# (17/12: el fuego ya NO se arma asi, usa los cuadros dibujados del 1-1 recoloreados; ver fire_frames_from_11. El humo si.)
# La animacion se arma por codigo a partir del cuadro unico (no hay mas arte): cada columna se estira/encoge un poco desde su
# base (las llamas "respiran") y las filas se mecen de costado (mas arriba, mas), con indices intactos (vecino mas cercano).
#
# Uso: python3 tools/gen_fuego_humo_sala.py        (genera fire_strip_sala.png y una vista previa en /tmp si PREVIEW=1)
# =============================================================================
import os
import sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')
SRC = os.path.join(SPR, 'chamas_sala_15cores.png')
DST_FIRE = os.path.join(SPR, 'fire_strip_sala.png')
BG = os.path.join(ROOT, 'res', 'images', 'lvl_1_scene', 'bg_nivel1_2.png')

FIRE_Y0, FIRE_Y1 = 177, 238      # filas de las llamas en el PNG
SMOKE_Y0, SMOKE_Y1 = 15, 77      # filas de la banda del techo
PURPLE = 1                       # indice del violeta del techo
CELL = 64
FIRE_FRAMES = 8
SMOKE_W, SMOKE_H, SMOKE_FRAMES = 128, 64, 3

BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0


def periodic_window(strip, period, width_total):
    """Ventana de 'period' columnas de 'strip' (filas x columnas) que repite sin costura. Se elige el corte x0 donde el borde
    derecho se parece mas a lo que hay 'period' columnas a la izquierda y se mezcla con dither ordenado en la 2da mitad."""
    h, w = strip.shape
    half = period // 2
    best = None
    for x0 in range(period, w - period):          # margen a la izquierda para mezclar con lo anterior
        a = strip[:, x0 + half:x0 + period]
        b = strip[:, x0 + half - period:x0]
        cost = (a != b).mean()
        if best is None or cost < best[0]:
            best = (cost, x0)
    x0 = best[1]
    win = strip[:, x0:x0 + period].copy()
    prev = strip[:, x0 - period:x0]
    for x in range(half, period):
        wgt = (x - half + 1) / float(half)         # 0 -> 1: de la ventana a la copia de la izquierda
        for y in range(h):
            if wgt > BAYER[y % 4, x % 4]:
                win[y, x] = prev[y, x]
    return win, best[0], x0


def sway(cell, t, n, amp, top):
    """Mece las filas de costado (periodico en el ancho de la celda); el movimiento crece hacia arriba (fila 'top')."""
    out = np.zeros_like(cell)
    h = cell.shape[0]
    for y in range(h):
        k = max(0.0, (h - 1 - y) / float(max(1, h - 1 - top)))
        dx = int(round(amp * k * np.sin(2 * np.pi * t / n + y / 6.5)))
        out[y] = np.roll(cell[y], dx)
    return out


def fire_frame(T, t):
    h, w = T.shape
    out = np.zeros_like(T)
    for x in range(w):
        s = 1.0 - 0.13 * (0.5 + 0.25 * np.sin(2 * np.pi * (t / FIRE_FRAMES + 2 * x / 64.0))
                          + 0.25 * np.sin(2 * np.pi * (2 * t / FIRE_FRAMES + 3 * x / 64.0 + 0.3)))
        for y in range(h):
            sy = int(round((h - 1) - ((h - 1) - y) / s))
            if 0 <= sy < h:
                out[y, x] = T[sy, x]
    return sway(out, t, FIRE_FRAMES, 1.6, 0)


def load_src():
    im = Image.open(SRC)
    assert im.mode == 'P'
    return np.array(im).astype(np.uint8), im


def fire_cell(a):
    band = a[FIRE_Y0:FIRE_Y1 + 1]                      # 62 filas
    win, cost, x0 = periodic_window(band, CELL, band.shape[1])
    T = np.zeros((CELL, CELL), np.uint8)
    T[CELL - win.shape[0]:] = win                      # apoyada abajo
    return T, cost, x0


# (17/12) Los 8 cuadros del fuego son los DIBUJADOS del 1-1 (res/sprites/fire_strip_new.png: mismas llamas, misma animacion, que es
# lo que Gustavo quiere en la sala; la version sintetica de abajo no se veia bien animada) con los colores de la sala (PAL0): cada
# indice del 1-1 (paleta de los foot soldiers) pasa al color equivalente de la paleta de la sala. La sala tiene 5 tonos de fuego
# (15 amarillo palido, 5 amarillo, 3 naranja, 4 naranja rojizo, 8 rojo oscuro) y el 1-1 tiene 7: los dos palidos se juntan en 15 y
# los dos rojos en 8. FIRE_SYNTH=1 vuelve a la animacion armada por codigo.
FIRE11 = os.path.join(SPR, 'fire_strip_new.png')
FIRE11_MAP = {4: 15, 5: 15, 6: 5, 7: 3, 9: 4, 10: 8, 11: 8}


def fire_frames_from_11():
    src = np.array(Image.open(FIRE11)).astype(np.uint8)
    assert src.shape == (CELL * FIRE_FRAMES, CELL), src.shape
    out = np.zeros_like(src)
    for k, v in FIRE11_MAP.items():
        out[src == k] = v
    assert set(np.unique(src).tolist()) <= set([0] + list(FIRE11_MAP)), 'el fuego del 1-1 usa indices que no estan en FIRE11_MAP'
    return [out[i * CELL:(i + 1) * CELL] for i in range(FIRE_FRAMES)]


def get_fire_frames():
    if not os.environ.get('FIRE_SYNTH'):
        return fire_frames_from_11(), (0.0, 0)
    a, _ = load_src()
    T, cost, x0 = fire_cell(a)
    return [fire_frame(T, t) for t in range(FIRE_FRAMES)], (cost, x0)


def smoke_frame(T, t, n):
    h, w = T.shape
    out = np.zeros_like(T)
    for x in range(w):
        col = T[:, x]
        top = next((y for y in range(h) if col[y] != PURPLE), h)       # donde termina el violeta liso
        s = 1.0 - 0.20 * (0.5 + 0.5 * np.sin(2 * np.pi * (t / float(n) + 3 * x / float(w))))
        out[:top, x] = PURPLE
        for y in range(top, h):
            sy = int(round(top + (y - top) / s))
            if sy < h:
                out[y, x] = col[sy]
    # mecer solo el fleco (las filas con algo que no sea violeta liso)
    for y in range(h):
        row = out[y]
        if (row != PURPLE).any():
            dx = int(round(1.5 * np.sin(2 * np.pi * t / float(n) + y / 5.0)))
            out[y] = np.roll(row, dx)
    return out


def get_smoke_frames():
    """3 cuadros de 128x64 con los indices de PAL0 (0 = transparente), para tools/gen_nivel1_2_artista.py."""
    a, _ = load_src()
    band = a[SMOKE_Y0:SMOKE_Y1 + 1]                    # 63 filas
    win, cost, x0 = periodic_window(band, SMOKE_W, band.shape[1])
    T = np.zeros((SMOKE_H, SMOKE_W), np.uint8)
    T[:win.shape[0]] = win
    return [smoke_frame(T, t, SMOKE_FRAMES) for t in range(SMOKE_FRAMES)], (cost, x0)


def main():
    frames, (cost, x0) = get_fire_frames()
    bgim = Image.open(BG)
    strip = np.zeros((CELL * FIRE_FRAMES, CELL), np.uint8)
    for i, f in enumerate(frames):
        strip[i * CELL:(i + 1) * CELL] = f
    im = Image.fromarray(strip, 'P')
    im.putpalette(bgim.getpalette())
    im.save(DST_FIRE, transparency=0)
    print('fire_strip_sala.png 64x%d (ventana x0=%d, desajuste %.3f)' % (strip.shape[0], x0, cost))
    if os.environ.get('PREVIEW'):
        rgb = np.array(im.convert('RGBA'))
        prev = np.zeros((CELL * 2, CELL * 4 * FIRE_FRAMES // 2, 4), np.uint8)
        for i in range(FIRE_FRAMES):
            r, c = divmod(i, 4)
            prev[r * CELL:(r + 1) * CELL, c * 256:(c + 1) * 256] = np.tile(rgb[i * CELL:(i + 1) * CELL], (1, 4, 1))
        Image.fromarray(prev).save(os.environ['PREVIEW'])


if __name__ == '__main__':
    main()
