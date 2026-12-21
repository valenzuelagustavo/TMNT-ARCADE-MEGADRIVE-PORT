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
import glob, os, re, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
RES = os.path.join(ROOT, 'res')

# ruta en el .res (relativa a res/) para cada idioma. Sin 'es'/'pt' = igual que 'en'.
LATIN = 'images/lang/latin/'     # fuentes con acentos (tools/gen_font_accents.py): las usan ES y PT
MD = 'images/lang/md/'           # arte "TURTLES MD" (tools/gen_mode_select_bg_md.py, gen_title_menu_md.py y gen_title_screens_md.py)
LANG_ASSETS = [
    # --- fuentes con acentos (en los lugares de las minusculas, ver src/text.h) ---
    {'en': 'images/font/font_tmnt_arcade.png',   'es': LATIN + 'font_tmnt_arcade.png',   'pt': LATIN + 'font_tmnt_arcade.png'},
    {'en': 'images/font/font_tmnt_arcade_2.png', 'es': LATIN + 'font_tmnt_arcade_2.png', 'pt': LATIN + 'font_tmnt_arcade_2.png'},
    {'en': 'images/option_menu/option_font.png', 'es': LATIN + 'option_font.png',        'pt': LATIN + 'option_font.png'},
    {'en': 'images/font/font_default_raw.png',   'es': LATIN + 'font_default_raw.png',   'pt': LATIN + 'font_default_raw.png'},
    # --- menu de jugadores y seleccion de modo: "TURTLES MD" en vez de "TURTLES GENESIS" ---
    {'en': 'images/intro_tmnt/genesis/title_menu_bg.png', 'es': MD + 'title_menu_bg.png', 'pt': MD + 'title_menu_bg.png'},
    {'en': 'images/mode_select/ms2_bg_h.png',             'es': MD + 'ms2_bg_h.png',       'pt': MD + 'ms2_bg_h.png'},
    # --- (13/12) la pantalla del titulo que va ANTES del menu (banner, logo, copyright): tambien "TURTLES MD" (tools/gen_title_screens_md.py) ---
    {'en': 'images/intro_tmnt/genesis/title_banner.png', 'es': MD + 'title_banner.png', 'pt': MD + 'title_banner.png'},
    {'en': 'images/intro_tmnt/genesis/title_logo.png',   'es': MD + 'title_logo.png',   'pt': MD + 'title_logo.png'},
    {'en': 'images/intro_tmnt/genesis/title_rest.png',   'es': MD + 'title_rest.png',   'pt': MD + 'title_rest.png'},
    # --- imagenes con texto dibujado, traducidas (tools/gen_lang_images.py) ---
    {'en': 'images/gameover/continue_label.png',  'es': 'images/lang/es/continue_label.png', 'pt': 'images/lang/pt/continue_label.png'},
    {'en': 'images/hud/char_select_bg.png',       'es': 'images/lang/es/char_select_bg.png', 'pt': 'images/lang/pt/char_select_bg.png'},
    {'en': 'images/option_menu/option_bg.png',    'es': 'images/lang/es/option_bg.png',      'pt': 'images/lang/pt/option_bg.png'},
    {'en': 'images/mode_select/ms2_banner.png',   'es': 'images/lang/es/ms2_banner.png',     'pt': 'images/lang/pt/ms2_banner.png'},
    # --- globos de dialogo (tools/gen_globos_lang.py). COWABUNGA queda igual en los tres idiomas. ---
    {'en': 'sprites/do_not_resist_baloon.png', 'es': 'images/lang/es/do_not_resist_baloon.png', 'pt': 'images/lang/pt/do_not_resist_baloon.png'},
    {'en': 'sprites/pizza_time_baloon.png', 'es': 'images/lang/es/pizza_time_baloon.png', 'pt': 'images/lang/pt/pizza_time_baloon.png'},
    {'en': 'sprites/youre_dead_baloon.png', 'es': 'images/lang/es/youre_dead_baloon.png', 'pt': 'images/lang/pt/youre_dead_baloon.png'},
    {'en': 'sprites/any_prettier_baloon.png', 'es': 'images/lang/es/any_prettier_baloon.png', 'pt': 'images/lang/pt/any_prettier_baloon.png'},
    {'en': 'sprites/watch_mouth_baloon.png', 'es': 'images/lang/es/watch_mouth_baloon.png', 'pt': 'images/lang/pt/watch_mouth_baloon.png'},
    {'en': 'sprites/im_invincible_baloon.png', 'es': 'images/lang/es/im_invincible_baloon.png', 'pt': 'images/lang/pt/im_invincible_baloon.png'},
    {'en': 'sprites/cork_screw_baloon.png', 'es': 'images/lang/es/cork_screw_baloon.png', 'pt': 'images/lang/pt/cork_screw_baloon.png'},
    {'en': 'sprites/lets_move_baloon.png', 'es': 'images/lang/es/lets_move_baloon.png', 'pt': 'images/lang/pt/lets_move_baloon.png'},
    {'en': 'sprites/hang_on_guys_baloon.png', 'es': 'images/lang/es/hang_on_guys_baloon.png', 'pt': 'images/lang/pt/hang_on_guys_baloon.png'},
    {'en': 'sprites/spring_is_here_baloon.png', 'es': 'images/lang/es/spring_is_here_baloon.png', 'pt': 'images/lang/pt/spring_is_here_baloon.png'},   # (07/12) cutscene de la primavera
    {'en': 'sprites/youre_history_slimeballs_baloon.png', 'es': 'images/lang/es/youre_history_slimeballs_baloon.png', 'pt': 'images/lang/pt/youre_history_slimeballs_baloon.png'},   # (15/12) Slash
    {'en': 'sprites/we_got_to_save_splinter_baloon.png', 'es': 'images/lang/es/we_got_to_save_splinter_baloon.png', 'pt': 'images/lang/pt/we_got_to_save_splinter_baloon.png'},
    {'en': 'sprites/tora_ice_baloon.png', 'es': 'images/lang/es/tora_ice_baloon.png', 'pt': 'images/lang/pt/tora_ice_baloon.png'},
    {'en': 'sprites/final_insult_baloon.png', 'es': 'images/lang/es/final_insult_baloon.png', 'pt': 'images/lang/pt/final_insult_baloon.png'},
    {'en': 'sprites/help_baloon.png', 'es': 'images/lang/es/help_baloon.png', 'pt': 'images/lang/pt/help_baloon.png'},
    {'en': 'sprites/light_out_baloon.png', 'es': 'images/lang/es/light_out_baloon.png', 'pt': 'images/lang/pt/light_out_baloon.png'},
    {'en': 'sprites/tonight_i_dinne_baloon.png', 'es': 'images/lang/es/tonight_i_dinne_baloon.png', 'pt': 'images/lang/pt/tonight_i_dinne_baloon.png'},
    {'en': 'sprites/yippee_baloon.png', 'es': 'images/lang/es/yippee_baloon.png', 'pt': 'images/lang/pt/yippee_baloon.png'},
    {'en': 'images/roof_april_scene/genesis/roof_baloon.png', 'es': 'images/lang/es/roof_baloon.png', 'pt': 'images/lang/pt/roof_baloon.png'},
    {'en': 'sprites/say_your_prayers.png', 'es': 'images/lang/es/say_your_prayers.png', 'pt': 'images/lang/pt/say_your_prayers.png'},
    {'en': 'sprites/attack_bubble.png', 'es': 'images/lang/es/attack_bubble.png', 'pt': 'images/lang/pt/attack_bubble.png'},
    {'en': 'images/lvl_8_techno/cut_techno_bubble.png', 'es': 'images/lang/es/cut_techno_bubble.png', 'pt': 'images/lang/pt/cut_techno_bubble.png'},
    {'en': 'images/lvl_3_sewer/cut_rock_bubble.png', 'es': 'images/lang/es/cut_rock_bubble.png', 'pt': 'images/lang/pt/cut_rock_bubble.png'},
    {'en': 'images/lvl_4_garage/kiss/kiss_bubble.png', 'es': 'images/lang/es/kiss_bubble.png', 'pt': 'images/lang/pt/kiss_bubble.png'},
    # --- voice over doblado (tools/gen_voice_es.py convierte res/audio/voice_over_es/*.wav). PT sigue con el ingles. ---
    {'en': 'audio/6650/dinne_turtle.wav',  'es': 'audio/6650/es/cenare_tortuga.wav'},   # dinne_turtle_vo: "Tonight I dine on turtle soup" (2-1, tele)
    {'en': 'audio/6650/help_me_april.wav', 'es': 'audio/6650/es/ayuda_april.wav'},      # help_me_april_vo: "Help me!" (2-1 tele y arranque de la sala de April)
    {'en': 'audio/6650/i_owe_you_one.wav', 'es': 'audio/6650/es/tedebouna.wav'},        # i_owe_you_vo: "I owe you one" (April, beso)
    {'en': 'audio/6650/say_your_p.wav',     'es': 'audio/6650/es/recen_su_plegaria.wav'},  # say_your_p_sfx: "Say your prayers!" (Rocksteady, 1-2)
    {'en': 'audio/6650/come_and_get_them.wav', 'es': 'audio/6650/es/ven_por_ella.wav'},  # come_get_vo: "Come and get her" (Rocksteady, cutscene post-Sewer)
    {'en': 'audio/6650/thank_you_my_turtles.wav', 'es': 'audio/6650/es/gracias_tortugas.wav'},  # thank_you_vo: "Thank you, my turtles!" (Splinter, cutscene post-fabrica)
    {'en': 'audio/6650/who_put_the_light_out.wav', 'es': 'audio/6650/es/caida_hueco.wav'},  # who_put_light_vo: "Duuuh, who put the light out" (la tortuga en el hueco)
    {'en': 'audio/6650/there_is.wav', 'es': 'audio/6650/es/technodrome_vo.wav'},  # there_is_vo: "There it is" (cutscene antes del Technodrome)
    {'en': 'audio/6650/youre_dead_shell_brain.wav', 'es': 'audio/6650/es/estas_muerto.wav'},  # youre_dead_vo: Bebop en el 2-1, "You're dead, shell-brain"
    {'en': 'audio/6650/any_prettier.wav', 'es': 'audio/6650/es/y_no_se_ponen.wav'},  # any_prettier_vo: la tortuga en el 2-1, "They ain't getting any prettier!"
    {'en': 'audio/6650/shut_your_mouth.wav', 'es': 'audio/6650/es/cuida_tu_boca_baboso.wav'},  # shut_your_mouth_vo: Bebop en el 2-1, "Watch your mouth, slime ball"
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
    print('tabla: %d imagenes/audios x 3 idiomas, faltan %d' % (len(LANG_ASSETS), bad))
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
        if os.path.basename(f) == 'lang_multi.res':
            continue          # (16/12) sus rutas son SIEMPRE las de cada idioma (fuentes latinas, imagenes ES / PT): ver multi()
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
    multi(lang)
    return 0


MULTI_RES = 'lang_multi.res'
MULTI_MARK = b'//LANG '
MULTI_ENTRY = re.compile(rb'^\s*[A-Z]+\s+\w+\s+"')


def multi(lang):
    """(16/12) res/lang_multi.res = las imagenes ES / PT de la FULL con selector de idioma (TMNT_MULTILANG). Solo la ROM en ingles
    (`en`) lo lleva: las ROM ES / PT son de un idioma fijo (ya usan las imagenes de su idioma en los .res de siempre), asi que aca
    se COMENTAN sus entradas (//LANG ) y al volver a `en` se descomentan."""
    f = os.path.join(RES, MULTI_RES)
    if not os.path.isfile(f):
        return
    b = open(f, 'rb').read()
    out = []
    for l in b.split(b'\n'):
        if lang == 'en' and l.startswith(MULTI_MARK):
            l = l[len(MULTI_MARK):]
        elif lang != 'en' and MULTI_ENTRY.match(l):
            l = MULTI_MARK + l
        out.append(l)
    nb = b'\n'.join(out)
    if nb != b:
        open(f, 'wb').write(nb)
        print('%s: %s' % (MULTI_RES, 'entradas apagadas (ROM de un solo idioma)' if lang != 'en' else 'entradas encendidas'))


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
