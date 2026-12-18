#!/usr/bin/env python3
# =============================================================================
# gen_level3_1_bg.py  (28/09, reescrito el 29/09) -- fondo y caños del sewer
# =============================================================================
# (09/12) FONDO NUEVO. El fondo (BG_B) sale ahora de
#   res/images/lvl_3_sewer/bg_sewer_nuevo.png   1248x271 (la version nueva de
#       la cloaca, 14 colores): las filas 0..14 son una tira de muestras de
#       paleta y NO son fondo, el fondo son las filas 15..270 (256). Mismas
#       coordenadas que el viejo (la geometria no cambio, solo se repinto).
#       Su indice 0 es magenta (lo usan unos 2000 pixeles del fondo): aca el 0
#       pasa a NEGRO (PAL0[0] es el color de fondo del VDP). Sus indices 2 y 4
#       (los dos azules del agua) tambien son de los caños y las escaleras, asi
#       que el agua recibe los indices propios 14 y 15 (WATER_A / WATER_B).
#       Los tonos 8 y 13 se fundian a 9 bits (12/12: el artista mando la paleta ajustada y los 14 colores ya son distintos).
#   Los CAÑOS de adelante (bg_sewer_fg.png, abajo) siguen saliendo del arcade y
#   se pasan a la paleta nueva con OLD_MD2NEW.
#
# FUENTES VIEJAS (exportadas de Aseprite, 1252x288, 16 colores, indice 0 =
# magenta); solo se sigue usando la de los caños:
#   res/images/lvl_3_sewer/bg_sewer.png      el fondo COMPLETO (ya no se usa)
#   res/images/lvl_3_sewer/bg_sewer_fg.png   los caños que pasan por delante
# (son exactamente las dos capas de "Arcade - ... Backgrounds - Stage 3.png").
#
# CAMARA VERTICAL (29/09). La pantalla tiene 224 de alto y el fondo 288: con
# el recorte de Ray (filas 32..255) la camara no podia subir. Ahora se usan
# las filas 0..255 (256 = 32 filas de tile = el alto del plano del VDP, asi no
# hace falta streamear en vertical) y stage_level sube la camara hasta 32 px
# (camYMin = -32) para mostrar la parte de arriba. Las Y de MUNDO no cambian:
# la fila 32 del fondo sigue siendo y = 0 (vereda 96..160, canal 190..216).
# Las 32 filas de abajo del todo (mas agua) quedan afuera, como antes.
#
# SALIDAS (res/images/lvl_3_sewer/ y src/):
#   bg_sewer_md.png        1248x256, el fondo listo para el Mega Drive (paleta
#                          con el agua animada, ver abajo). Lo lee rescomp
#                          (PALETTE).
#   bg_sewer_tiles.bin     Mas de 2048 tiles unicos: no entra en el indice de
#   bg_sewer_map.bin       11 bits de un IMAGE -> formato ancho de stage_bg.c
#                          (tools/stage_raw.py). El peor caso en 42 columnas
#                          es el minimo de bgSlots de level3_1.c.
#   bg_sewer_fg_md.png     1248x256, los caños, alineados con el fondo.
#   sewer_fg_top.png       Lo de los caños que puede caer DEBAJO DEL HUD (las
#   src/level3_1_fgtop.h   filas 0..63 del fondo: con la camara arriba del todo
#                          el HUD tapa las filas 0..31 y abajo del todo las
#                          32..63): una tira de frames de 8x64, uno por columna
#                          DISTINTA (las bajadas rectas se repiten), y por cada
#                          columna de tile con algo dibujado su X de mundo y
#                          su frame. stage_level los muestra como sprites
#                          (fgTop) con los tiles cargados UNA vez por frame
#                          (no uno por sprite): el HUD va en el plano WINDOW,
#                          que en esa franja reemplaza a BG_A.
#
# PALETTE / AGUA ANIMADA. Indice 0 en NEGRO (asi el color de fondo del VDP,
# PAL0[0], no es magenta). El agua usa el violeta (3) y dos grises (4 y 5) que
# el arcade ROTA; pero 4 y 5 tambien son de los caños y las escaleras, asi que
# el agua recibe indices propios, WATER_A (copia de 4) y WATER_B (copia de 5),
# y level3_1.c intercambia esos dos colores en la CRAM. Los lugares salen de:
#   - el 1, un negro repetido del 0: en el fondo sus pixeles pasan al 0 (en
#     BG_B el 0 muestra el color de fondo del VDP = PAL0[0] = negro) y en los
#     caños al 2 (4a0000, el mas oscuro que queda);
#   - el 14 (7b4a39), que en la VDP es el MISMO color que el 7 (635231: los
#     dos dan 3,2,1 en 3 bits por canal): sus pixeles pasan al 7.
# Solo se remapean los 4/5 del agua (filas >= WATER_ROW0).
#
# TILES CASI IGUALES (18/12, DEVLOG 465). El fondo tiene 2442 tiles distintos y 1598 se usan UNA sola vez (puro dithering). La VRAM
# de sprites es lo que sobra despues del cache del fondo (bgSlots), asi que cada tile menos en el peor caso es un tile mas para los
# enemigos. Antes de armar tiles/mapa se unifican los tiles que difieren en pocos pixeles Y solo entre colores casi iguales (ver
# near_dedup): tolerancia suave = se pegan si, contando solo los pixeles con un color a distancia > NEAR_COLOR_L1 (suma de
# |dR|+|dG|+|dB| en pasos de 3 bits), hay a lo sumo NEAR_MAX_PX; los de color casi igual no cuentan. El agua animada (indices 14/15) y el indice 0 (transparente) no se mezclan con nada. NO toca
# bg_sewer_md.png (la paleta y la fuente siguen intactas): solo cambian bg_sewer_tiles.bin / bg_sewer_map.bin. SEWER_NEAR=0 en el
# entorno lo apaga (vuelve el peor caso de 861).
#
# Uso: python3 tools/gen_level3_1_bg.py
# =============================================================================
import os
import sys
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stage_raw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_3_sewer')
SRC_BG = os.path.join(D, 'bg_sewer_nuevo.png')
SRC_FG = os.path.join(D, 'bg_sewer_fg.png')

