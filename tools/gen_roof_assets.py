# -*- coding: utf-8 -*-
"""
gen_roof_assets.py - Genera los assets de la cinematica del rescate de April
(SCENE_CINEMATIC_FIRE) para la MegaDrive a partir del arte suelto de
res/images/roof_april_scene/Assets/.

Salida: res/images/roof_april_scene/genesis/roof_*.png (PNG indexados, <=16
colores, indice 0 SIEMPRE reservado a transparencia, paletas COMPARTIDAS entre
los assets que conviven en pantalla para no gastar lineas de paleta de mas).

(10/11) OJO: roof_bg_a y roof_bg_c (y su loop de abajo) quedaron OBSOLETOS: las escenas A y C ahora salen
de tools/gen_roof_layers.py (dos capas). Aca solo sigue vigente roof_bg_b (recorte de TELA 1.png, idx 0 negro).

Mapa de paletas que produce (ver cinematic_fire.c):
    Escena A : PAL0 roof_bg_a | PAL1 roof_climb | PAL2 roof_splinter | PAL3 roof_baloon
    Escena B : PAL0 roof_bg_b | PAL1 roof_far + roof_near (MISMA paleta)
    Escena C : PAL0 roof_bg_c | PAL1 roof_far + roof_near (MISMA paleta)

(09/11) Las tortugas, Splinter y los globos ya NO salen del arte suelto de Assets/ sino de las dos
hojas nuevas del artista (res/images/roof_april_scene/genesis/):
    "Arcade - Teenage Mutant Ninja Turtles.png"    escena A: las 4 apoyadas (con sombra), las 4 en el
                                                    aire (de espaldas), Splinter (2 poses), los 2 globos
    "Arcade - Teenage Mutant Ninja Turtles 2.png"   escena B: las 4 tortugas cayendo (tamano "cerca")
Traen una paleta unica de 15 colores del arcade (la tira de muestras de arriba a la izquierda se ignora):
todo lo de las escenas A y B usa ESA paleta (mismos indices, sin recuantizar). El arte viejo esta
en old_assets_bak/ (hojas generadas) y en Assets/ (suelto).

Uso:  python3 tools/gen_roof_assets.py
"""
import os
from PIL import Image

ROOT   = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC    = os.path.join(ROOT, 'res', 'images', 'roof_april_scene')
ASSETS = os.path.join(SRC, 'Assets')
OUT    = os.path.join(SRC, 'genesis')
os.makedirs(OUT, exist_ok=True)

# Orden de las tortugas = el del resto del juego (personajeSeleccionado)
TURTLES = ['leo', 'mike', 'don', 'raph']

# --------------------------------------------------------------------------
# Utilidades de color: la MegaDrive tiene 3 bits por componente (0,2,4..14).
# Cuantizamos a esa rejilla para que dos fuentes distintas que "ven" el mismo
# color caigan en la MISMA entrada de paleta.
# --------------------------------------------------------------------------
def md_quant(rgb):
    return tuple((c >> 5) * 36 for c in rgb[:3])


def load_rgba(name):
    """Abre un PNG de Assets/ respetando su indice transparente."""
    return Image.open(os.path.join(ASSETS, name)).convert('RGBA')


def collect_colors(images, reserve0=(0, 0, 0)):
    """Paleta compartida: indice 0 reservado (transparencia) + colores usados."""
    pal = [reserve0]
    for im in images:
        px = im.load()
        w, h = im.size
        for y in range(h):
            for x in range(w):
                r, g, b, a = px[x, y]
                if a < 128:
                    continue
                c = md_quant((r, g, b))
                if c not in pal[1:]:      # pal[0] esta reservado
                    pal.append(c)
    return pal


def build_indexed(rgba, palette, transparent=True):
    """RGBA -> modo P usando 'palette' (lista de RGB ya cuantizados).

    OJO: el indice 0 es SIEMPRE transparencia en la MegaDrive. Nunca puede ser
    destino de un pixel opaco aunque el color coincida (el negro del contorno
    tiene que vivir en un indice >= 1 o los contornos se vuelven agujeros)."""
    w, h = rgba.size
    out = Image.new('P', (w, h), 0)
    px_in, px_out = rgba.load(), out.load()
    lut = {c: i for i, c in enumerate(palette) if i > 0}
    for y in range(h):
        for x in range(w):
            r, g, b, a = px_in[x, y]
            if transparent and a < 128:
                px_out[x, y] = 0
                continue
            c = md_quant((r, g, b))
            i = lut.get(c)
            if i is None:                  # color no listado: al mas cercano
                i = min(range(1, len(palette)),
                        key=lambda k: sum((palette[k][j] - c[j]) ** 2 for j in range(3)))
                lut[c] = i
            px_out[x, y] = i
    flat = []
    for c in palette:
        flat += list(c)
    flat += [0, 0, 0] * (256 - len(palette))
    out.putpalette(flat)
    if transparent:
        # Declarar el indice 0 como transparente en el propio PNG. rescomp no
        # lo necesita (en la MegaDrive el indice 0 es transparente por
        # hardware), pero sin esto el arte se abre con fondo negro opaco en
        # Aseprite y en tools/preview_roof.py.
        out.info['transparency'] = 0
    return out


