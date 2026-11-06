#!/usr/bin/env python3
# =============================================================================
# gen_level_dojo.py -- Scene 5-2: THE DOJO (nivel exclusivo de NES), con parallax
# =============================================================================
# (05/11) Fuente: res/images/lvl_dojo/DOJO_FINAL.png (2460x224, 16 colores, sin
# filas de muestra; el indice 0 no se usa, el 15 es el negro). Se conserva la
# paleta tal cual: el negro del arte sigue siendo opaco.
#
# Dos grupos de 3 ventanas pegadas (x 928/1036/1144 y 1711/1819/1927, vidrio de
# 94x63 desde y 37). En cada grupo las 3 ventanas son 3 recortes (corridos 0 /
# -20 / +24 px) de UN mismo skyline, con las franjas del REFLEJO (blanco, las
# mismas en las 6) encima. Se separan asi:
#
#   BG_A, FRENTE   todo el arte menos el vidrio: el vidrio queda TRANSPARENTE
#                  (indice 0) salvo el reflejo, que queda pintado en el frente y
#                  anda con la camara (la ventana).
#   BG_B, banda    el SKYLINE de cada grupo, a SKY_NUM/SKY_DEN de la camara. Se
#                  junta en una tira (sin el reflejo: los pixeles que tapaba se
#                  rellenan con los de otra ventana) y se repite espejada
#                  (ping-pong) para que empalme. La banda solo lleva el skyline
#                  en las columnas que un grupo puede mostrar: el resto, vacio.
#   BG_B, banda    las 4 filas de arriba del arte (canerias), a la velocidad
#   "top"          de la camara: el HUD va en WINDOW y tapa BG_A ahi.
#
# SALIDAS (res/images/lvl_dojo/):
#   bg_dojo_md.png            el FRENTE (PALETTE de rescomp)
#   bg_dojo_tiles.bin / bg_dojo_map.bin   frente, formato ancho de stage_bg
#   bg_dojo_bands_tiles.bin   tiles de las bandas (4bpp)
#   bg_dojo_band0_map.bin     banda del skyline (u16 BE, como stage_raw)
#   bg_dojo_band1_map.bin     banda "top"
#   bg_dojo_preview.png       compuesto (camara 0 / grupo 1 / grupo 2) para mirar
#   bg_dojo_skyline_a.png / _b.png   las tiras de skyline reconstruidas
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
SRC = 'DOJO_FINAL.png'
H = 224

# Ventanas: x de cada vidrio por grupo; vidrio de PANE_W x PANE_H desde PANE_Y
GROUPS = [(928, 1036, 1144), (1711, 1819, 1927)]
PANE_Y, PANE_W, PANE_H = 37, 94, 63
REFL = 12                       # blanco del reflejo

# Bandas de BG_B (filas de tile): skyline 4..12 (y 32..103), top 0..3 (HUD)
SKY_ROWS = (4, 13)
SKY_NUM, SKY_DEN = 1, 2         # el skyline anda a la mitad de la camara
TOP_ROWS = (0, 4)
TOP_NUM, TOP_DEN = 1, 1
SKY_L = 136                     # largo (multiplo de 8) de la tira antes del ping-pong
MARGIN = 8                      # px de sobra a cada lado de la zona de cada grupo

WALK_Y_MIN, WALK_Y_MAX = 146, 216   # franja caminable (pies); el piso de madera arranca en 138

SBG_MAX_TILES, SBG_MAX_SLOTS = 3072, 896
BAND_MAX_TILES, BAND_MAX_SLOTS = 512, 320


def reconstruct(panes, mask):
    """Junta los recortes de un grupo en una sola tira (sin reflejo)."""
    offs = [0]
    for p in panes[1:]:
        best = None
        for s in range(-(PANE_W - 20), PANE_W - 20):
            if s >= 0:
                A, B = panes[0][:, s:], p[:, :PANE_W - s]
                ok = ~mask[:, s:] & ~mask[:, :PANE_W - s]
            else:
                A, B = panes[0][:, :PANE_W + s], p[:, -s:]
                ok = ~mask[:, :PANE_W + s] & ~mask[:, -s:]
            if ok.sum() < 500:
                continue
            sc = ((A == B) & ok).sum() / ok.sum()
            if best is None or sc > best[0]:
                best = (sc, s)
        assert best[0] > 0.99, 'las ventanas del grupo no coinciden (%.3f)' % best[0]
        offs.append(best[1])
    lo = min(offs)
    pos = [o - lo for o in offs]
    W = max(pos) + PANE_W
    S = np.zeros((PANE_H, W), np.uint8)
    known = np.zeros((PANE_H, W), bool)
    for y in range(PANE_H):
        for x in range(W):
            cand = [(min(x - o, PANE_W - 1 - (x - o)), p[y, x - o])
                    for p, o in zip(panes, pos)
                    if 0 <= x - o < PANE_W and not mask[y, x - o]]
            if cand:
                S[y, x] = max(cand, key=lambda t: t[0])[1]
                known[y, x] = True
    unk = int((~known).sum())
    for y, x in zip(*np.nonzero(~known)):          # lo que ninguna ventana vio sin reflejo
        xs = [c for c in range(W) if known[y, c]]
        c = min(xs, key=lambda c: (abs(c - x), c))
        S[y, x] = S[y, c]
    return S, pos, unk