W, H = 1248, 256      # 156 x 32 tiles
SRC_BG_Y0 = 15        # filas de arriba del PNG nuevo que no son fondo (muestras de paleta)
WATER_ROW0 = 190      # de aca para abajo, los 2/4 (azules) son del agua; arriba, de los caños
WATER_A, WATER_B = 14, 15   # copias de los azules 2 y 4 del fondo nuevo (level3_1.c los intercambia)
# (15/12) SALPICADURAS. En la vereda (y >= SPECK_ROW0, arriba del agua) hay
# pixeles sueltos de 2/4: gotas en el borde de los huecos de los caños y
# manchas en el piso (se repiten 3 veces en el fondo). Son el mismo azul del
# agua pero con el indice fijo, asi que no se animaban. Los trozos chicos
# (componentes de 8 vecinos de hasta SPECK_MAX pixeles) pasan a 14/15 y
# cambian de color junto con el agua. Los dos cabos de caño de PIPE_TIPS
# (x0, x1) no, esos son caños y siguen fijos.
SPECK_ROW0 = 94
SPECK_MAX = 12
PIPE_TIPS = ((112, 124), (1076, 1088))
# Indices del fondo VIEJO (PAL0 de la version anterior) -> indices del nuevo.
# Se usa para los caños de adelante, que se siguen sacando del arcade.
OLD_MD2NEW = {0: 0, 2: 1, 3: 3, 4: 2, 5: 4, 6: 9, 7: 8, 8: 6, 9: 7, 10: 10,
              11: 11, 12: 13, 13: 12, 15: 5}
TOP = 64              # filas del fondo que pueden quedar debajo del HUD
NEAR_MAX_PX = 4       # (18/12) tiles casi iguales: a lo sumo 4 pixeles con otro color...
NEAR_COLOR_L1 = 1     # ...y ese color a distancia <= 1 (en pasos de 3 bits por canal) del original


