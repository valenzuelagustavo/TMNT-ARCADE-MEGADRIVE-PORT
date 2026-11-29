#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_font_accents.py (29/11) -- fuentes con acentos para las ROM en espanol y portugues

Las fuentes del juego son ASCII 32..127 (un tile de 8x8 por caracter) y el dibujo de texto de SGDK
solo sabe ese rango. Los acentos entran en los lugares de las MINUSCULAS 'a'..'o' (que el juego no
usa: todo va en mayusculas), asi no hace falta tocar el dibujo de texto. Los textos los escriben con
las macros de src/text.h (A_ACU = "a", C_CED = "e", etc.); este script define a que glifo
corresponde cada letra:

    a=Á  b=À  c=Â  d=Ã  e=Ç  f=É  g=Ê  h=Í  i=Ó  j=Ô  k=Õ  l=Ú  m=Ñ  n=¿  o=¡

Cada glifo sale de la mayuscula de la MISMA fuente (mismo trazo y colores):
  - el cuerpo de la letra se comprime en vertical (se sacan las filas mas parecidas a su vecina)
    para dejar 2 filas libres arriba (acentos) o abajo (cedilla);
  - la marca del acento se dibuja con el color de relleno de la letra;
  - ¿ y ¡ son ? y ! dados vuelta en vertical.
Las fuentes originales NO se tocan: las nuevas van a res/images/lang/latin/ (las usan las ROM ES y PT;
tools/gen_lang_res.py cambia las rutas de los .res segun el idioma).

Uso (desde la raiz del proyecto):  python tools/gen_font_accents.py [--preview]
  --preview  ademas arma tools/_font_accents_preview.png (los acentos de cada fuente, ampliados)
