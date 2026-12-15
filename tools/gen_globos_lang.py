#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_globos_lang.py (29/11) -- globos de dialogo traducidos para las ROM en espanol y portugues.

Toma como plantilla cada res/sprites/<nombre>_baloon.png (ingles), borra el texto (indices 7 y 8 -> relleno 11) y escribe
el texto traducido con una fuente de pixel propia (FONT) en el estilo de la del arcade: trazo de 1 px (indice 8), esquinas
redondeadas con el indice 7, mayusculas de 7 filas, minusculas de 5 (x-height), descendentes de 2, 1 px entre letras.
Las letras de las frases que ya estaban salen del arcade (tomadas de los propios globos); las que faltaban (B C E F G...) estan
dibujadas a mano con el mismo trazo. Acentos: marca de 2 filas sobre la minuscula (cabe en la fila de arriba).

Salida: res/images/lang/<es|pt>/<nombre>_baloon.png  (misma paleta y tamano que la plantilla).
Uso:  python tools/gen_globos_lang.py [--preview]     (--preview: tools/_globos_lang_preview.png con EN / ES / PT)
El globo "COWABUNGA!" queda igual en los tres idiomas (es la muletilla), y los globos del arcade que no se usan no se tocan.
"""
import os, sys
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SPR = os.path.join(ROOT, 'res', 'sprites')

# --------------------------------------------------------------------------- fuente
# Cada glifo: 9 filas (fila 0 = tope de las mayusculas, fila 6 = linea base, filas 7-8 = descendentes).
# '#' = indice 8 (trazo), '+' = indice 7 (esquina suavizada), '.' = nada.
def _g(rows, top=0):
    """rows: lista de filas desde la fila 'top' (0 = tope de mayuscula)."""
    w = max(len(r) for r in rows)
    out = ['.' * w] * 9
    for i, r in enumerate(rows):
        out[top + i] = r.ljust(w, '.')
    return out

FONT = {}
def put(ch, rows, top=0):
    FONT[ch] = _g(rows, top)

# ---- mayusculas (7 filas)
put('A', ['..#..', '.#.#.', '.#.#.', '#...#', '#####', '#...#', '#...#'])
put('B', ['####+', '#...#', '#...#', '####+', '#...#', '#...#', '####+'])
put('C', ['+###+', '#...#', '#....', '#....', '#....', '#...#', '+###+'])
put('D', ['###+.', '#..#+', '#...#', '#...#', '#...#', '#..#+', '###+.'])
put('E', ['#####', '#....', '#....', '####.', '#....', '#....', '#####'])
put('F', ['#####', '#....', '#....', '####.', '#....', '#....', '#....'])
put('G', ['+###+', '#...#', '#....', '#.###', '#...#', '#...#', '+###+'])
put('H', ['#...#', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'])
put('I', ['#', '#', '#', '#', '#', '#', '#'])
put('J', ['..###', '....#', '....#', '....#', '#...#', '#...#', '+###+'])
put('K', ['#...#', '#..#.', '#.#..', '##...', '#.#..', '#..#.', '#...#'])
put('L', ['#....', '#....', '#....', '#....', '#....', '#....', '#####'])
put('M', ['#...#', '##.##', '#.#.#', '#.#.#', '#...#', '#...#', '#...#'])
put('N', ['#...#', '##..#', '#.#.#', '#..##', '#...#', '#...#', '#...#'])
put('O', ['+###+', '#...#', '#...#', '#...#', '#...#', '#...#', '+###+'])
put('P', ['####+', '#...#', '#...#', '####+', '#....', '#....', '#....'])
put('Q', ['+###+', '#...#', '#...#', '#...#', '#.#.#', '#..#+', '+##+#'])
put('R', ['####+', '#...#', '#...#', '####+', '#.#..', '#..#.', '#...#'])
put('S', ['+###+', '#...#', '#....', '+###+', '....#', '#...#', '+###+'])
put('T', ['#####', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..'])
put('U', ['#...#', '#...#', '#...#', '#...#', '#...#', '#...#', '+###+'])
put('V', ['#...#', '#...#', '#...#', '#...#', '.#.#.', '.#.#.', '..#..'])
put('W', ['#...#', '#...#', '#...#', '#.#.#', '#.#.#', '##.##', '#...#'])
put('X', ['#...#', '#...#', '.#.#.', '..#..', '.#.#.', '#...#', '#...#'])
put('Y', ['#...#', '#...#', '.#.#.', '..#..', '..#..', '..#..', '..#..'])
put('Z', ['#####', '....#', '...#.', '..#..', '.#...', '#....', '#####'])
# ---- minusculas (x-height 5: filas 2..6)
put('a', ['+##+', '...#', '####', '#..#', '+##+'], 2)
put('b', ['#...', '#...', '#+#+', '#..#', '#..#', '#..#', '###+'], 0)
put('c', ['+##+', '#..#', '#...', '#..#', '+##+'], 2)
put('d', ['...#', '...#', '+#+#', '#..#', '#..#', '#..#', '+###'], 0)
put('e', ['+##+', '#..#', '####', '#...', '+##+'], 2)
put('f', ['.+#.', '.#..', '####', '.#..', '.#..', '.#..', '.#..'], 0)
put('g', ['+#+#', '#..#', '#..#', '+###', '...#', '#..#', '+##+'], 2)
put('h', ['#...', '#...', '#+#+', '#..#', '#..#', '#..#', '#..#'], 0)
put('i', ['#', '', '#', '#', '#', '#'], 1)
put('j', ['#', '', '#', '#', '#', '#', '#', '#'], 1)
put('k', ['#...', '#...', '#..#', '#.#.', '##..', '#.#.', '#..#'], 0)
put('l', ['#', '#', '#', '#', '#', '#', '#'], 0)
put('m', ['##+#+', '#.#.#', '#.#.#', '#.#.#', '#.#.#'], 2)
put('n', ['#+#+', '#+.#', '#..#', '#..#', '#..#'], 2)
put('o', ['+##+', '#..#', '#..#', '#..#', '+##+'], 2)
put('p', ['#+#+', '#..#', '#..#', '#..#', '#+#+', '#...', '#...'], 2)
put('q', ['+#+#', '#..#', '#..#', '#..#', '+#+#', '...#', '...#'], 2)
put('r', ['#+#', '##.', '#..', '#..', '#..'], 2)
put('s', ['+##+', '#...', '+##+', '...#', '###+'], 2)
put('t', ['.#..', '####', '.#..', '.#..', '.#..', '.+##'], 1)
put('u', ['#..#', '#..#', '#..#', '#..#', '+#+#'], 2)
put('v', ['#...#', '#...#', '.#.#.', '.#.#.', '..#..'], 2)
put('w', ['#...#', '#.#.#', '#.#.#', '+#+#+', '.#.#.'], 2)
put('x', ['#...#', '.#.#.', '..#..', '.#.#.', '#...#'], 2)
put('y', ['#...#', '#...#', '.#.#.', '.#+#+', '..#+.', '.#+..', '#+...'], 2)
put('z', ['####', '...#', '..#.', '.#..', '####'], 2)
# ---- signos
put('.', ['#'], 6)
put(',', ['#', '+'], 6)
put('!', ['#', '#', '#', '#', '+', '.', '#'], 0)
put('?', ['+##+', '#..#', '...#', '..#.', '.#..', '....', '.#..'], 0)
put('¡', ['#', '.', '+', '#', '#', '#', '#'], 0)                       # ¡
put('¿', ['.#..', '....', '.#..', '..#.', '...#', '#..#', '+##+'], 0)   # ¿
put("'", ['#', '+'], 0)
put('-', ['##'], 4)
put(':', ['#', '', '', '#'], 3)

# ---- vocales acentuadas: la minuscula + marca de 2 filas arriba (filas 0-1)
MARKS = {'acute': ['..#.', '.#..'], 'grave': ['.#..', '..#.'], 'circ': ['.##.', '#..#'], 'tilde': ['.#.#', '#.#.']}
ACC = {'á': ('a', 'acute'), 'à': ('a', 'grave'), 'â': ('a', 'circ'), 'ã': ('a', 'tilde'),
       'é': ('e', 'acute'), 'ê': ('e', 'circ'), 'í': ('i', 'acute'), 'ó': ('o', 'acute'),
       'ô': ('o', 'circ'), 'õ': ('o', 'tilde'), 'ú': ('u', 'acute'), 'ñ': ('n', 'tilde')}
for ch, (base, mk) in ACC.items():
    g = list(FONT[base])
    m = MARKS[mk]
    if base == 'i':                       # la i no tiene punto: queda el acento solo
        g = ['..', '..'] + g[2:]
        g[0], g[1] = '.#', '#.'
        g = [r[:2] for r in g]
    else:
        w = len(g[0])
        for k in range(2):
            g[k] = m[k][:w].ljust(w, '.')
    FONT[ch] = g
g = list(FONT['c'])                         # ç: cedilla en las filas 7-8
g[7], g[8] = '.#..', '#...'
FONT['ç'] = g

SPACE = 4          # px entre palabras (ademas del 1 px de separacion): medido en los globos del arcade


def glyph_w(ch):
    return len(FONT[ch][0])


def text_w(t):
    w = 0
    for i, ch in enumerate(t):
        w += SPACE if ch == ' ' else glyph_w(ch) + (1 if i < len(t) - 1 and t[i + 1] != ' ' else 0)
    return w


def draw(a, t, x, base, tc=8, sc=7):
    """Escribe t con la esquina izquierda en x y la linea base en la fila 'base' de a (indices 8 / 7)."""
    for ch in t:
        if ch == ' ':
            x += SPACE
            continue
        g = FONT[ch]
        for r in range(9):
            for c, v in enumerate(g[r]):
                if v == '.':
                    continue
                y = base - 6 + r
                if 0 <= y < a.shape[0] and 0 <= x + c < a.shape[1]:
                    a[y, x + c] = tc if v == '#' else sc
        x += len(g[0]) + 1
    return x


# --------------------------------------------------------------------------- plantillas
def orig_lines(a, ti=(7, 8)):
    """Filas, extension horizontal y linea base de cada linea de texto del globo original."""
    m = np.isin(a, ti)
    rows = m.any(1)
    res = []
    s = None
    for i, v in enumerate(list(rows) + [False]):
        if v and s is None:
            s = i
        if not v and s is not None:
            r0, r1 = s, i - 1
            cols = np.where(m[r0:r1 + 1].any(0))[0]
            # linea base: la fila donde mas letras terminan (moda del fondo de cada grupo de columnas)
            groups, st = [], None
            cc = m[r0:r1 + 1].any(0)
            for j, vv in enumerate(list(cc) + [False]):
                if vv and st is None:
                    st = j
                if not vv and st is not None:
                    groups.append((st, j - 1))
                    st = None
            bots = []
            for (x0, x1) in groups:
                rr = np.where(m[r0:r1 + 1, x0:x1 + 1].any(1))[0]
                bots.append(int(rr.max()) + r0)
            vals, cnt = np.unique(bots, return_counts=True)
            res.append((r0, r1, int(cols.min()), int(cols.max()), int(vals[cnt.argmax()])))
            s = None
    return res


# nombre -> {idioma: [(linea1, alineacion), ...]} ; alineacion l = izquierda (x original), r = derecha (x original), c = centrada
# ('l'/'r'/'c' se aplican con los limites de la linea ORIGINAL correspondiente; si el idioma tiene mas lineas que el original
# se usan las bases 12 y 22 de los globos de 2 lineas).
SPEC = {
    'tora_ice':        {'es': [('¡Hora de ponerte', 'l'), ('en hielo!', 'r')],
                        'pt': [('Hora de te pôr', 'l'), ('no gelo!', 'r')]},
    'final_insult':    {'es': [('¡Es el insulto', 'l'), ('final!', 'r')],
                        'pt': [('Esse é o insulto', 'l'), ('final!', 'r')]},
    'any_prettier':    {'es': [('¡Y no se ponen', 'l'), ('más bonitos!', 'r')],
                        'pt': [('E eles não ficam', 'l'), ('mais bonitos!', 'r')]},
    'watch_mouth':     {'es': [('¡Cuida tu boca,', 'l'), ('baboso!', 'r')],      # (06/12) como la voz nueva: cuida_tu_boca_baboso.wav
                        'pt': [('Olha essa boca,', 'l'), ('seu nojento!', 'r')]},
    'cork_screw':      {'es': [('¡Oh no, otra vez ese', 'l'), ('sacacorchos gigante!', 'r')],
                        'pt': [('Ah não, de novo esse', 'l'), ('saca-rolhas gigante!', 'r')]},
    'tonight_i_dinne': {'es': [('Hoy: sopa', 'l'), ('de tortuga', 'l')],
                        'pt': [('Hoje: sopa', 'l'), ('de tartaruga', 'l')]},
    'help':            {'es': [('¡Ayuda!', 'c')], 'pt': [('Socorro!', 'c')]},
    'light_out':       {'es': [('Eeeh,', 'c'), ('¿quién apagó la luz?', 'c')],
                        'pt': [('Eeeh,', 'c'), ('quem apagou a luz?', 'c')]},
    'lets_move':       {'es': [('¡Vámonos!', 'c')], 'pt': [('Vamos nessa!', 'c')]},
    'hang_on_guys':    {'es': [('¡Sujétense!', 'c')], 'pt': [('Segurem aí!', 'c')]},
    'pizza_time':      {'es': [('¡Hora de', 'c'), ('pizza!', 'c')], 'pt': [('Hora da', 'c'), ('pizza!', 'c')]},
    'youre_dead':      {'es': [('¡Estás', 'l'), ('muerto!', 'r')],      # (06/12) como la voz nueva: estas_muerto.wav
                        'pt': [('Tá morto,', 'l'), ('cabeça-oca!', 'r')]},
    'do_not_resist':   {'es': [('¡No se', 'l'), ('resistan!', 'r')],
                        'pt': [('Não resista', 'l'), ('a nós!', 'r')]},
    'im_invincible':   {'es': [('¡Soy', 'c'), ('invencible!', 'c')], 'pt': [('Sou', 'c'), ('invencível!', 'c')]},
    'yippee':          {'es': [('¡Yuju!', 'c')], 'pt': [('Eba!', 'c')]},
}
SPEC.update({
    'say_your_prayers': {'es': [('¡Recen su plegaria,', 'l'), ('tortugas!', 'r')],
                         'pt': [('Façam suas preces,', 'l'), ('tartarugas!', 'r')]},
    'attack_bubble':    {'es': [('¡Ataaaaque!', 'c')], 'pt': [('Ataaaaque!', 'c')]},
    'cut_techno_bubble': {'es': [('¡Ahí está!', 'c')], 'pt': [('Aí está!', 'c')]},
    'cut_rock_bubble':  {'es': [('¡Vengan por ellos,', 'l'), ('cabezota!', 'r')],
                         'pt': [('Venham pegar,', 'l'), ('cabeça-oca!', 'r')]},
    'kiss_bubble':      {'es': [('¡Te debo una!', 'c')], 'pt': [('Te devo uma', 'c')]},
})
SPEC['spring_is_here'] = {'es': [('¡Llegó la', 'l'), ('primavera!', 'r')],
                          'pt': [('Chegou a', 'l'), ('primavera!', 'r')]}
SPEC['we_got_to_save_splinter'] = {'es': [('¡Salvemos a', 'l'), ('Splinter!', 'r')],
                                   'pt': [('Vamos salvar', 'l'), ('o Splinter!', 'r')]}
# (15/12) Slash (cloaca, 3-1) al caer en la plataforma: "You're history, slimeballs!" (voz nueva). Forma de any_prettier (96x32).
SPEC['youre_history_slimeballs'] = {'es': [('¡Son historia,', 'l'), ('babosos!', 'r')],
                                    'pt': [('Já eram,', 'l'), ('seus nojentos!', 'r')]}
TWO_LINE_BASES = (12, 22)
ONE_LINE_BASE = {64: 18}


# globos con otros nombres/colores: nombre -> (png relativo a res/, indice del texto, de la sombra, del relleno, archivo de salida).
# Los globos "normales" (res/sprites/<nombre>_baloon.png) usan texto 8, sombra 7, relleno 11.
EXTRA = {
    'say_your_prayers': ('sprites/say_your_prayers.png', 8, 7, 11),
    'attack_bubble':    ('sprites/attack_bubble.png', 8, 7, 11),
    'cut_techno_bubble': ('images/lvl_8_techno/cut_techno_bubble.png', 7, 7, 11),
    'cut_rock_bubble':  ('images/lvl_3_sewer/cut_rock_bubble.png', 5, 5, 14),
    'kiss_bubble':      ('images/lvl_4_garage/kiss/kiss_bubble.png', 5, 5, 10),
}


# --- plantilla inglesa de "We gotta save Splinter" (30/11): no existe en el arcade como PNG, el usuario paso una captura 3,2x de un
# globo 64x32. Se rehace con la forma de hang_on_guys (mismo contorno/cola) y la fuente de arriba, 2 lineas (bases 12 y 22).
EN_TEMPLATES = {'we_got_to_save_splinter': ('hang_on_guys', [('We gotta', 'l'), ('save Splinter', 'r')]),
                 # (07/12) cutscene de la primavera (SCENE_CUT_CITY): la tortuga dice "Spring is here!" (sin voz)
                 'spring_is_here': ('hang_on_guys', [('Spring', 'l'), ('is here!', 'r')]),
                 # (15/12) Slash (3-1) al caer en la plataforma (voz nueva youre_history_slimeballs.wav)
                 'youre_history_slimeballs': ('any_prettier', [("You're history,", 'l'), ('slimeballs!', 'r')])}


def make_en_templates():
    for name, (src, lines) in EN_TEMPLATES.items():
        im = Image.open(os.path.join(SPR, '%s_baloon.png' % src))
        a = np.array(im)
        ol = orig_lines(a)
        ux0, ux1 = min(l[2] for l in ol), max(l[3] for l in ol)
        a[np.isin(a, (7, 8))] = 11
        for k, (t, al) in enumerate(lines):
            tw = text_w(t)
            x = ux0 if al == 'l' else ux1 - tw + 1
            draw(a, t, x, TWO_LINE_BASES[k])
        out = Image.fromarray(a, 'P')
        out.putpalette(im.getpalette())
        kw = {'transparency': im.info['transparency']} if 'transparency' in im.info else {}
        out.save(os.path.join(SPR, '%s_baloon.png' % name), **kw)


def render(name, lang, report):
    if name in EXTRA:
        rel, tc, sc, fill = EXTRA[name]
        path = os.path.join(ROOT, 'res', rel)
        outname = name + '.png'
    else:
        path = os.path.join(SPR, '%s_baloon.png' % name)
        tc, sc, fill = 8, 7, 11
        outname = '%s_baloon.png' % name
    im = Image.open(path)
    a = np.array(im)
    ol = orig_lines(a, (tc, sc))
    h, w = a.shape
    inner = (2, w - 3)                          # columnas utiles del globo (sin borde)
    ux0 = min(l[2] for l in ol)
    ux1 = max(l[3] for l in ol)
    cx = (ux0 + ux1) / 2.0
    a[np.isin(a, (tc, sc))] = fill
    lines = SPEC[name][lang]
    n_o, n_n = len(ol), len(lines)
    for k, (t, al) in enumerate(lines):
        if n_n == n_o:
            base = ol[k][4]
            lx0, lx1 = ol[k][2], ol[k][3]
        elif n_n == 2:
            base = TWO_LINE_BASES[k]
            lx0, lx1 = ux0, ux1
        else:
            base = ol[0][4]
            lx0, lx1 = ux0, ux1
        tw = text_w(t)
        if al == 'l':
            x = lx0
        elif al == 'r':
            x = lx1 - tw + 1
        else:
            x = int(round(cx - tw / 2.0))
        if x < inner[0] or x + tw - 1 > inner[1]:
            report.append('  AVISO %s/%s linea %d "%s": ocupa x %d..%d (util %d..%d)' % (name, lang, k + 1, t, x, x + tw - 1, inner[0], inner[1]))
        draw(a, t, x, base, tc, sc)
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette())
    kw = {}
    if 'transparency' in im.info:
        kw['transparency'] = im.info['transparency']
    d = os.path.join(ROOT, 'res', 'images', 'lang', lang)
    os.makedirs(d, exist_ok=True)
    out.save(os.path.join(d, outname), **kw)
    return a, im


# --- globo de la escena del incendio (April en la azotea): 2 cuadros de 64x32 en una imagen de 128x32, texto amarillo
# (indice 7) sobre violeta (12), sin sombra ni esquinas suavizadas.
ROOF = 'images/roof_april_scene/genesis/roof_baloon.png'
ROOF_TEXT = {'es': ['\u00a1Fuego!', 'Fuerza, April'], 'pt': ['Fogo!!', 'For\u00e7a, April']}


def render_roof(lang, report):
    path = os.path.join(ROOT, 'res', ROOF)
    im = Image.open(path)
    a = np.array(im)
    for f, t in enumerate(ROOF_TEXT[lang]):
        x0, x1 = f * 64, f * 64 + 64
        fr = a[:, x0:x1]
        ink = np.where((fr == 7).any(0))[0]
        cx = (ink.min() + ink.max()) / 2.0
        base = int(np.where((fr == 7).any(1))[0].max()) - (2 if f == 1 and False else 0)
        # linea base: la fila donde apoyan las letras (el original tiene 'g' con cola en el cuadro 1)
        rows = np.where((fr == 7).any(1))[0]
        base = int(rows.min()) + 6
        fr[fr == 7] = 12
        tw = text_w(t)
        x = int(round(cx - tw / 2.0))
        if x < 4 or x + tw - 1 > 59:
            report.append('  AVISO roof/%s cuadro %d "%s": x %d..%d' % (lang, f, t, x, x + tw - 1))
        draw(fr, t, x, base, tc=7, sc=7)
    out = Image.fromarray(a, 'P')
    out.putpalette(im.getpalette())
    kw = {'transparency': im.info['transparency']} if 'transparency' in im.info else {}
    d = os.path.join(ROOT, 'res', 'images', 'lang', lang)
    os.makedirs(d, exist_ok=True)
    out.save(os.path.join(d, 'roof_baloon.png'), **kw)
    return a


def main():
    report = []
    make_en_templates()
    for lang in ('es', 'pt'):
        render_roof(lang, report)
    sheet = []
    for name in SPEC:
        row = []
        for lang in ('es', 'pt'):
            a, im = render(name, lang, report)
            row.append((a, im))
        sheet.append((name, np.array(Image.open(os.path.join(ROOT, 'res', EXTRA[name][0]) if name in EXTRA else os.path.join(SPR, '%s_baloon.png' % name))), row, im))
    print('globos generados: %d x 2 idiomas' % len(SPEC))
    print('\n'.join(report) if report else 'sin avisos de ancho')
    if '--preview' in sys.argv:
        tiles = []
        for name, en, row, im in sheet:
            pal = im.getpalette()
            def rgb(arr):
                o = np.zeros(arr.shape + (3,), np.uint8)
                o[:] = (255, 0, 255)
                for v in np.unique(arr):
                    if v:
                        o[arr == v] = pal[v * 3:v * 3 + 3]
                return np.kron(o, np.ones((3, 3, 1), np.uint8))
            tiles.append([rgb(en), rgb(row[0][0]), rgb(row[1][0])])
        W = max(sum(t.shape[1] + 6 for t in r) for r in tiles)
        H = sum(max(t.shape[0] for t in r) + 6 for r in tiles)
        out = np.full((H, W, 3), 30, np.uint8)
        y = 0
        for r in tiles:
            x = 0
            for t in r:
                out[y:y + t.shape[0], x:x + t.shape[1]] = t
                x += t.shape[1] + 6
            y += max(t.shape[0] for t in r) + 6
        Image.fromarray(out).save(os.path.join(ROOT, 'tools', '_globos_lang_preview.png'))
        print('tools/_globos_lang_preview.png', out.shape[1], 'x', out.shape[0])


if __name__ == '__main__':
    main()