def near_dedup(img):
    """Devuelve (imagen P con los tiles casi iguales unificados, cantidad de celdas cambiadas, pixeles cambiados)."""
    import numpy as np
    a = np.array(img)
    pal = np.array(img.getpalette()[:48]).reshape(16, 3).astype(int) >> 5   # lo que ve la VDP
    h, w = a.shape
    th, tw = h // 8, w // 8
    tl = a.reshape(th, 8, tw, 8).transpose(0, 2, 1, 3)
    ids, cell = {}, np.zeros((th, tw), int)
    for r in range(th):
        for c in range(tw):
            t = tl[r, c]
            k = min(x.tobytes() for x in (t, t[:, ::-1], t[::-1], t[::-1, ::-1]))
            cell[r, c] = ids.setdefault(k, len(ids))
    n = len(ids)
    rep = np.zeros((n, 8, 8), np.uint8)
    cnt = np.zeros(n, int)
    for r in range(th):
        for c in range(tw):
            i = cell[r, c]
            if cnt[i] == 0:
                rep[i] = tl[r, c]
            cnt[i] += 1
    # costo de cambiar un indice por otro: 0 si es el mismo o el color es casi igual, 1 si no
    d = np.abs(pal[:, None, :] - pal[None, :, :]).sum(2)
    cost = (d > NEAR_COLOR_L1).astype(np.int16)
    for s in (0, WATER_A, WATER_B):      # transparente y agua animada: NUNCA se cambian (costo prohibitivo), solo se pegan con ellos mismos
        cost[s, :] = 99
        cost[:, s] = 99
        cost[s, s] = 0
    var = np.stack([rep, rep[:, :, ::-1], rep[:, ::-1], rep[:, ::-1, ::-1]], 1).reshape(n, 4, 64)
    kept, mp = [], np.arange(n)
    for i in np.argsort(-cnt, kind='stable'):      # los mas usados quedan; los raros se pegan a ellos
        t = rep[i].reshape(64)
        if kept:
            cst = cost[var[kept], t[None, None, :]].sum(2).min(1)
            j = int(cst.argmin())
            if cst[j] <= NEAR_MAX_PX:
                mp[i] = kept[j]
                continue
        kept.append(int(i))
    out = a.reshape(th, 8, tw, 8).transpose(0, 2, 1, 3).copy()
    ncell = npx = 0
    for r in range(th):
        for c in range(tw):
            j = mp[cell[r, c]]
            if j == cell[r, c]:
                continue
            best = None
            for v in (rep[j], rep[j][:, ::-1], rep[j][::-1], rep[j][::-1, ::-1]):
                e = int((v != tl[r, c]).sum())
                if best is None or e < best[0]:
                    best = (e, v)
            out[r, c] = best[1]
            ncell += 1
            npx += best[0]
    res = Image.fromarray(out.transpose(0, 2, 1, 3).reshape(h, w).astype(np.uint8), 'P')
    res.putpalette(img.getpalette())
    return res, ncell, npx