"""
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
IMG = os.path.join(ROOT, 'res', 'images')
OUT = os.path.join(IMG, 'lang', 'latin')

# (png de origen relativo a res/images, disposicion: 'row' = 1 x N tiles, 'grid' = 16 tiles por fila)
FONTS = [
    ('font/font_tmnt_arcade.png',   'row'),
    ('font/font_tmnt_arcade_2.png', 'row'),
    ('option_menu/option_font.png', 'row'),
    ('font/font_default_raw.png',   'grid'),
]

# letra del juego -> (mayuscula base, marca).  Orden = 'a', 'b', 'c'...
SLOTS = [
    ('a', 'A', 'acute'), ('b', 'A', 'grave'), ('c', 'A', 'circ'), ('d', 'A', 'tilde'),
    ('e', 'C', 'cedilla'),
    ('f', 'E', 'acute'), ('g', 'E', 'circ'),
    ('h', 'I', 'acute'),
    ('i', 'O', 'acute'), ('j', 'O', 'circ'), ('k', 'O', 'tilde'),
    ('l', 'U', 'acute'),
    ('m', 'N', 'tilde'),
    ('n', '?', 'flip'), ('o', '!', 'flip'),
]

# Marcas de 2 filas x 8 columnas ('#' = pixel). Quedan centradas sobre el cuerpo de la letra.
MARKS = {
    'acute':  ['....##..',
               '...##...'],
    'grave':  ['..##....',
               '...##...'],
    'circ':   ['...##...',
               '..#..#..'],
    'tilde':  ['..##..#.',
               '.#..##..'],
}
CEDILLA = ['...##...',
           '..##....']


def get_tile(a, i, grid):
    if grid == 'row':
        return a[:, i * 8:(i + 1) * 8].copy()
    x, y = (i % 16) * 8, (i // 16) * 8
    return a[y:y + 8, x:x + 8].copy()


def put_tile(a, i, grid, t):
    if grid == 'row':
        a[:, i * 8:(i + 1) * 8] = t
    else:
        x, y = (i % 16) * 8, (i // 16) * 8
        a[y:y + 8, x:x + 8] = t


def idx(ch):
    return ord(ch) - 32


def squeeze(rows, n):
    """Saca filas hasta que queden n: siempre la mas parecida a sus vecinas (nunca la primera ni la ultima)."""
    rows = [r.copy() for r in rows]
    while len(rows) > n:
        best, bi = None, None
        for i in range(1, len(rows) - 1):
            d = int((rows[i] != rows[i - 1]).sum()) + int((rows[i] != rows[i + 1]).sum())
            if best is None or d < best:
                best, bi = d, i
        del rows[bi]
    return rows


def fill_color(t):
    v = t[t != 0]
    return int(np.bincount(v).argmax())


def make_glyph(a, grid, base, kind, span, body_h):
    r0, r1 = span
    t = get_tile(a, idx(base), grid)
    out = np.zeros((8, 8), np.uint8)
    if kind == 'flip':
        # ? y ! dados vuelta dentro de su propio rango de filas
        body = t[r0:r1 + 1][::-1]
        out[r0:r1 + 1] = body
        return out
    rows = [t[r] for r in range(r0, r1 + 1)]
    if base == 'I':
        # La I tiene barra arriba y abajo: con el acento encima se lee "f" o "£". La I acentuada va SIN barras
        # (solo el palo, como una i minuscula) y con una fila de aire debajo del acento.
        body_h -= 1
        rows = [t[(r0 + r1) // 2].copy() for _ in range(body_h)]
    if kind == 'cedilla':
        rows = squeeze(rows, body_h)
        for k, r in enumerate(rows):
            out[r0 + k] = r
        c = fill_color(t)
        for k, line in enumerate(CEDILLA):
            for x, ch in enumerate(line):
                if ch == '#':
                    out[r0 + body_h + k, x] = c
        return out
    # acentos arriba: el cuerpo termina en la linea base (r1) y arriba quedan 2 filas
    rows = squeeze(rows, body_h)
    top = r1 - body_h + 1
    for k, r in enumerate(rows):
        out[top + k] = r
    c = fill_color(t)
    # centrar la marca sobre el cuerpo (columnas ocupadas por la letra)
    cols = np.where((out[top:r1 + 1] != 0).any(0))[0]
    shift = 0
    if len(cols):
        shift = int(round((cols.min() + cols.max()) / 2.0 - 3.5))
    for k, line in enumerate(MARKS[kind]):
        for x, ch in enumerate(line):
            xx = x + shift
            if ch == '#' and 0 <= xx < 8:
                out[top - 2 + k, xx] = c
    return out


def process(src, layout):
    im = Image.open(os.path.join(IMG, src))
    a = np.array(im)
    # filas que usan las mayusculas de ESTA fuente (linea base y tope)
    used = np.zeros(8, bool)
    for ch in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ':
        used |= (get_tile(a, idx(ch), layout) != 0).any(1)
    rows = np.where(used)[0]
    r0, r1 = int(rows.min()), int(rows.max())
    body_h = min(r1 - r0 + 1, r1 - 1)          # deja 2 filas libres arriba (las marcas)
    b = a.copy()
    for slot, base, kind in SLOTS:
        put_tile(b, idx(slot), layout, make_glyph(a, layout, base, kind, (r0, r1), body_h))
    out_im = Image.fromarray(b, 'P')
    out_im.putpalette(im.getpalette())
    kw = {}
    if 'transparency' in im.info:
        kw['transparency'] = im.info['transparency']
    os.makedirs(OUT, exist_ok=True)
    name = os.path.basename(src)
    out_im.save(os.path.join(OUT, name), **kw)
    print('%-28s filas %d..%d, cuerpo %d filas -> lang/latin/%s' % (src, r0, r1, body_h, name))
    return im, out_im, layout


def preview(results):
    S = 6
    letters = [s[0] for s in SLOTS]
    rows = []
    for im, out_im, layout in results:
        pal = im.getpalette()
        a = np.array(out_im)
        strip = np.zeros((8, 8 * len(letters) * 2), np.uint8)
        for k, ch in enumerate(letters):
            strip[:, k * 8:(k + 1) * 8] = get_tile(a, idx(ch), layout)
        # al lado, las mayusculas normales para comparar altura
        for k, ch in enumerate('AACAECEEIOOUN?!'):
            strip[:, (len(letters) + k) * 8:(len(letters) + k + 1) * 8] = get_tile(a, idx(ch), layout)
        rgb = np.zeros(strip.shape + (3,), np.uint8)
        # fondo oscuro, color del glifo segun la paleta (indice mas brillante)
        for v in np.unique(strip):
            if v:
                rgb[strip == v] = pal[v * 3:v * 3 + 3]
        rgb[strip == 0] = (40, 40, 60)
        big = np.kron(rgb, np.ones((S, S, 1), np.uint8))
        rows.append(big)
    W = max(r.shape[1] for r in rows)
    H = sum(r.shape[0] + 8 for r in rows)
    sheet = np.full((H, W, 3), 20, np.uint8)
    y = 0
    for r in rows:
        sheet[y:y + r.shape[0], :r.shape[1]] = r
        y += r.shape[0] + 8
    Image.fromarray(sheet).save(os.path.join(ROOT, 'tools', '_font_accents_preview.png'))
    print('tools/_font_accents_preview.png', sheet.shape[1], 'x', sheet.shape[0])


def main():
    results = [process(src, layout) for src, layout in FONTS]
    if '--preview' in sys.argv:
        preview(results)


if __name__ == '__main__':
    main()
