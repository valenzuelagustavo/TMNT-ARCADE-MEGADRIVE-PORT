#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_lang_multi_res.py (16/12) -- arma res/lang_multi.res: las imagenes ES / PT de la FULL con selector de idioma (TMNT_MULTILANG).

El ingles es el de siempre (los .res de cada nivel, sin tocar). Para cada imagen de la tabla LANG_ASSETS de gen_lang_res.py que cambia
con el idioma, busca su entrada en los .res (en ingles) y escribe la misma entrada con OTRO nombre de simbolo y la ruta del otro idioma:

    <simbolo>_es   la del espanol            (globos, pantallas con texto: images/lang/es/...)
    <simbolo>_pt   la del portugues          (images/lang/pt/...)
    <simbolo>_md   el arte "TURTLES MD"      (images/lang/md/..., lo usan ES y PT; el ingles sigue con "GENESIS")
    <simbolo>_lat  las fuentes con acentos   (images/lang/latin/..., ES y PT; el ingles usa las suyas)

El codigo elige con LRES / LRESMD / LRESLAT (src/lang_res.h). El audio (voice over doblado) no entra: las voces siguen en ingles.
Uso:  python tools/gen_lang_multi_res.py          (reescribe res/lang_multi.res; hacerlo con los .res en INGLES y sin LITE / MEGA5 aplicados)
      python tools/gen_lang_multi_res.py --check  (comprueba que el archivo actual sea el que saldria)
"""
import glob, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_lang_res as G

ROOT = G.ROOT
RES = G.RES
OUT = os.path.join(RES, 'lang_multi.res')
ENTRY = re.compile(r'^\s*([A-Z]+)\s+(\w+)\s+"([^"]+)"(.*)$')

HEADER = '''// lang_multi.res -- GENERADO por tools/gen_lang_multi_res.py (no editar a mano). (16/12) Recursos EXTRA de la edicion FULL con selector
// de idioma (TMNT_MULTILANG, src/lang.h). El ingles es el de siempre (los .res de cada nivel); aca van las versiones ES / PT:
//   _es / _pt = globos y pantallas con texto traducidas, _md = arte "TURTLES MD" (ES y PT), _lat = fuentes con acentos (ES y PT).
// LITE, MEGA5 y las ROM de un solo idioma NO llevan este archivo (tools/gen_lite_res.py y tools/gen_lang_res.py lo apagan).
'''


# (17/12) La pantalla de seleccion de idioma (src/lang_select.c, arte de res/images/lang_select/, tools/gen_lang_select.py): sale antes de
# elegir idioma, asi que no tiene variantes. Sin la marca NEAR (este archivo es FAR): se dibujan con VDP_drawImageEx / SPR_addSprite.
EXTRA = [
    'IMAGE ls_bg "images/lang_select/ls_bg.png" NONE ALL',
    'IMAGE ls_ui "images/lang_select/ls_ui.png" NONE ALL',
    'SPRITE ls_opt "images/lang_select/ls_opt.png" 14 3 FAST 0',
    # (19/12) GENESIS <-> MD del menu de jugadores (src/logo_morph.c, tools/gen_logo_morph.py): el fondo SIN la palabra (EN / MD) y los fragmentos
    'IMAGE title_menu_base "images/intro_tmnt/genesis/title_menu_base.png" NONE ALL',
    'IMAGE title_menu_base_md "images/lang/md/title_menu_base.png" NONE ALL',
    'SPRITE logo_shard "images/intro_tmnt/genesis/logo_shards.png" 1 2 FAST 0',
]


def base_entries():
    """{ruta en ingles: (tipo, simbolo, resto)} de los .res (sin lang_multi.res ni lineas comentadas)."""
    found = {}
    for f in sorted(glob.glob(os.path.join(RES, '*.res'))):
        if os.path.basename(f) == 'lang_multi.res':
            continue
        for l in open(f, 'rb').read().decode('latin1').replace('\r\n', '\n').split('\n'):
            m = ENTRY.match(l)
            if m and m.group(1) != 'PALETTE':      # las paletas de las fuentes son las mismas
                found.setdefault(m.group(3), []).append((m.group(1), m.group(2), m.group(4).split('//')[0].rstrip()))
    return found


def build():
    base = base_entries()
    lines, seen = [], set()
    for a in G.LANG_ASSETS:
        en = a['en']
        if en.startswith('audio/'):
            continue
        if en not in base:
            sys.exit('ERROR: la imagen %s de LANG_ASSETS no esta en ningun .res' % en)
        for typ, sym, rest in base[en]:
            variants = []
            es, pt = a.get('es', en), a.get('pt', en)
            if es == pt:
                suf = '_lat' if es.startswith(G.LATIN) else '_md' if es.startswith(G.MD) else '_es'
                variants.append((suf, es))
                if suf == '_es':
                    sys.exit('ERROR: %s: es y pt iguales pero no son latin ni md' % en)
            else:
                variants += [('_es', es), ('_pt', pt)]
            for suf, path in variants:
                key = sym + suf
                if key in seen:
                    continue
                seen.add(key)
                lines.append('%s %s "%s"%s' % (typ, key, path, (' ' + rest.strip()) if rest.strip() else ''))
    lines += EXTRA          # (17/12) recursos propios de la FULL con selector que no son una variante de idioma
    return HEADER + '\n'.join(lines) + '\n'


def main():
    text = build()
    if '--check' in sys.argv:
        cur = open(OUT, 'rb').read().decode('latin1').replace('\r\n', '\n') if os.path.isfile(OUT) else ''
        sys.exit(0 if cur == text else 1)
    open(OUT, 'wb').write(text.encode('latin1'))
    print('res/lang_multi.res: %d entradas' % (text.count('\n') - HEADER.count('\n')))


if __name__ == '__main__':
    main()