def main():
    snew = Image.open(SRC_BG)
    sfg = Image.open(SRC_FG)
    assert snew.mode == 'P' and sfg.mode == 'P', 'las fuentes tienen que ser indexadas'
    assert snew.size == (W, SRC_BG_Y0 + H), 'el PNG nuevo tiene que ser %dx%d' % (W, SRC_BG_Y0 + H)
    pal = list(snew.getpalette()[:48])
    pal[0:3] = [0, 0, 0]          # el 0 pasa de magenta a NEGRO (color de fondo del VDP)
    pal[WATER_A * 3:WATER_A * 3 + 3] = pal[2 * 3:2 * 3 + 3]
    pal[WATER_B * 3:WATER_B * 3 + 3] = pal[4 * 3:4 * 3 + 3]
    # (15/12) El tono 9 (el oscuro del piso y de la franja de abajo, antes del agua) vuelve al de antes del ajuste del artista del 12/12:
    # (74,66,0) -> (42,37,1), en el Mega Drive (1,1,0) en vez de (2,2,0). Los demas tonos quedan como los dejo el artista.
    pal[9 * 3:9 * 3 + 3] = [42, 37, 1]
    # a 9 bits (rescomp trunca con >>5) los 14 colores del fondo tienen que ser distintos
    q = [tuple(v >> 5 for v in pal[i * 3:i * 3 + 3]) for i in range(14)]
    assert len(set(q)) == 14, 'hay colores que se funden a 9 bits: %s' % q

    bg = snew.crop((0, SRC_BG_Y0, W, SRC_BG_Y0 + H))
    px = bg.load()
    for y in range(H):
        for x in range(W):
            v = px[x, y]
            assert v < 14, 'el fondo nuevo no deberia usar los indices 14/15'
            if y >= WATER_ROW0 and v == 2:
                v = WATER_A
            elif y >= WATER_ROW0 and v == 4:
                v = WATER_B
            px[x, y] = v
    # salpicaduras de la vereda -> indices del agua (ver SPECK_ROW0)
    seen = set()
    nspeck = 0
    for y0 in range(SPECK_ROW0, WATER_ROW0):
        for x0 in range(W):
            if px[x0, y0] not in (2, 4) or (x0, y0) in seen:
                continue
            comp, todo = [], [(x0, y0)]
            seen.add((x0, y0))
            while todo:
                cx, cy = todo.pop()
                comp.append((cx, cy))
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = cx + dx, cy + dy
                        if (0 <= nx < W and SPECK_ROW0 <= ny < WATER_ROW0
                                and px[nx, ny] in (2, 4) and (nx, ny) not in seen):
                            seen.add((nx, ny))
                            todo.append((nx, ny))
            xs = [c[0] for c in comp]
            if len(comp) > SPECK_MAX or any(a <= min(xs) and max(xs) <= b for a, b in PIPE_TIPS):
                continue
            for cx, cy in comp:
                px[cx, cy] = WATER_A if px[cx, cy] == 2 else WATER_B
                nspeck += 1
    print('salpicaduras pasadas a los indices del agua: %d pixeles' % nspeck)
    bg.putpalette(pal)
    bg.save(os.path.join(D, 'bg_sewer_md.png'))

    # Los caños: mismo recorte de siempre, pasados primero a los indices del md
    # viejo (1->2 y 14->7 como antes) y de ahi a la paleta nueva.
    fg = sfg.crop((0, 0, W, H))
    fq = fg.load()
    for y in range(H):
        for x in range(W):
            v = fq[x, y]
            if v == 1:
                v = 2
            elif v == 14:
                v = 7
            assert v in OLD_MD2NEW, 'caño con el indice %d, sin equivalente en la paleta nueva' % v
            fq[x, y] = OLD_MD2NEW[v]
    fg.putpalette(pal)
    fg.save(os.path.join(D, 'bg_sewer_fg_md.png'), transparency=0)

    cols = [c for c in range(W // 8)
            if any(fq[c * 8 + x, y] for x in range(8) for y in range(TOP))]
    frames, frameOf = [], []
    for c in cols:
        key = tuple(fq[c * 8 + x, y] for y in range(TOP) for x in range(8))
        if key not in frames:
            frames.append(key)
        frameOf.append(frames.index(key))
    top = Image.new('P', (8 * max(1, len(frames)), TOP), 0)
    top.putpalette(pal)
    for c, fi in zip(cols, frameOf):
        top.paste(fg.crop((c * 8, 0, c * 8 + 8, TOP)), (fi * 8, 0))
    top.save(os.path.join(D, 'sewer_fg_top.png'), transparency=0)
    with open(os.path.join(ROOT, 'src', 'level3_1_fgtop.h'), 'w') as f:
        f.write('// GENERADO por tools/gen_level3_1_bg.py -- NO EDITAR A MANO\n')
        f.write('// Caños que pueden quedar debajo del HUD (ver fgTop en stage_level.h).\n')
        f.write('#ifndef _LEVEL3_1_FGTOP_H_\n#define _LEVEL3_1_FGTOP_H_\n')
        f.write('#define LVL31_FGTOP_N %d\n' % len(cols))
        f.write('#define LVL31_FGTOP_FRAMES %d\n' % len(frames))
        f.write('static const s16 lvl31FgTopX[LVL31_FGTOP_N] = { %s };\n'
                % ', '.join(str(c * 8) for c in cols))
        f.write('static const u8 lvl31FgTopF[LVL31_FGTOP_N] = { %s };\n'
                % ', '.join(str(i) for i in frameOf))
        f.write('#endif\n')
    fgt = set()
    for ty in range(H // 8):
        for tx in range(W // 8):
            t = tuple(fq[tx * 8 + x, ty * 8 + y] for y in range(8) for x in range(8))
            if any(t):
                fgt.add(t)
    print('caños: %d tiles (sin contar flips), %d columnas debajo del HUD (%d distintas)'
          % (len(fgt), len(cols), len(frames)))

    src_png = os.path.join(D, 'bg_sewer_md.png')
    tmpdir = None
    if os.environ.get('SEWER_NEAR', '1') != '0':
        import tempfile
        near, ncell, npx = near_dedup(Image.open(src_png))
        print('tiles casi iguales: %d celdas cambiadas, %d pixeles (%.2f%% del fondo)'
              % (ncell, npx, 100.0 * npx / (W * H)))
        tmpdir = tempfile.mkdtemp()
        src_png = os.path.join(tmpdir, 'bg_sewer_near.png')
        near.save(src_png)
    n, worst = stage_raw.build(src_png, D, 'bg_sewer')
    print('bg_sewer: %d tiles, peor caso %d (bgSlots de level3_1.c tiene que ser >=)'
          % (n, worst))


if __name__ == '__main__':
    main()
