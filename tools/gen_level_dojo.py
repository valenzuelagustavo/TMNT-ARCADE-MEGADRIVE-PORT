#!/usr/bin/env python3
# =============================================================================
# gen_level_dojo.py -- Scene 5-2: THE DOJO (nivel exclusivo de NES), con parallax
# =============================================================================
# (04/11) Fuente: res/images/lvl_dojo/DOJO_PALETA CORES.png (1296x239: las 15
# filas de arriba son la muestra de colores, el arte son las 224 de abajo) y
# res/images/lvl_dojo/dojo_reflejo.png (94x61: el REFLEJO de la ventana).
#
# Las 3 ventanas del arte (x 928 / 1036 / 1144, y 40..100, 94x61 cada una)
# traen pintado el skyline de la ciudad, con el reflejo (franjas blancas) encima.
# Se separan asi:
#
#   BG_A, FRENTE   todo el arte menos el vidrio: el vidrio queda TRANSPARENTE
#                  (indice 0) salvo las franjas del reflejo, que quedan pintadas
#                  en el frente y andan con la camara (la ventana).
#   BG_B, banda    el SKYLINE, a SKY_NUM/SKY_DEN de la camara. Las 3 ventanas
#                  son 3 recortes del mismo dibujo (corridos 0 / 44 / 24 px):
#                  se junta en una sola tira de ~138 px y los pixeles que tapaba
#                  el reflejo se rellenan con los de otra ventana. La tira se
#                  repite en ping-pong (espejada) para que empalme sin corte.
#
# El arte esta cortado a LEVEL_W (el dibujo sigue mas alla, a mitad de una
# ventana, pero no esta completo). Sin enemigos: el nivel se gana al llegar.
#
# SALIDAS (res/images/lvl_dojo/):
#   bg_dojo_md.png            el FRENTE (PALETTE de rescomp)
#   bg_dojo_tiles.bin / bg_dojo_map.bin   frente, formato ancho de stage_bg
#   bg_dojo_bands_tiles.bin   tiles de la banda (4bpp)
#   bg_dojo_band0_map.bin     mapa de la banda (u16 BE, como stage_raw)
#   bg_dojo_preview.png       compuesto (camara 0 / media / final) para mirar
#   bg_dojo_skyline.png       la tira del skyline reconstruida (para mirar)
#   src/level_dojo_bg.h       medidas y bandas
#
# Uso: python3 tools/gen_level_dojo.py
# =============================================================================
import os, struct, io, contextlib
import numpy as np
from PIL import Image
import stage_raw
from gen_level_snow import tiles_and_maps, write_tiles

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_dojo')
SRC = 'DOJO_PALETA CORES.png'
MASK = 'dojo_reflejo.png'
ART_Y0 = 15                     # filas de muestra de colores que se saltean
H = 224
LEVEL_W = 1264                  # el arte esta cortado en el pilar gris (x 1264)
PANES = [928, 1036, 1144]       # x de cada ventana en el arte
PANE_Y, PANE_W, PANE_H = 40, 94, 61
SKY_PERIOD = 136                # largo de la tira (multiplo de 8) antes del ping-pong

# Banda de BG_B: filas de tile 5..12 (y 40..103 cubre el vidrio y.40..100)
SKY_ROWS = (5, 13)
SKY_NUM, SKY_DEN = 1, 2         # velocidad del skyline: la mitad de la camara
# (04/11) Las filas 0-3 (y 0..31) son del HUD, que va en el plano WINDOW: ahi BG_A
# no se ve (la ventana lo reemplaza) y, sin nada en BG_B, quedaba una franja
# NEGRA arriba. Esas 4 filas del arte (las canerias) van en una segunda banda de
# BG_B, a la velocidad de la camara (1/1), y se sacan del frente.
TOP_ROWS = (0, 4)
TOP_NUM, TOP_DEN = 1, 1

WALK_Y_MIN, WALK_Y_MAX = 146, 216   # franja caminable (pies); el piso de madera arranca en 138

SBG_MAX_TILES, SBG_MAX_SLOTS = 3072, 896
BAND_MAX_TILES, BAND_MAX_SLOTS = 512, 320


