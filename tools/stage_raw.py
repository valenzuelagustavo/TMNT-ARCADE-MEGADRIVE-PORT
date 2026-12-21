#!/usr/bin/env python3
# =============================================================================
# stage_raw.py  (26/09) -- fondos de stage_bg.c en FORMATO ANCHO
# =============================================================================
# Un IMAGE de rescomp guarda el indice del tile en 11 bits: un fondo con mas
# de 2048 tiles unicos no entra. Este modulo arma, a partir de un png
# indexado, los dos BIN que lee sbgInitRaw() (ver SbgRaw en stage_bg.h):
#
#   <name>_tiles.bin  tiles 4bpp como SGDK (32 bytes por tile, big-endian)
#   <name>_map.bin    u16 big-endian por celda, fila por fila:
#                     bits 0-11 indice, bit 13 flip H, bit 14 flip V
#
# Deduplica con flips. El tile 0 es el vacio (todo indice 0 = transparente).
# La paleta la toma rescomp del mismo png (PALETTE).
#
# Lo usa tools/gen_level5_1.py (freeway).
#
# (18/10) build_cols(): ademas arma el DICCIONARIO DE COLUMNAS (lo usa
# tools/gen_level6_skate_cols.py, patinetas): las columnas unicas del mapa,
# cada una con sus TH celdas seguidas (<name>_cols.bin), y por cada columna de
# la imagen el desplazamiento (en u16) de la suya (<name>_coloff.bin, u16 BE).
# Es lo que lee sbgInitRaw() cuando SbgRaw.colOff no es NULL.
# =============================================================================
import os, struct
from PIL import Image


def build(png, out_dir, name, max_tiles=4096):
    # (21/10) max_tiles: con 8192 el indice usa tambien el bit 12 (13 bits),
    # que el formato ancho tenia libre (ver SBG_RAW_INDEX_MASK). La nieve.
    im = Image.open(png)
    assert im.mode == 'P'
    W, H = im.size
    assert W % 8 == 0 and H % 8 == 0
    TW, TH = W // 8, H // 8
    px = im.load()

    def tile_at(tx, ty):
        return tuple(tuple(px[tx * 8 + x, ty * 8 + y] for x in range(8)) for y in range(8))

    def hflip(t): return tuple(r[::-1] for r in t)
    def vflip(t): return t[::-1]

    tiles = [tuple((0,) * 8 for _ in range(8))]
    index = {tiles[0]: (0, 0)}
    cells = []
    for ty in range(TH):
        for tx in range(TW):
            t = tile_at(tx, ty)
            hit = None
            for fl, v in ((0, t), (1, hflip(t)), (2, vflip(t)), (3, vflip(hflip(t)))):
                if v in index:
                    i, f0 = index[v]
                    hit = (i, f0 ^ fl)
                    break
            if hit is None:
                i = len(tiles)
                tiles.append(t)
                index[t] = (i, 0)
                hit = (i, 0)
            i, fl = hit
            assert i < max_tiles, 'mas de %d tiles unicos' % max_tiles
            cells.append(i | ((fl & 1) << 13) | ((fl >> 1) << 14))

    with open(os.path.join(out_dir, name + '_tiles.bin'), 'wb') as f:
        for t in tiles:
            for row in t:
                f.write(bytes(((row[k] << 4) | row[k + 1]) for k in range(0, 8, 2)))
    with open(os.path.join(out_dir, name + '_map.bin'), 'wb') as f:
        for c in cells:
            f.write(struct.pack('>H', c))

    # Peor caso de tiles distintos en 42 columnas (para el cache de stage_bg).
    cols = [set(cells[r * TW + c] & 0x1FFF for r in range(TH)) - {0} for c in range(TW)]
    worst = max(len(set().union(*cols[c:c + 42])) for c in range(TW - 41))
    print(f'{TW}x{TH} celdas, {len(tiles)} tiles, peor caso en 42 columnas: {worst}')
    build.cells = (cells, TW, TH)
    return len(tiles), worst


def build_cols(png, out_dir, name):
    n, worst = build(png, out_dir, name)
    cells, TW, TH = build.cells
    uniq, off = {}, []
    data = []
    for c in range(TW):
        col = tuple(cells[r * TW + c] for r in range(TH))
        if col not in uniq:
            uniq[col] = len(data)
            data.extend(col)
        off.append(uniq[col])
    assert len(data) < 65536
    with open(os.path.join(out_dir, name + '_cols.bin'), 'wb') as f:
        f.write(struct.pack('>%dH' % len(data), *data))
    with open(os.path.join(out_dir, name + '_coloff.bin'), 'wb') as f:
        f.write(struct.pack('>%dH' % len(off), *off))
    print(f'{len(uniq)} columnas unicas: {len(data) * 2 + len(off) * 2} bytes (mapa entero {TW * TH * 2})')
    return n, worst


# =============================================================================
# (18/12, DEVLOG 467) Ayudas para los fondos de las patinetas (gen_level6_skate_cols.py)
# =============================================================================

def unify_md_equivalent(img):
    """Los indices de la paleta que la Mega Drive ve IGUAL (rescomp trunca cada canal con >> 5) pasan al mas chico.
    Es SIN PERDIDA en la consola (mismo color en pantalla) y hace que tiles que solo difieren en esos indices cuenten
    como uno. Nunca se mezcla un indice con el 0 (transparente). Devuelve (imagen P nueva, {indice: indice})."""
    import numpy as np
    pal = img.getpalette()[:48]
    seen, m = {}, {}
    for i in range(16):
        k = tuple(pal[i * 3 + c] >> 5 for c in range(3))
        j = seen.setdefault(k, i)
        m[i] = j if (i == 0 or j != 0) else i
    lut = np.array([m[i] for i in range(16)] + [0] * 240, np.uint8)
    out = Image.fromarray(lut[np.array(img)], 'P')
    out.putpalette(img.getpalette())
    return out, m


