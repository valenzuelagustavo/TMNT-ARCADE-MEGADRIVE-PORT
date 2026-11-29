#!/usr/bin/env python3
"""gen_lang_res.py (29/11) -- deja los res/*.res apuntando a las imagenes del IDIOMA elegido.

rescomp no tiene preprocesador, asi que lo unico que cambia entre las ROM en ingles, espanol y portugues
son las RUTAS de los PNG dentro de los .res. Esta tabla (LANG_ASSETS) dice, para cada imagen del juego, que PNG usa
cada idioma; el script recorre res/*.res y reemplaza cada ruta conocida por la del idioma pedido. Los simbolos
(title_font, ms2_bg, ...) no cambian, asi que el codigo es el mismo en los tres.

  python tools/gen_lang_res.py en|es|pt     reescribe los .res (idempotente; no toca los que ya estan bien)
  python tools/gen_lang_res.py --check      comprueba que existan todos los PNG de la tabla (los 3 idiomas)

Los .res que se SUBEN al repositorio son los de INGLES (el build de siempre, sin correr nada): los scripts
tools/mapper/build_rom_*.bat con un idioma lo corren antes de compilar y vuelven a poner "en" al terminar.
Lo que no esta en la tabla es igual en los tres idiomas.
"""
import glob, os, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
RES = os.path.join(ROOT, 'res')

# ruta en el .res (relativa a res/) para cada idioma. Sin 'es'/'pt' = igual que 'en'.
LATIN = 'images/lang/latin/'     # fuentes con acentos (tools/gen_font_accents.py): las usan ES y PT
MD = 'images/lang/md/'           # arte "TURTLES MD" (tools/gen_mode_select_bg_md.py y gen_title_menu_md.py)
LANG_ASSETS = [
    # --- fuentes con acentos (en los lugares de las minusculas, ver src/text.h) ---
    {'en': 'images/font/font_tmnt_arcade.png',   'es': LATIN + 'font_tmnt_arcade.png',   'pt': LATIN + 'font_tmnt_arcade.png'},
    {'en': 'images/font/font_tmnt_arcade_2.png', 'es': LATIN + 'font_tmnt_arcade_2.png', 'pt': LATIN + 'font_tmnt_arcade_2.png'},
    {'en': 'images/option_menu/option_font.png', 'es': LATIN + 'option_font.png',        'pt': LATIN + 'option_font.png'},
    {'en': 'images/font/font_default_raw.png',   'es': LATIN + 'font_default_raw.png',   'pt': LATIN + 'font_default_raw.png'},
    # --- menu de jugadores y seleccion de modo: "TURTLES MD" en vez de "TURTLES GENESIS" ---
    {'en': 'images/intro_tmnt/genesis/title_menu_bg.png', 'es': MD + 'title_menu_bg.png', 'pt': MD + 'title_menu_bg.png'},
    {'en': 'images/mode_select/ms2_bg_h.png',             'es': MD + 'ms2_bg_h.png',       'pt': MD + 'ms2_bg_h.png'},
    # --- imagenes con texto dibujado, traducidas (tools/gen_lang_images.py y gen_push_start.py <idioma>) ---
    {'en': 'images/gameover/continue_label.png',  'es': 'images/lang/es/continue_label.png', 'pt': 'images/lang/pt/continue_label.png'},
    {'en': 'images/hud/push_start.png',           'es': 'images/lang/es/push_start.png',     'pt': 'images/lang/pt/push_start.png'},
    {'en': 'images/hud/char_select_bg.png',       'es': 'images/lang/es/char_select_bg.png', 'pt': 'images/lang/pt/char_select_bg.png'},
    {'en': 'images/option_menu/option_bg.png',    'es': 'images/lang/es/option_bg.png',      'pt': 'images/lang/pt/option_bg.png'},
    {'en': 'images/mode_select/ms2_banner.png',   'es': 'images/lang/es/ms2_banner.png',     'pt': 'images/lang/pt/ms2_banner.png'},
]
LANGS = ('en', 'es', 'pt')


def check():
    bad = 0
    for a in LANG_ASSETS:
        for lang in LANGS:
            p = a.get(lang, a['en'])
            if not os.path.exists(os.path.join(RES, p)):
                print('FALTA res/' + p + '  (' + lang + ')')
                bad += 1
    print('tabla: %d imagenes x 3 idiomas, faltan %d' % (len(LANG_ASSETS), bad))
    return bad


def apply(lang):
    # todas las rutas conocidas (de cualquier idioma) -> la del idioma pedido. Se busca entre comillas para no pisar
    # nombres parecidos.
    repl = {}
    for a in LANG_ASSETS:
        target = a.get(lang, a['en'])
        for l in LANGS:
            repl[('"' + a.get(l, a['en']) + '"').encode()] = ('"' + target + '"').encode()
    changed, total = [], 0
    for f in sorted(glob.glob(os.path.join(RES, '*.res'))):
        b = open(f, 'rb').read()
        o = b
        for k, v in repl.items():
            if k != v:
                b = b.replace(k, v)
        for k in set(repl.values()):
            total += o.count(k)
        if b != o:
            open(f, 'wb').write(b)
            changed.append(os.path.basename(f))
    print('idioma %s: %s' % (lang, ('reescritos ' + ', '.join(changed)) if changed else 'los .res ya estaban asi'))
    return 0


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if sys.argv[1] == '--check':
        sys.exit(1 if check() else 0)
    if sys.argv[1] not in LANGS:
        sys.exit('idioma desconocido: ' + sys.argv[1])
    if check():
        sys.exit(1)
    sys.exit(apply(sys.argv[1]))


if __name__ == '__main__':
    main()