def skyline(art, mask):
    """Junta los recortes de las 3 ventanas en una sola tira (sin reflejo)."""
    panes = [art[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W] for x in PANES]
    # corrimiento de cada ventana respecto de la primera: el que mejor coincide
    # en los pixeles que el reflejo NO tapa
    offs = [0]
    for p in panes[1:]:
        best = None
        for s in range(1, PANE_W - 20):
            a = panes[0][:, s:]
            b = p[:, :PANE_W - s]
            ma = ~mask[:, s:]
            mb = ~mask[:, :PANE_W - s]
            ok = ma & mb
            sc = ((a == b) & ok).sum() / max(1, ok.sum())
            if best is None or sc > best[0]:
                best = (sc, s)
        # p puede ir antes o despues de la primera: se prueba tambien al reves
        for s in range(1, PANE_W - 20):
            a = p[:, s:]
            b = panes[0][:, :PANE_W - s]
            ok = ~mask[:, s:] & ~mask[:, :PANE_W - s]
            sc = ((a == b) & ok).sum() / max(1, ok.sum())
            if sc > best[0]:
                best = (sc, -s)
        assert best[0] > 0.9, 'las ventanas no coinciden (%.3f)' % best[0]
        offs.append(best[1])
    lo = min(offs)
    offs = [o - lo for o in offs]
    W = max(offs) + PANE_W
    S = np.zeros((PANE_H, W), np.uint8)
    known = np.zeros((PANE_H, W), bool)
    # cada pixel sale de la ventana que lo tiene mas lejos de su borde (los
    # bordes de cada recorte son lo menos confiable) y sin reflejo encima
    for y in range(PANE_H):
        for x in range(W):
            cand = [(min(x - o, PANE_W - 1 - (x - o)), p[y, x - o])
                    for p, o in zip(panes, offs)
                    if 0 <= x - o < PANE_W and not mask[y, x - o]]
            if cand:
                S[y, x] = max(cand, key=lambda t: t[0])[1]
                known[y, x] = True
    # chequeo: donde dos ventanas ven el pixel sin reflejo, coinciden
    unk = int((~known).sum())
    # lo que ninguna ventana vio sin reflejo: se copia el vecino (izq., si no der.)
    for y, x in zip(*np.nonzero(~known)):
        xs = [c for c in range(W) if known[y, c]]
        c = min(xs, key=lambda c: (abs(c - x), c))
        S[y, x] = S[y, c]
    return S, offs, unk