def static_slots(cells, TW, TH, wrap_w, junctions, win=46):
    """Slot FIJO de VRAM para cada tile (el mismo para todo el recorrido), tal que dos tiles que alguna vez estan a la
    vez en ventana (win columnas seguidas) nunca comparten slot. La ruta se repite (columnas 0..wrap_w-1, ciclica) y desde
    cualquiera de las columnas 'junctions' sigue el tramo final (columnas wrap_w..TW-1, la ultima se queda). El tile 0 (vacio)
    toma el slot 0 y no cuenta. Devuelve (slot_de_cada_tile [len = n tiles], cantidad de slots usados contando el 0)."""
    import numpy as np
    tiles_of = []
    ntile = 0
    for c in range(TW):
        s = set(cells[r * TW + c] & 0x1FFF for r in range(TH)) - {0}
        tiles_of.append(s)
        if s: ntile = max(ntile, max(s) + 1)
    U = np.zeros((ntile, TW), bool)
    for c, s in enumerate(tiles_of):
        for t in s: U[t, c] = True
    seqs = [[(p + k) % wrap_w for k in range(win)] for p in range(wrap_w)]      # ventanas de la ruta ciclica
    tail = list(range(wrap_w, TW))
    for j in junctions:
        seq = [(j - win + 1 + k) % wrap_w for k in range(win - 1)] + tail + [TW - 1] * win
        for p in range(len(seq) - win + 1):
            seqs.append(seq[p:p + win])
    L = np.zeros((ntile, len(seqs)), np.float32)
    for k, cols in enumerate(seqs):
        L[:, k] = U[:, sorted(set(cols))].any(1)
    adj = (L @ L.T) > 0
    np.fill_diagonal(adj, False)
    used = U.any(1)
    # DSATUR
    slot = np.full(ntile, -1, int)
    deg = adj.sum(1)
    sat = [set() for _ in range(ntile)]
    todo = set(int(t) for t in np.nonzero(used)[0])
    while todo:
        t = max(todo, key=lambda x: (len(sat[x]), deg[x], -x))
        c = 1
        while c in sat[t]: c += 1
        slot[t] = c
        todo.discard(t)
        for u in np.nonzero(adj[t])[0]:
            sat[int(u)].add(c)
    slot[~used] = 0
    # verificacion independiente: en cada ventana, tiles distintos -> slots distintos
    for cols in seqs:
        ts = set()
        for c in set(cols): ts |= tiles_of[c]
        ss = [int(slot[t]) for t in ts]
        assert len(ss) == len(set(ss)), 'dos tiles de una misma ventana comparten slot'
    return slot, int(slot.max()) + 1, max(len(set().union(*[tiles_of[c] for c in set(cols)])) for cols in seqs)


def build_cols_static(png, out_dir, name, wrap_w, junctions, win=46):
    """build_cols + el cache ESTATICO (ver static_slots). Ademas de <name>_cols/_coloff/_tiles/_map escribe:
       <name>_rcols.bin   mismas columnas unicas (mismo desplazamiento que _coloff) pero RESUELTAS: por celda los flips
                          (bits 11/12 de un atributo) + el slot fijo del tile; el tile vacio es el slot 0.
       <name>_up.bin      por columna unica: n y los n tiles distintos (no vacios) que usa (u16).
       <name>_upoff.bin   por columna de la imagen: donde empieza su lista en _up (u16).
       <name>_slot.bin    por tile: su slot fijo (u16).
    Devuelve (cantidad de tiles, cantidad de slots incluido el 0)."""
    n, worst = build_cols(png, out_dir, name)
    cells, TW, TH = build.cells
    slot, nslots, wmax = static_slots(cells, TW, TH, wrap_w, junctions, win)
    uniq, up, upoff, rc = {}, [], [], []
    for c in range(TW):
        col = tuple(cells[r * TW + c] for r in range(TH))
        if col not in uniq:
            ts = sorted(set(e & 0x1FFF for e in col) - {0})
            uniq[col] = len(up)
            up.extend([len(ts)] + ts)
            rc.extend(((e & 0x6000) >> 2) | int(slot[e & 0x1FFF]) if (e & 0x1FFF) else 0 for e in col)
        upoff.append(uniq[col])
    assert len(up) < 65536 and len(rc) < 65536
    nt = len(slot)
    # la tabla de slots cubre TODOS los tiles del tileset (los que ninguna columna usa quedan en 0)
    nt = max(nt, n)
    slots16 = [int(slot[i]) if i < len(slot) else 0 for i in range(nt)]
    for fn, data in (('_rcols', rc), ('_up', up), ('_upoff', upoff), ('_slot', slots16)):
        with open(os.path.join(out_dir, name + fn + '.bin'), 'wb') as f:
            f.write(struct.pack('>%dH' % len(data), *data))
    print(f'cache estatico: {nslots} slots (peor ventana de {win} columnas: {wmax} tiles), '
          f'rcols {len(rc) * 2} B + up {len(up) * 2} B + upoff {len(upoff) * 2} B + slot {len(slots16) * 2} B')
    return n, nslots