def unique_tiles(im):
    """Tiles 8x8 unicos (lo que realmente va a gastar en VRAM tras el dedup)."""
    px, (w, h) = im.load(), im.size
    seen = set()
    for ty in range(h // 8):
        for tx in range(w // 8):
            seen.add(bytes(px[tx * 8 + x, ty * 8 + y]
                           for y in range(8) for x in range(8)))
    return len(seen)


def save(name, im, note=''):
    path = os.path.join(OUT, name)
    if 'transparency' in im.info:
        im.save(path, transparency=0)
    else:
        im.save(path)
    w, h = im.size
    print('  %-20s %3dx%-3d  %2d col  %2dx%-2d tiles  unicos=%4d  %s'
          % (name, w, h, len(set(im.tobytes())), w // 8, h // 8,
             unique_tiles(im), note))


def bbox_opaque(rgba):
    """Caja del contenido opaco (None si esta todo transparente)."""
    px, (w, h) = rgba.load(), rgba.size
    x0, y0, x1, y1 = w, h, -1, -1
    for y in range(h):
        for x in range(w):
            if px[x, y][3] >= 128:
                if x < x0: x0 = x
                if y < y0: y0 = y
                if x > x1: x1 = x
                if y > y1: y1 = y
    return None if x1 < 0 else (x0, y0, x1, y1)


def paste_centered(src, cell_w, cell_h):
    """Pega el CONTENIDO de src centrado en una celda cell_w x cell_h.

    Centrar por la caja del contenido es lo que hace que el swap chico->grande
    de la escena B no pegue un salto: las dos versiones son la MISMA pose a dos
    tamanos, asi que si las dos quedan centradas en su celda alcanza con dibujar
    las dos celdas con el mismo centro de pantalla."""
    out = Image.new('RGBA', (cell_w, cell_h), (0, 0, 0, 0))
    bb = bbox_opaque(src)
    if bb is None:
        return out
    x0, y0, x1, y1 = bb
    crop = src.crop((x0, y0, x1 + 1, y1 + 1))
    out.paste(crop, ((cell_w - crop.width) // 2, (cell_h - crop.height) // 2))
    return out


# ==========================================================================
# 1) FONDOS - uno por escena, cada uno con su propia paleta (PAL0)
# ==========================================================================
# Los tres son opacos de punta a punta y NO usan el indice 0, asi que se
# reindexan tal cual: el indice 0 queda libre y el color de backdrop del VDP
# (negro) es lo que se ve durante los cortes y el wipe.
print('Fondos (PAL0 de cada escena):')
for out_name, src_name in (('roof_bg_a.png', 'april_building_a.png'),
                           ('roof_bg_c.png', 'april_building_b.png')):
    rgba = load_rgba(src_name)
    pal  = collect_colors([rgba])
    assert len(pal) <= 16, '%s no entra en 16 colores (%d)' % (src_name, len(pal))
    save(out_name, build_indexed(rgba, pal, transparent=False), src_name)

# (10/11) roof_bg_b (escena B, el edificio visto desde abajo) sale de la TELA 1 del artista (paleta
# mejorada, 13 colores, indice 0 sin usar): 320x240 con la tira de muestras arriba (16 filas) y barras
# negras a los costados; la imagen es el recorte de 256x224 que queda dentro. Indices tal cual.
tela1 = Image.open(os.path.join(OUT, 'TELA 1.png'))
assert tela1.mode == 'P' and tela1.size == (320, 240)
bg_b = tela1.crop((32, 16, 288, 240))
assert 0 not in set(bg_b.getdata()), 'roof_bg_b no puede usar el indice 0'
_p = list(bg_b.getpalette())
_p[0:3] = [0, 0, 0]          # entrada 0 = NEGRO (backdrop del VDP); el arte la trae magenta
bg_b.putpalette(_p)
bg_b.save(os.path.join(OUT, 'roof_bg_b.png'))
print('  roof_bg_b.png <- TELA 1.png (recorte 256x224, %d colores)' % len(set(bg_b.getdata())))

# ==========================================================================
# 2) HOJAS NUEVAS DEL ARTISTA (paleta unica de 15 colores, indice 0 = transparente)
# ==========================================================================
NEWA = os.path.join(OUT, 'Arcade - Teenage Mutant Ninja Turtles.png')
NEWB = os.path.join(OUT, 'Arcade - Teenage Mutant Ninja Turtles 2.png')
STRIP_H = 10                      # filas de arriba: la tira de muestras de la paleta
imgA = Image.open(NEWA)
imgB = Image.open(NEWB)
assert imgA.mode == 'P' and imgB.mode == 'P'
assert imgA.getpalette()[:48] == imgB.getpalette()[:48], 'las dos hojas deben compartir paleta'
PAL = imgA.getpalette()[:48] + [0, 0, 0] * 240      # 256 entradas
pxA, pxB = imgA.load(), imgB.load()


def region(px, x0, y0, x1, y1, keep=None):
    """Recorte (x0..x1, y0..y1 inclusive) como lista de (x, y, indice); keep(x, y) filtra."""
    pts = []
    for y in range(max(y0, STRIP_H), y1 + 1):
        for x in range(x0, x1 + 1):
            if px[x, y] != 0 and (keep is None or keep(x, y)):
                pts.append((x, y, px[x, y]))
    return pts


def box(pts):
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    return min(xs), min(ys), max(xs), max(ys)


def blank(w, h):
    im = Image.new('P', (w, h), 0)
    im.putpalette(PAL)
    im.info['transparency'] = 0
    return im


def put(dst, pts, ox, oy):
    """Pega los puntos con su caja en (ox, oy) de dst."""
    x0, y0, _, _ = box(pts)
    d = dst.load()
    for x, y, c in pts:
        X, Y = ox + x - x0, oy + y - y0
        assert 0 <= X < dst.width and 0 <= Y < dst.height, 'se sale de la celda'
        d[X, Y] = c


# --- Escena A: las 4 apoyadas (con sombra) y las 4 en el aire -----------------------
# Leo/Mike/Raph/Don apoyados salen de los 4 bultos de la izquierda; Raph y Don se tocan (se pisan las
# cajas) y se separan por columna: Raph = x <= 38 (y < 80) o la punta del sai (x <= 40, y <= 53).
def raph_k(x, y):
    return x <= 38 and y < 80 or (x <= 40 and y <= 53)


STAND = {                                     # fila: puntos del cuadro 0 (apoyado)
    'leo':  region(pxA, 96, 58, 125, 107),
    'mike': region(pxA, 68, 49, 95, 99),
    'don':  region(pxA, 14, 29, 65, 99, lambda x, y: not raph_k(x, y)),
    'raph': region(pxA, 14, 29, 65, 99, raph_k),
}
RUN_X = {'leo': (156, 200), 'mike': (203, 246), 'don': (248, 293), 'raph': (299, 344)}
RUN = {t: region(pxA, RUN_X[t][0], 30, RUN_X[t][1], 100) for t in TURTLES}

# Donde iba el contenido de cada cuadro en la hoja vieja (caja de arriba a la izquierda): el arte
# nuevo mide LO MISMO, asi que cae en el mismo lugar y las posiciones/arcos de cinematic_fire.c
# no cambian.
CLIMB_OLD = {'leo':  ((13, 14), (7, 6)),  'mike': ((15, 13), (7, 14)),
             'don':  ((15, 13), (7, 2)),  'raph': ((16, 15), (7, 14))}
CLIMB_W, CLIMB_H = 56, 64
print('Escena A - hoja del grupo trepando (PAL1):')
climb = blank(CLIMB_W * 2, CLIMB_H * len(TURTLES))
for row, t in enumerate(TURTLES):
    for fr, pts in enumerate((STAND[t], RUN[t])):
        ox, oy = CLIMB_OLD[t][fr]
        put(climb, pts, fr * CLIMB_W + ox, row * CLIMB_H + oy)
        x0, y0, x1, y1 = box(pts)
        print('   %-5s cuadro %d  %2dx%-2d' % (t, fr, x1 - x0 + 1, y1 - y0 + 1))
save('roof_climb.png', climb, 'arte nuevo, 15 colores del arcade')


# Reducir un cuadro indexado a num/den SIN colores nuevos: cada pixel nuevo toma el color que mas
# cubre su caja de la fuente (el contorno pesa x2, asi no se pierden las lineas finas); si menos de la
# mitad esta ocupada queda transparente.
def shrink(im, num, den, outline=1, cw=None, ch=None):
    w, h = im.size
    nw, nh = (w * num) // den, (h * num) // den
    out = blank(nw, nh)
    sp, dp = im.load(), out.load()
    for y in range(nh):
        y0, y1 = (y * den) // num, max(((y + 1) * den) // num, (y * den) // num + 1)
        for x in range(nw):
            x0, x1 = (x * den) // num, max(((x + 1) * den) // num, (x * den) // num + 1)
            cnt, tot = {}, 0
            for yy in range(y0, min(y1, h)):
                for xx in range(x0, min(x1, w)):
                    tot += 1
                    c = sp[xx, yy]
                    if c:
                        cnt[c] = cnt.get(c, 0) + (2 if c == outline else 1)
            occ = sum(1 for yy in range(y0, min(y1, h)) for xx in range(x0, min(x1, w)) if sp[xx, yy])
            if cnt and occ * 2 >= tot:
                dp[x, y] = max(cnt, key=lambda k: (cnt[k], k))
    return out


# Segundo tamano del grupo (los dos ultimos saltos, sobre la fachada): la celda ENTERA a 2/3.
CLIMB_FAR_W, CLIMB_FAR_H = 40, 48
_cw, _ch = CLIMB_W * 2 // 3, CLIMB_H * 2 // 3
climb_far = blank(CLIMB_FAR_W * 2, CLIMB_FAR_H * len(TURTLES))
for row in range(len(TURTLES)):
    for fr in range(2):
        cell = climb.crop((fr * CLIMB_W, row * CLIMB_H, (fr + 1) * CLIMB_W, (row + 1) * CLIMB_H))
        cell.putpalette(PAL)
        small = shrink(cell, 2, 3)
        climb_far.paste(small, (fr * CLIMB_FAR_W + (CLIMB_FAR_W - _cw) // 2,
                                row * CLIMB_FAR_H + (CLIMB_FAR_H - _ch)))
save('roof_climb_far.png', climb_far, '2/3 de roof_climb')

# --- Splinter (2 poses) y globos -----------------------------------------------------
SPL_W, SPL_H = 48, 64
print('Escena A - Splinter y globos:')
spl = blank(SPL_W * 2, SPL_H)
put(spl, region(pxA, 29, 131, 57, 182), 7, 12)       # la caja vieja: (7,12) y (7,2)
put(spl, region(pxA, 71, 121, 107, 182), SPL_W + 7, 2)
save('roof_splinter.png', spl, '2 poses de 48x64 (idle)')
bal = blank(64 * 2, 32)
put(bal, region(pxA, 156, 145, 219, 176), 0, 0)
put(bal, region(pxA, 243, 145, 306, 176), 64, 0)
save('roof_baloon.png', bal, 'frame 0 = FIRE!!, frame 1 = HANG ON APRIL')

# ==========================================================================
# 3) ESCENA B - las 4 tortugas cayendo: "cerca" = el arte nuevo, "lejos" y "chica" = reducciones
# ==========================================================================
# El arcade no escala sprites: sustituye por tamanos. La hoja nueva trae el tamano grande; el "lejos"
# es el grande a 2/3 y el "chico" (punto de fuga) el "lejos" a 2/3 (4/9). Cada uno va centrado por su
# caja: dibujar los tres en el mismo centro de pantalla no pega un salto.
FAR_W,  FAR_H  =  72,  88
NEAR_W, NEAR_H = 112, 120        # (09/11) 104 -> 112: Mike nuevo mide 108 de ancho
TINY_W, TINY_H =  48,  64
FALL_X = [(2, 104), (110, 217), (229, 310), (321, 415)]   # leo, mike, don, raph
print('Escena B - cayendo (PAL1): cerca / lejos / chico')
near = blank(NEAR_W, NEAR_H * 4)
far  = blank(FAR_W,  FAR_H  * 4)
tiny = blank(TINY_W, TINY_H * 4)


def centered(dst, pts, row, cw, ch):
    x0, y0, x1, y1 = box(pts)
    w, h = x1 - x0 + 1, y1 - y0 + 1
    assert w <= cw and h <= ch, 'no entra en la celda: %dx%d > %dx%d' % (w, h, cw, ch)
    put(dst, pts, (cw - w) // 2, row * ch + (ch - h) // 2)


def tight(pts):
    """Los puntos como imagen indexada recortada a su caja."""
    x0, y0, x1, y1 = box(pts)
    im = blank(x1 - x0 + 1, y1 - y0 + 1)
    d = im.load()
    for x, y, c in pts:
        d[x - x0, y - y0] = c
    return im


def points(im):
    return [(x, y, im.getpixel((x, y))) for y in range(im.height) for x in range(im.width)
            if im.getpixel((x, y))]


for row, (a, b) in enumerate(FALL_X):
    pts = region(pxB, a, STRIP_H, b, imgB.height - 1)
    centered(near, pts, row, NEAR_W, NEAR_H)
    f_pts = points(shrink(tight(pts), 2, 3))
    centered(far, f_pts, row, FAR_W, FAR_H)
    t_pts = points(shrink(tight(f_pts), 2, 3))
    centered(tiny, t_pts, row, TINY_W, TINY_H)
save('roof_near.png', near, 'arte nuevo')
save('roof_far.png',  far,  'near a 2/3')
save('roof_tiny.png', tiny, 'far a 2/3')

print('\nListo. Recorda que rescomp deduplica tiles: los "unicos" de arriba son'
      '\nlo que cada asset va a ocupar de verdad en VRAM.')
