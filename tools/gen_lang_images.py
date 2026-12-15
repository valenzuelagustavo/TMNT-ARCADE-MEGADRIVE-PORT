#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_lang_images.py (29/11) -- imagenes con TEXTO DIBUJADO para las ROM en espanol y portugues.

Genera en res/images/lang/<es|pt>/ las versiones traducidas de:
  continue_label.png   (64x8)    "CONTINUE"            fuente HUD (font_tmnt_arcade_2) -> ES "SEGUIR" / PT "CONTINUA"
  char_select_bg.png   (320x224) "SELECT YOUR TURTLES" fuente HUD, igual que la linea original
  option_bg.png        (320x224) "GAME OPTION"         fuente de opciones ampliada 1.5x -> "OPCIONES" / "OPÇÕES"
  ms2_banner.png       (208x32)  "MODE SELECT"         mismas letras del banner (M, O, D) -> "MODO"
(push_start.png sale de tools/gen_push_start.py <idioma>.)
Todo se arma con las fuentes con acentos de res/images/lang/latin/ (tools/gen_font_accents.py: correr ese primero),
de modo que los acentos usan los mismos "lugares de minuscula" que src/text.h (a=Á ... e=Ç ... k=Õ ... m=Ñ).
Las imagenes originales NO se tocan; tools/gen_lang_res.py hace que las ROM ES/PT usen estas.
Uso:  python tools/gen_lang_images.py [--preview]     (--preview: tools/_lang_images_preview.png)
"""
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
IMG = os.path.join(ROOT, 'res', 'images')
LATIN = os.path.join(IMG, 'lang', 'latin')

# caracter -> letra de la fuente (ver gen_font_accents.py)
ACC = {'Á': 'a', 'À': 'b', 'Â': 'c', 'Ã': 'd', 'Ç': 'e', 'É': 'f', 'Ê': 'g', 'Í': 'h',
       'Ó': 'i', 'Ô': 'j', 'Õ': 'k', 'Ú': 'l', 'Ñ': 'm', '¿': 'n', '¡': 'o'}

TEXTS = {
    'es': {'continue': 'SEGUIR', 'select': 'ELIGE TU TORTUGA', 'option': 'OPCIONES', 'mode': 'MODO'},
    'pt': {'continue': 'CONTINUA', 'select': 'ESCOLHA SUA TARTARUGA', 'option': 'OPÇÕES', 'mode': 'MODO'},
}


def slot(ch):
    return ACC.get(ch, ch)


def load_font(path):
    return np.array(Image.open(path))


def tile(font, ch):
    i = ord(slot(ch)) - 32
    return font[:, i * 8:(i + 1) * 8]


def save_like(arr, like_path, out_path, transparency=True):
    like = Image.open(like_path)
    im = Image.fromarray(arr.astype(np.uint8), 'P')
    im.putpalette(like.getpalette())
    kw = {}
    if 'transparency' in like.info and transparency:
        kw['transparency'] = like.info['transparency']
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    im.save(out_path, **kw)


def out_path(lang, name):
    return os.path.join(IMG, 'lang', lang, name)


# ---------------------------------------------------------------- CONTINUE
def gen_continue(lang, text):
    src = os.path.join(IMG, 'gameover', 'continue_label.png')
    hud = load_font(os.path.join(LATIN, 'font_tmnt_arcade_2.png'))
    a = np.zeros((8, 64), np.uint8)
    x0 = (64 - 8 * len(text)) // 2
    for i, ch in enumerate(text):
        a[:, x0 + i * 8:x0 + i * 8 + 8] = tile(hud, ch)
    save_like(a, src, out_path(lang, 'continue_label.png'))
    return a


# ---------------------------------------------------------------- SELECT YOUR TURTLES
def gen_select(lang, text, check_en=False):
    # (15/12) El artista dibujo "ELIGE TU TORTUGA" / "ESCOLHA SUA TARTARUGA" en la pantalla nueva: las bg de es y pt salen de
    # tools/gen_char_select.py (select player_15 CORES traduzido.png). Aca no se pisan: se devuelve lo que ya hay.
    if os.path.exists(os.path.join(IMG, 'hud', 'select player_15 CORES traduzido.png')):
        return np.array(Image.open(out_path(lang, 'char_select_bg.png')))
    src = os.path.join(IMG, 'hud', 'char_select_bg.png')
    a = np.array(Image.open(src))
    hud = load_font(os.path.join(LATIN, 'font_tmnt_arcade_2.png'))
    hud_en = load_font(os.path.join(IMG, 'font', 'font_tmnt_arcade_2.png'))
    Y0, Y1, X0, X1 = 46, 56, 72, 248           # banda de la linea original (fondo liso, indice 1)
    band = a[Y0:Y1 + 1, X0:X1]
    assert (band[:, :8] == 1).all()
    ink = np.where((band != 1).any(0))[0]
    cx = (ink.min() + ink.max() + 1) / 2.0 + X0
    a[Y0:Y1 + 1, X0:X1] = 1
    x0 = int(round(cx - 4 * len(text)))
    for i, ch in enumerate(text):
        t = tile(hud, ch)
        for y in range(8):
            for x in range(8):
                v = t[y, x]
                if v == 13:
                    a[47 + y, x0 + i * 8 + x] = 13
                elif v == 11:
                    a[47 + y, x0 + i * 8 + x] = 2
    save_like(a, src, out_path(lang, 'char_select_bg.png'), transparency=False)
    return a


# ---------------------------------------------------------------- GAME OPTION
def big_glyph(opt, ch):
    """Glifo de la fuente de opciones ampliado ~1.5x (el titulo original es esa misma fuente grande): 9 x 11 px."""
    g = (tile(opt, ch) != 0)
    cols = np.where(g.any(0))[0]
    if len(cols) == 0:
        return np.zeros((11, 9), bool), 0
    c0, c1 = cols.min(), cols.max()
    w = c1 - c0 + 1
    wo = 9 if w >= 5 else 5
    out = np.zeros((11, wo), bool)
    for y in range(11):
        sy = min(7, int((y + 0.5) * 7 / 11))
        for x in range(wo):
            sx = c0 + min(w - 1, int((x + 0.5) * w / wo))
            out[y, x] = g[sy, sx]
    return out, wo


# letra acentuada -> (letra base, marca). Para el TITULO grande no se usan los glifos acentuados de la fuente (tienen
# el cuerpo comprimido para entrar en 8 px) sino la letra normal ampliada mas la marca arriba / la cedilla abajo.
BASE = {'Á': ('A', 'acute'), 'À': ('A', 'grave'), 'Â': ('A', 'circ'), 'Ã': ('A', 'tilde'), 'Ç': ('C', 'cedilla'),
        'É': ('E', 'acute'), 'Ê': ('E', 'circ'), 'Í': ('I', 'acute'), 'Ó': ('O', 'acute'), 'Ô': ('O', 'circ'),
        'Õ': ('O', 'tilde'), 'Ú': ('U', 'acute')}


def big_mark(kind, wo):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import gen_font_accents as G
    rows = G.CEDILLA if kind == 'cedilla' else G.MARKS[kind]
    h = 2 if kind == 'cedilla' else 3
    out = np.zeros((h, 9), bool)
    for y in range(h):
        sy = int(y * len(rows) / h)
        for x in range(9):
            out[y, x] = rows[sy][int(x * 8 / 9)] == '#'
    return out


def gen_option(lang, text):
    src = os.path.join(IMG, 'option_menu', 'option_bg.png')
    a = np.array(Image.open(src))
    opt = load_font(os.path.join(LATIN, 'option_font.png'))
    a[5:19, 96:225] = 1                        # texto original (x 106..214, y 7..17); queda el subrayado (y 21..22)
    x = 160 - 5 * len(text)
    for ch in text:
        base, mark = BASE.get(ch, (ch, None))
        g, wo = big_glyph(opt, base)
        gx = x + (10 - wo) // 2
        for yy in range(11):
            for xx in range(wo):
                if g[yy, xx]:
                    a[7 + yy, gx + xx] = 13
        if mark:
            m = big_mark(mark, wo)
            my = 18 if mark == 'cedilla' else 3
            for yy in range(m.shape[0]):
                for xx in range(9):
                    if m[yy, xx]:
                        a[my + yy, gx + xx] = 13
        x += 10
    save_like(a, src, out_path(lang, 'option_bg.png'), transparency=False)
    return a


# ---------------------------------------------------------------- MODE SELECT -> MODO
LETTERS = {'M': (18, 34), 'O': (37, 50), 'D': (53, 66), 'E': (70, 83), 'S': (95, 108)}


def gen_mode(lang, text):
    src = os.path.join(IMG, 'mode_select', 'ms2_banner.png')
    b = np.array(Image.open(src))
    F = 15
    out = b.copy()
    out[4:25, 10:200] = F                      # interior del marco (x 10..199, y 4..24)
    GAP = 4
    glyphs = [b[4:25, LETTERS[c][0]:LETTERS[c][1] + 1] for c in text]
    total = sum(g.shape[1] for g in glyphs) + GAP * (len(glyphs) - 1)
    x = 10 + (190 - total) // 2
    for g in glyphs:
        out[4:25, x:x + g.shape[1]] = g
        x += g.shape[1] + GAP
    save_like(out, src, out_path(lang, 'ms2_banner.png'))
    return out


def main():
    prev = []
    for lang, t in TEXTS.items():
        prev.append((lang, gen_continue(lang, t['continue']), gen_select(lang, t['select']),
                     gen_option(lang, t['option']), gen_mode(lang, t['mode'])))
        print(lang, 'continue_label, char_select_bg, option_bg, ms2_banner -> res/images/lang/%s/' % lang)
    if '--preview' in sys.argv:
        pal = {}
        rows = []
        def rgb(arr, path):
            im = Image.open(path)
            p = im.getpalette()
            idx = np.array(arr)
            o = np.zeros(idx.shape + (3,), np.uint8)
            for v in np.unique(idx):
                o[idx == v] = p[v * 3:v * 3 + 3]
            if 'transparency' in im.info:
                o[idx == im.info['transparency']] = (110, 0, 110)
            return o
        S = IMG
        orig = {
            'cont': np.array(Image.open(os.path.join(S, 'gameover', 'continue_label.png'))),
            'sel': np.array(Image.open(os.path.join(S, 'hud', 'char_select_bg.png'))),
            'opt': np.array(Image.open(os.path.join(S, 'option_menu', 'option_bg.png'))),
            'mode': np.array(Image.open(os.path.join(S, 'mode_select', 'ms2_banner.png'))),
        }
        paths = {'cont': os.path.join(S, 'gameover', 'continue_label.png'), 'sel': os.path.join(S, 'hud', 'char_select_bg.png'),
                 'opt': os.path.join(S, 'option_menu', 'option_bg.png'), 'mode': os.path.join(S, 'mode_select', 'ms2_banner.png')}
        sets = [('en', orig['cont'], orig['sel'], orig['opt'], orig['mode'])] + [(l, c, s, o, m) for (l, c, s, o, m) in prev]
        big = []
        for l, c, s, o, m in sets:
            big.append(np.kron(rgb(c, paths['cont']), np.ones((3, 3, 1), np.uint8)))
            big.append(np.kron(rgb(m, paths['mode']), np.ones((2, 2, 1), np.uint8)))
        # crop de la franja de texto de las pantallas
        crops = []
        for l, c, s, o, m in sets:
            crops.append(np.concatenate([rgb(s, paths['sel'])[36:70], rgb(o, paths['opt'])[0:30]], 0))
        W = 640
        def pad(x):
            h, w = x.shape[:2]
            z = np.full((h, W, 3), 40, np.uint8)
            z[:, :min(w, W)] = x[:, :W]
            return z
        parts = []
        for i in range(3):
            parts += [pad(big[i * 2]), pad(big[i * 2 + 1]), pad(np.kron(crops[i], np.ones((2, 2, 1), np.uint8)))]
            parts.append(np.full((8, W, 3), 0, np.uint8))
        Image.fromarray(np.concatenate(parts, 0)).save(os.path.join(ROOT, 'tools', '_lang_images_preview.png'))
        print('tools/_lang_images_preview.png')


if __name__ == '__main__':
    main()