def put_pal(img, p):
    flat = []
    for c in p:
        flat += list(c)
    img.putpalette(flat)


def main():
    im = Image.open(os.path.join(D, SRC))
    assert im.mode == 'P' and im.size[1] == H, im.size
    pal = [tuple(im.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]
    art = np.array(im)
    assert (art != 0).all(), 'el arte usa el indice 0 (transparente)'
    pad = (-art.shape[1]) % 8                   # ancho a multiplo de 8: se repite la ultima columna
    if pad:
        art = np.hstack([art, np.repeat(art[:, -1:], pad, axis=1)])
    W = art.shape[1]
    cam_max = W - 320

    # --- Vidrios: reflejo = lo que es blanco en las 6 ventanas ---
    allp = [art[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W] for g in GROUPS for x in g]
    mask = np.all([p == REFL for p in allp], axis=0)
    assert 300 < mask.sum() < 600, 'reflejo raro: %d px' % mask.sum()
    print('reflejo: %d px' % mask.sum())

    # --- FRENTE ---
    F = art.copy()
    glass = np.zeros(F.shape, bool)
    for g in GROUPS:
        for x in g:
            r = F[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W]
            r[~mask] = 0                   # vidrio transparente (se ve el skyline)
            r[mask] = REFL                 # reflejo en el frente
            glass[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W] = True
    top = art[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8].copy()     # filas del HUD (WINDOW las tapa)
    F[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8] = 0
    y0, y1 = SKY_ROWS[0] * 8, SKY_ROWS[1] * 8
    holes = (F == 0)
    holes[:TOP_ROWS[1] * 8] = False
    assert not (holes & ~glass).any(), 'hay pixeles transparentes fuera del vidrio'

    pal0 = list(pal)
    pal0[0] = (0, 0, 0)                   # indice 0 = fondo negro (el VDP)

    fim = Image.fromarray(F, 'P')
    put_pal(fim, pal0)
    fpath = os.path.join(D, 'bg_dojo_md.png')
    fim.save(fpath, transparency=0)
    with contextlib.redirect_stdout(io.StringIO()):
        n_front, worst = stage_raw.build(fpath, D, 'bg_dojo', max_tiles=8192)
    assert n_front <= SBG_MAX_TILES, 'frente: %d tiles' % n_front
    assert worst + 8 <= SBG_MAX_SLOTS, 'frente: peor caso %d' % worst
    # --- SKYLINES (BG_B) ---
    def band_w(num, den):
        return ((320 + cam_max * num // den) // 8 + 2) * 8
    wb = band_w(SKY_NUM, SKY_DEN)
    rows_px = (SKY_ROWS[1] - SKY_ROWS[0]) * 8
    sky = np.zeros((rows_px, wb), np.uint8)
    info = []
    gy = PANE_Y - y0                            # fila de la banda donde empieza el vidrio
    for gi, g in enumerate(GROUPS):
        panes = [art[PANE_Y:PANE_Y + PANE_H, x:x + PANE_W] for x in g]
        S, pos, unk = reconstruct(panes, mask)
        S = S.copy()
        sim = Image.fromarray(S, 'P')
        put_pal(sim, pal0)
        sim.save(os.path.join(D, 'bg_dojo_skyline_%s.png' % 'ab'[gi]))
        assert S.shape[1] >= SKY_L
        unit = S[:, :SKY_L]
        # columnas que este grupo puede mostrar: pixel x_w del vidrio, camara cx en
        # (x_w-320, x_w], columna de banda = x_w - cx*num//den
        lo_c, hi_c = 10 ** 9, -1
        for x in range(g[0], g[-1] + PANE_W):
            for cx in range(max(0, x - 319), min(cam_max, x) + 1, 4):
                c = x - cx * SKY_NUM // SKY_DEN
                lo_c, hi_c = min(lo_c, c), max(hi_c, c)
        zl = max(0, (lo_c - MARGIN) // 8 * 8)
        zr = min(wb, (hi_c + MARGIN + 7) // 8 * 8)
        # fase: con la primera ventana centrada en pantalla (cx = x0 - 113) se ve el
        # recorte original; el ping-pong se alinea a la grilla de 8 px
        cx0 = max(0, min(cam_max, g[0] - 113))
        c_at = g[0] - cx0 * (SKY_DEN - SKY_NUM) // SKY_DEN
        s0 = (c_at - pos[0]) // 8 * 8
        per = 2 * SKY_L
        for c in range(zl, zr):
            k = (c - s0) % per
            col = unit[:, k] if k < SKY_L else unit[:, per - 1 - k]
            sky[gy:gy + PANE_H, c] = col
            sky[:gy, c] = col[0]
            sky[gy + PANE_H:, c] = col[-1]
        info.append((pos, unk, zl, zr, s0))

    wt = band_w(TOP_NUM, TOP_DEN)
    if wt > top.shape[1]:
        topb = np.hstack([top, np.repeat(top[:, -1:], wt - top.shape[1], axis=1)])
    else:
        topb = top[:, :wt]
    btiles, bmaps = tiles_and_maps([sky, topb])
    assert len(btiles) <= BAND_MAX_TILES, 'bandas: %d tiles' % len(btiles)
    bcols = []
    for (num, den), mm, w, rr in (((SKY_NUM, SKY_DEN), bmaps[0], wb // 8, SKY_ROWS[1] - SKY_ROWS[0]),
                                  ((TOP_NUM, TOP_DEN), bmaps[1], wt // 8, TOP_ROWS[1] - TOP_ROWS[0])):
        bcols.append(([set(mm[r * w + c] & 0x1FFF for r in range(rr)) - {0} for c in range(w)], num, den, w))
    band_worst = 0
    for cx in range(0, cam_max + 1, 2):
        seen = set()
        for cols, num, den, w in bcols:
            l = (cx * num // den) >> 3
            for c in range(l, l + 42):
                seen |= cols[c % w]
        band_worst = max(band_worst, len(seen))
    assert band_worst + 8 <= BAND_MAX_SLOTS, 'bandas: peor caso %d (tope %d)' % (band_worst, BAND_MAX_SLOTS)
    write_tiles(os.path.join(D, 'bg_dojo_bands_tiles.bin'), btiles)
    for k, mm in enumerate(bmaps):
        with open(os.path.join(D, 'bg_dojo_band%d_map.bin' % k), 'wb') as f:
            f.write(struct.pack('>%dH' % len(mm), *mm))

    # --- Preview: camara 0 / grupo 1 centrado / grupo 2 centrado ---
    pal0a = np.array(pal0, np.uint8)
    shots = []
    for cx in (0, GROUPS[0][0] - 113, GROUPS[1][0] - 113):
        cx = max(0, min(cam_max, cx))
        fr = F[:, cx:cx + 320]
        bg = np.zeros((H, 320), np.uint8)
        bx = cx * SKY_NUM // SKY_DEN
        bg[y0:y1] = sky[:, bx:bx + 320]
        bg[TOP_ROWS[0] * 8:TOP_ROWS[1] * 8] = topb[:, cx * TOP_NUM // TOP_DEN:][:, :320]
        shots.append(pal0a[np.where(fr != 0, fr, bg)])
    Image.fromarray(np.vstack(shots)).save(os.path.join(D, 'bg_dojo_preview.png'))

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
        f.write('// Bandas de parallax en BG_B: 0 = skyline de las ventanas, 1 = filas del HUD\n')
        f.write('#define LVLDOJO_BAND_TILES %d\n' % len(btiles))
        f.write('#define LVLDOJO_BAND_WORST %d   // con cache: peor caso en pantalla\n' % band_worst)
        f.write('#define LVLDOJO_SKY_ROW0   %d\n#define LVLDOJO_SKY_ROWS   %d\n' % (SKY_ROWS[0], SKY_ROWS[1] - SKY_ROWS[0]))
        f.write('#define LVLDOJO_SKY_W      %d   // celdas\n' % (wb // 8))
        f.write('#define LVLDOJO_SKY_NUM    %d\n#define LVLDOJO_SKY_DEN    %d\n' % (SKY_NUM, SKY_DEN))
        f.write('#define LVLDOJO_TOP_ROW0   %d\n#define LVLDOJO_TOP_ROWS   %d\n' % (TOP_ROWS[0], TOP_ROWS[1] - TOP_ROWS[0]))
        f.write('#define LVLDOJO_TOP_W      %d   // celdas\n' % (wt // 8))
        f.write('#define LVLDOJO_TOP_NUM    %d\n#define LVLDOJO_TOP_DEN    %d\n\n#endif\n' % (TOP_NUM, TOP_DEN))

    print('nivel %d px; frente: %d tiles (peor caso %d)' % (W, n_front, worst))
    for gi, (pos, unk, zl, zr, s0) in enumerate(info):
        print('grupo %s: ventanas corridas %s, %d px sin ver sin reflejo; columnas de banda %d..%d (fase %d)'
              % ('AB'[gi], pos, unk, zl, zr, s0))
    print('bandas: %d tiles, peor caso en pantalla %d (tope %d)' % (len(btiles), band_worst, BAND_MAX_SLOTS))


if __name__ == '__main__':
    main()