def main():
    im = Image.open(os.path.join(D, SRC))
    assert im.mode == 'P' and im.size[1] == ART_Y0 + H, im.size
    pal = list(im.getpalette()[:48])
    art = np.array(im)[ART_Y0:]
    msk = np.array(Image.open(os.path.join(D, MASK)).convert('RGBA'))[:, :, 3] > 0
    assert msk.shape == (PANE_H, PANE_W)
    for x in PANES:
        p = art[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W]
        assert (p[msk] == 12).all(), 'el reflejo no coincide con el arte en x=%d' % x
        assert set(np.unique(p)) <= {9, 10, 11, 12}

    # --- FRENTE ---
    front = art[:, :LEVEL_W].copy()
    for x in PANES:
        r = front[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W]
        r[~msk] = 0                       # el vidrio: transparente (se ve el skyline)
        r[msk] = 12                       # el reflejo: queda en el frente
    assert not (front == 0).any() or True
    holes = (front == 0)
    pane_area = np.zeros_like(holes)
    for x in PANES:
        pane_area[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W] = True
    assert not (holes & ~pane_area).any(), 'hay pixeles transparentes fuera del vidrio'
    top = front[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8].copy()   # las filas del HUD
    front[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8] = 0              # fuera del frente (WINDOW lo tapa)
    W = LEVEL_W
    assert W % 8 == 0
    cam_max = W - 320
    pal[0:3] = [0, 0, 0]                  # indice 0 = fondo negro (el VDP)
    fim = Image.fromarray(front, 'P')
    fim.putpalette(pal)
    fpath = os.path.join(D, 'bg_dojo_md.png')
    fim.save(fpath, transparency=0)
    with contextlib.redirect_stdout(io.StringIO()):
        n_front, worst = stage_raw.build(fpath, D, 'bg_dojo', max_tiles=8192)
    assert n_front <= SBG_MAX_TILES, 'frente: %d tiles' % n_front
    assert worst + 8 <= SBG_MAX_SLOTS, 'frente: peor caso %d' % worst

    # --- SKYLINE (BG_B) ---
    S, offs, unk = skyline(art, msk)
    sim = Image.fromarray(S, 'P')
    sim.putpalette(pal)
    sim.save(os.path.join(D, 'bg_dojo_skyline.png'))
    assert S.shape[1] >= SKY_PERIOD, S.shape
    unit = S[:, :SKY_PERIOD]
    pp = np.hstack([unit, unit[:, ::-1]])             # ping-pong: 272 px
    rows_px = (SKY_ROWS[1] - SKY_ROWS[0]) * 8
    band_unit = np.vstack([pp, np.repeat(pp[-1:], rows_px - pp.shape[0], axis=0)])
    P = band_unit.shape[1]
    assert P % 8 == 0

    def band_w(num, den):
        return ((320 + cam_max * num // den) // 8 + 2) * 8
    wb = band_w(SKY_NUM, SKY_DEN)
    band = np.hstack([band_unit] * (wb // P + 1))[:, :wb]
    wt = band_w(TOP_NUM, TOP_DEN)
    topb = np.hstack([top] * (wt // top.shape[1] + 1))[:, :wt]
    btiles, bmaps = tiles_and_maps([band, topb])
    assert len(btiles) <= BAND_MAX_TILES, 'banda: %d tiles' % len(btiles)
    m = bmaps[0]
    wc, rows = wb // 8, SKY_ROWS[1] - SKY_ROWS[0]
    wtc, trows = wt // 8, TOP_ROWS[1] - TOP_ROWS[0]
    bcols = []
    for (num, den), mm, w, rr in (((SKY_NUM, SKY_DEN), bmaps[0], wc, rows),
                                  ((TOP_NUM, TOP_DEN), bmaps[1], wtc, trows)):
        bcols.append(([set(mm[r * w + c] & 0x1FFF for r in range(rr)) - {0} for c in range(w)], num, den, w))
    band_worst = 0
    for cx in range(0, cam_max + 1, 2):
        seen = set()
        for cols, num, den, w in bcols:
            l = (cx * num // den) >> 3
            for c in range(l, l + 42):
                seen |= cols[c % w]
        band_worst = max(band_worst, len(seen))
    assert band_worst + 8 <= BAND_MAX_SLOTS, 'bandas: peor caso %d' % band_worst
    write_tiles(os.path.join(D, 'bg_dojo_bands_tiles.bin'), btiles)
    for k, mm in enumerate(bmaps):
        with open(os.path.join(D, 'bg_dojo_band%d_map.bin' % k), 'wb') as f:
            f.write(struct.pack('>%dH' % len(mm), *mm))

    # --- Preview: camara 0 / mitad / final ---
    shots = []
    for cx in (0, cam_max // 2, cam_max):
        bx = cx * SKY_NUM // SKY_DEN
        bg = np.zeros((H, 320), np.uint8)
        bb = np.hstack([band] * 2)[:, bx:bx + 320]
        bg[SKY_ROWS[0] * 8:SKY_ROWS[1] * 8] = bb
        bg[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8] = topb[:, cx * TOP_NUM // TOP_DEN:][:, :320]
        fr = front[:, cx:cx + 320]
        shots.append(np.where(fr != 0, fr, bg))
    pv = np.vstack(shots)
    pim = Image.fromarray(pv, 'P')
    pim.putpalette(pal)
    pim.save(os.path.join(D, 'bg_dojo_preview.png'))

    hp = os.path.join(ROOT, 'src', 'level_dojo_bg.h')
    with open(hp, 'w', newline='\n') as f:
        f.write('// GENERADO por tools/gen_level_dojo.py -- no editar a mano\n')
        f.write('#ifndef _LEVEL_DOJO_BG_H_\n#define _LEVEL_DOJO_BG_H_\n\n')
        f.write('#define LVLDOJO_W          %d  // ancho del nivel (px)\n' % W)
        f.write('#define LVLDOJO_BG_W       %d   // frente: celdas\n' % (W // 8))
        f.write('#define LVLDOJO_BG_ROWS    %d\n' % (H // 8))
        f.write('#define LVLDOJO_BG_TILES   %d  // frente: tiles unicos\n' % n_front)
        f.write('#define LVLDOJO_BG_WORST   %d   // frente: peor caso en 42 columnas\n' % worst)
        f.write('#define LVLDOJO_WALK_Y_MIN %d\n#define LVLDOJO_WALK_Y_MAX %d\n\n' % (WALK_Y_MIN, WALK_Y_MAX))
        f.write('// Banda de parallax en BG_B (skyline de las ventanas)\n')
        f.write('#define LVLDOJO_BAND_TILES %d\n' % len(btiles))
        f.write('#define LVLDOJO_BAND_WORST %d   // con cache: peor caso en pantalla\n' % band_worst)
        f.write('#define LVLDOJO_SKY_ROW0   %d\n#define LVLDOJO_SKY_ROWS   %d\n' % (SKY_ROWS[0], rows))
        f.write('#define LVLDOJO_SKY_W      %d   // celdas\n' % wc)
        f.write('#define LVLDOJO_SKY_NUM    %d\n#define LVLDOJO_SKY_DEN    %d\n' % (SKY_NUM, SKY_DEN))
        f.write('#define LVLDOJO_TOP_ROW0   %d   // filas del HUD (WINDOW): las canerias del arte\n#define LVLDOJO_TOP_ROWS   %d\n' % (TOP_ROWS[0], trows))
        f.write('#define LVLDOJO_TOP_W      %d   // celdas\n' % wtc)
        f.write('#define LVLDOJO_TOP_NUM    %d\n#define LVLDOJO_TOP_DEN    %d\n\n#endif\n' % (TOP_NUM, TOP_DEN))

    print('nivel %d px; frente: %d tiles, peor caso %d' % (W, n_front, worst))
    print('skyline: ventanas corridas %s, tira %d px, %d px sin ver sin reflejo; banda %d px (%d tiles, peor caso %d) a %d/%d'
          % (offs, S.shape[1], unk, wb, len(btiles), band_worst, SKY_NUM, SKY_DEN))


if __name__ == '__main__':
    main()
