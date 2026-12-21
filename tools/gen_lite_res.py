#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_lite_res.py (07/12) -- deja los res/*.res listos para la edicion LITE (o los devuelve a FULL).

LITE (sin mapper, tiene que entrar en 4 MB; ver tools/mapper/README.md) es el juego en MEGA MODE solo, sin voice over,
sin la intro cantada y sin varias pantallas. rescomp no tiene preprocesador, asi que lo que LITE no lleva se saca igual que
hace gen_lang_res.py con los idiomas: este script reescribe los .res antes de compilar y los vuelve a dejar como estaban
al terminar (los .res que se suben al repositorio son los de FULL).

  python tools/gen_lite_res.py lite     aplica LITE (si ya estaba aplicado, primero vuelve a FULL: es idempotente)
  python tools/gen_lite_res.py full     restaura los .res originales (no hace nada si LITE no esta aplicado)
  python tools/gen_lite_res.py mega5    (12/12) edicion MEGA5: FULL con mapper SSF y tope de 5 MB, sin ARCADE ni COMICS (ver abajo)
  python tools/gen_lite_res.py --list   muestra que se saca y cuanto pesa cada cosa en out/symbol.txt (si existe)

MEGA5 (12/12, DEVLOG 398): FULL (mapper SSF, tope de 5 MB) sin ARCADE ni COMICS. Conserva los voice over, la nieve, el dojo, la cutscene del
skate, el credito de SanSenpai35 y la pantalla de iniciales. Saca solo: las hojas COMICS (*_player_toys), los paneles del selector MEGA / ARCADE,
la intro cantada (intro_title_pcm: suena el vgm "Opening Demo"), la cutscene de la ciudad (cut_city*.res; su pista 15 a vgm vacio), los perfiles
(profiles.res; pista 02 a vgm vacio) y los SFX unificados (SFX_ALIAS menos shredder_ray_sfx: el rayo de Shredder conserva su version fuerte);
y pasa los jefes y sprites de nivel a APLIB (APLIB_SPRITES, igual que LITE). El codigo lo acompana con `#if TMNT_SLIM` (= LITE o MEGA5) y
`#if TMNT_MEGA5` (src/build_config.h).

Que hace 'lite' (el codigo lo acompana con `#if TMNT_LITE` / `#if TMNT_FULL`; ver DEVLOG 294):
  1. Saca ENTRADAS (se comentan con "//LITE "): cut_city*.res (cutscene de la ciudad), cut_skate_far.res (cutscene de las patinetas), los paneles de mode_select.res (MEGA / ARCADE),
     profiles.res (perfiles), las 4 hojas COMICS de las tortugas (*_player_toys), el logo y el esqueleto del credito de
     SanSenpai (menus.res) y intro_title_pcm (la intro cantada).
  2b. SFX unificados (SFX_ALIAS): elevator_door = capsule_door, iron_ball = foot_soldier_explode, hydrant = hydrant_water, drill = elevator_tecnodrome, boss_hit = boss_hit_v2 (src/audio.h).
  2. Los VOICE OVER (WAV) pasan a UNA muestra de silencio de 256 bytes (res/audio/lite/silence.wav): el codigo sigue
     existiendo y llamandolos, no suenan y no pesan.
  3. Pistas del paquete XGM2 que LITE no usa (The Sewers del arcade, SanSenpai, perfiles, Spring is Here, Enter Your Name)
     pasan a un VGM vacio (res/music/lite/silence.vgm). Los indices del paquete no cambian.
  4. Activa `music_intro_arcade` ("Opening Demo", instrumental) para la intro: con INTRO_TITLE_PCM = 0 (res/scenes.h) la intro
     suena con el vgm en lugar del PCM cantado.
  5. (07/12) Sin los niveles 3-1 (nieve) ni 5-2 (dojo): level_snow*.res y level_dojo*.res enteros, sus musicas (Winter's Here, Shogun)
     a vgm vacio y el codigo de esos niveles fuera con `#if TMNT_FULL` (el recorrido salta con gameModeSkip).
  6. (07/12) Jefes, explosiones grandes, capsulas y sprites de un nivel: compresion FAST -> APLIB (APLIB_SPRITES): ~76 KB menos,
     pero APLIB descomprime mas lento. TMNT_LITE_APLIB=0 en el entorno lo desactiva.
Los originales se guardan en tools/.lite_orig/ (no se sube al repositorio) y 'full' los vuelve a copiar encima.
Los silence.wav / silence.vgm los crea este script (el repo ignora *.wav y *.vgm).
Orden en los .bat: gen_lang_res <idioma> -> gen_lite_res lite -> make -> gen_lite_res full -> gen_lang_res en.
"""
import os, re, shutil, struct, sys, wave

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
RES = os.path.join(ROOT, 'res')
BAK = os.path.join(ROOT, 'tools', '.lite_orig')
ACTIVE = os.path.join(BAK, 'ACTIVE')

STUB_WAV = 'audio/lite/silence.wav'
STUB_VGM = 'music/lite/silence.vgm'
# (17/12) FIRE! (nivel 1-1): FULL toca la version alternativa del musico ("fire prueba samples switch bank", 2 bloques PCM mas: +8 KB de vgm);
# LITE y MEGA5 siguen con el "04 - Fire" de siempre. tools/music_pack.txt (la fuente del paquete) apunta a la de FULL.
FIRE_FULL = 'music/fire prueba samples switch bank.vgm'
FIRE_SLIM = 'music/04 - Fire.vgm'
# (17/12) Idem con otros 4 temas (April's Room, Parking Garage, Highway Blockade, Fight!): FULL toca las versiones nuevas del musico
# ("... prueba samples ..."); LITE y MEGA5 conservan los originales. (20/12) Parking Garage, Highway Blockade y Fight! de FULL pasan a las
# versiones corregidas del musico (06 - Fight! (Boss Fight), 14 - Parking Garage ..., 15 - Highway Blockade ...); (20/12, 2da tanda) April's Room tambien pasa a la version corregida del musico (05 - April's Room (Scene 1-2)) y Parking Garage /
# Highway Blockade se actualizan con el mismo nombre de archivo; Fire sigue con la "prueba". SLIM_SWAPS = [(version de FULL, version de las ediciones recortadas)].
SLIM_SWAPS = [(FIRE_FULL, FIRE_SLIM),
              ("music/05 - April's Room (Scene 1-2).vgm", "music/05 - April's Room.vgm"),
              ('music/14 - Parking Garage - The Factory (Scene 3-2 & Scene 5-1).vgm', 'music/11 - Parking Garage - The Factory.vgm'),
              ('music/15 - Highway Blockade (Scene 4-1).vgm', 'music/14 - Highway Blockade.vgm'),
              ('music/06 - Fight! (Boss Fight).vgm', 'music/06 - Fight!.vgm')]
MARK = '//LITE '

# --- 1. Entradas que se sacan -------------------------------------------------------------------
DROP_FILES = ['lang_multi.res',   # (16/12) las imagenes ES / PT de la FULL con selector de idioma (TMNT_MULTILANG): LITE es de un solo idioma
              'cut_city.res', 'cut_city_far.res', 'cut_skate_far.res', 'profiles.res',      # todo el archivo
              'level_snow.res', 'level_snow_far.res', 'level_dojo.res', 'level_dojo_far.res']   # (07/12) sin 3-1 (nieve) ni 5-2 (dojo)
DROP_NAMES = {                                                                          # solo estas entradas
    'chars.res': ['leo_player_toys', 'mike_player_toys', 'don_player_toys', 'raph_player_toys'],
    'menus.res': ['sansenpai_logo', 'skeleton_music'],
    'cutscenes.res': ['cut_tt_leo', 'cut_tt_mike', 'cut_tt_don', 'cut_tt_raph'],   # (13/12) las tortugas que saltan al Technodrome (cut_scenes.c, #if !TMNT_LITE)
    'mode_select.res': ['ms2_banner', 'ms2_mega', 'ms2_arcade'],   # ms2_bg se queda: es el fondo animado de la seleccion de jugadores
    'audio.res': ['intro_title_pcm', 'van_crash_sfx', 'missile_launch_sfx', 'slash_swing_sfx', 'tiger_sfx', 'dojo_door_sfx', 'spring_vo', 'atk_leo1_vo', 'atk_leo3_vo', 'atk_mike_vo', 'atk_don_vo', 'atk_raph_vo', 'knife_stab_sfx'],   # (15/12) knife_stab_sfx: la cuchillada del arcade, solo FULL   # (14/12) spring_vo: la voz de la cutscene de la ciudad (que LITE no tiene)   # (11/12) los dos ultimos: solo la nieve y el dojo (FULL)   # (+ los alias de SFX_ALIAS, ver abajo) (08/12) van_crash_sfx: en LITE el choque encadena explosiones (cut_scenes.c)
}

# --- 2. Voice over -> silencio ------------------------------------------------------------------
# Los *_vo mas tres frases que se llaman *_sfx (Say your prayers, la risa de Shredder, "Do not resist us").
# (07/12) scream_april (el grito de April, suena 3 veces en el juego) SI se queda en LITE: 4,5 KB.
EXTRA_VO = {'say_your_p_sfx', 'shredder_laugh_sfx', 'robot_twip_sfx'}   # robot_twip_sfx = "Do not resist us" del robot del latigo (07/12)

# --- 2b. SFX unificados: la entrada (alias) se saca y el codigo usa la de 'destino' (macro en src/audio.h) -------
SFX_ALIAS = {
    'elevator_door_sfx': 'capsule_door_sfx',
    'iron_ball_sfx': 'foot_soldier_explode',
    'hydrant_sfx': 'hydrant_water_sfx',
    'drill_sfx': 'elevator_tecnodrome_sfx',   # (08/12) 15.360 B
    'shredder_ray_sfx': 'electric_shock_sfx', # (12/12) el rayo de Shredder = electric_shock con ganancia: LITE usa el original (7.680 B menos)
    'boss_hit': 'boss_hit_v2_sfx',            # (08/12) 1.280 B (res/player.c lo define a mano: no ve src/audio.h)
}

# --- 3. Pistas del paquete XGM2 que LITE no usa -> VGM vacio --------------------------------------
STUB_TRACKS = [
    'music/10 - The Sewers.vgm',                         # el del ARCADE (LITE solo tiene el de Mega Mode, el 30)
    'music/16 - Highway Chaser.vgm',                     # (16/12) idem del skate: el del ARCADE (LITE solo lleva el 31, el de Mega Mode)
    'music/00 - SanSenpai Credit.vgm',                   # credito de SanSenpai35
    'music/02 - Character Profiles.vgm',                 # perfiles
    'music/15 - Spring is Here (Cutscene).vgm',          # cutscene de la ciudad
    'music/29 - Enter Your Name.vgm',                    # carga de iniciales
    'music/21 - Thank You My Turtles (Cutscene).vgm',    # temas propios de las cutscenes (cutThemeStart no los toca en LITE)
    'music/12 - Tonight I dine on Turtle Soup (Cutscene).vgm',
    "music/18 - It's Technodrome (Cutscene).vgm",
    "music/13 - Winter's Here (Scene 3-1).vgm",           # (07/12) musica del nivel de la nieve (3-1), que LITE no lleva
    'music/24 - Shogun.vgm',                             # (07/12) musica del dojo (5-2), que LITE no lleva
]

# --- 3b. Sprites que pasan de FAST (LZ4W) a APLIB (-10 a -15 % de ROM; descomprime mas lento) --------------------
# Solo jefes, explosiones grandes, capsulas y sprites de un nivel (casi nunca coinciden varios en pantalla).
# NO se tocan los jugadores ni los foot soldiers (chars.res / enemies.res): cambian de cuadro todo el tiempo.
APLIB_SPRITES = {                                   # archivo -> sprites (los que ganan >= 300 bytes; medido con rescomp, 07/12)
    'baxter_res.res': ['baxter_boom', 'baxter_rat', 'rat_boom'],
    'cutscenes.res': ['cut_sewer_april', 'kiss_back2'],
    'final_bosses.res': ['krang_boom', 'krang_boss', 'shredder_boss'],
    'granitor_res.res': ['granitor_boom', 'granitor_boss', 'granitor_flame'],
    'intro.res': ['sega_logo_spr', 'sega_logo_wave_spr', 'sgdk_logo_shine_spr'],
    'intro_tmnt_far.res': ['intro_turtles'],
    'level1_far.res': ['final_turtles', 'turtle_portrait'],
    'level2_far.res': ['shredder_lvl1'],
    'level3_1_far.res': ['sewer_explosao', 'sewer_mis_splash', 'sewer_mouser', 'sewer_ratking'],
    'level4_1_far.res': ['baxter_fly', 'baxter_fly_beam_h', 'garage_boom_big', 'garage_capsule', 'garage_car_l', 'garage_car_r'],
    'level5_1_far.res': ['fw_bomb_boom', 'fw_moto_alone', 'fw_thr_body', 'fw_tire_pile', 'fw_valla', 'mouser_boom', 'mouser_boss'],
    'level6_1_far.res': ['sk_van_b0', 'sk_van_b1', 'sk_van_b2'],     # (08/12) antes sk_van_body (3 cuadros); (17/12) movidas a FAR
    'level7_1_far.res': ['factory_bee', 'splinter_free', 'mousers_splinter'],   # (17/12) mousers_splinter movida a FAR
    'level8_1_far.res': ['techno_bolt', 'techno_spray'],
    'menus.res': ['hs_portraits'],
    'props_2_1_far.res': ['l21_bill_flat', 'l21_bill_front', 'l21_hydrant_spray'],
    'roof_april_far.res': ['roof_climb', 'roof_climb_far', 'roof_far', 'roof_near', 'roof_tiny'],
    'traag_res.res': ['traag_boss'],
}

# --- 4. Lineas que LITE descomenta --------------------------------------------------------------
ENABLE_LINES = [
    '// XGM2 music_intro_arcade "music/01b - Opening Demo (FM6 libre).vgm"',
]

NAPLIB = [0]
# TMNT_LITE_APLIB=0 en el entorno desactiva el paso a APLIB (si en consola los jefes se ven lentos al cambiar de cuadro)
APLIB_ON = os.environ.get('TMNT_LITE_APLIB', '1') != '0'
ENTRY = re.compile(r'^\s*([A-Za-z0-9_]+)\s+(\w+)\s+"')


def read(path):
    with open(path, 'r', encoding='latin1', newline='') as f:
        return f.read()


def write(path, text):
    with open(path, 'w', encoding='latin1', newline='') as f:
        f.write(text)


def make_stubs():
    p = os.path.join(RES, STUB_WAV)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    w = wave.open(p, 'wb')
    w.setnchannels(1); w.setsampwidth(1); w.setframerate(6650)
    w.writeframes(bytes([128]) * 256)          # 8 bit sin signo: 128 = silencio
    w.close()
    p = os.path.join(RES, STUB_VGM)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    h = bytearray(0x40)
    h[0:4] = b'Vgm '
    struct.pack_into('<I', h, 0x08, 0x150)     # version 1.50
    struct.pack_into('<I', h, 0x34, 0x0C)      # offset de los datos (relativo a 0x34): justo despues de la cabecera
    data = bytearray(h) + b'\x66'              # 0x66 = fin
    struct.pack_into('<I', data, 0x04, len(data) - 4)
    with open(p, 'wb') as f:
        f.write(bytes(data))


# --- 5. (12/12) Perfil de cada edicion ----------------------------------------------------------
# MEGA5 = FULL (mapper SSF, tope de 5 MB) menos: hojas COMICS, selector MEGA / ARCADE, intro cantada, cutscene de la ciudad, perfiles,
# SFX unificados y jefes en APLIB. Conserva los voice over, la nieve, el dojo, el skate, el credito de SanSenpai y las iniciales.
MEGA5_DROP_FILES = ['lang_multi.res', 'cut_city.res', 'cut_city_far.res', 'profiles.res']   # (16/12) lang_multi.res: solo la FULL lleva los tres idiomas
MEGA5_DROP_NAMES = {
    'chars.res': DROP_NAMES['chars.res'],
    'mode_select.res': DROP_NAMES['mode_select.res'],
    'audio.res': ['intro_title_pcm', 'spring_vo', 'atk_leo1_vo', 'atk_leo3_vo', 'atk_mike_vo', 'atk_don_vo', 'atk_raph_vo', 'knife_stab_sfx'],   # (15/12) knife_stab_sfx: solo FULL   # (14/12) los golpes del arcade por tortuga: solo FULL   # (14/12) spring_vo: la voz de la cutscene de la ciudad
}
MEGA5_ALIAS = {k: v for k, v in SFX_ALIAS.items() if k != 'shredder_ray_sfx'}   # el rayo de Shredder conserva su version fuerte (394)
MEGA5_STUB_TRACKS = ['music/02 - Character Profiles.vgm', 'music/15 - Spring is Here (Cutscene).vgm']   # sus pantallas ya no estan
EDITIONS = {
    'lite':  dict(label='LITE',  drop_files=DROP_FILES, drop_names=DROP_NAMES, alias=SFX_ALIAS, tracks=STUB_TRACKS, vo=True),
    'mega5': dict(label='MEGA5', drop_files=MEGA5_DROP_FILES, drop_names=MEGA5_DROP_NAMES, alias=MEGA5_ALIAS,
                  tracks=MEGA5_STUB_TRACKS, vo=False),
}
P = EDITIONS['lite']      # edicion en curso (la cambia main())


def active_info():
    """(edicion aplicada o None, lista de .res que toco). ACTIVE: 'LITE aplicado' / 'MEGA5 aplicado' + un nombre de .res por linea."""
    try:
        lines = open(ACTIVE).read().split('\n')
    except OSError:
        return None, []
    head = lines[0]
    if head.startswith('LITE') or head.startswith('MEGA5'):
        return head.split()[0], [l.strip() for l in lines[1:] if l.strip().endswith('.res')]
    return None, []


def is_active():
    return active_info()[0] is not None


def restore():
    ed, files = active_info()
    if ed is None:
        return False
    # (12/12) solo los .res que ESTA aplicacion toco (antes: todos los de tools/.lite_orig, que podian ser copias viejas)
    for n in (files or [x for x in os.listdir(BAK) if x.endswith('.res')]):
        shutil.copyfile(os.path.join(BAK, n), os.path.join(RES, n))
    with open(ACTIVE, 'w') as f:
        f.write('FULL\n')        # (no se borra: hay entornos donde no se puede)
    return True


def vo_names(audio_text):
    names = set()
    for l in audio_text.split('\n'):
        m = re.match(r'^\s*WAV\s+(\w+)\s+"', l)
        if m and (m.group(1).endswith('_vo') or m.group(1) in EXTRA_VO):
            names.add(m.group(1))
    return names


def transform(fname, text):
    out = []
    drop_all = fname in P['drop_files']
    drop = set(P['drop_names'].get(fname, []))
    if fname == 'audio.res':
        drop |= set(P['alias'])
    vos = vo_names(text) if (fname == 'audio.res' and P['vo']) else set()
    apl = set(APLIB_SPRITES.get(fname, [])) if APLIB_ON else set()
    for l in text.split('\n'):
        m = ENTRY.match(l)
        if m and (drop_all or m.group(2) in drop):
            l = MARK + l
        elif m and m.group(2) in vos:
            l = re.sub(r'"[^"]+"', '"%s"' % STUB_WAV, l, count=1)
        elif m and m.group(2) in apl:
            l = re.sub(r'\bFAST\b', 'APLIB', l, count=1)
            if 'APLIB' not in l: sys.exit('ERROR: %s/%s no tiene FAST para pasar a APLIB' % (fname, m.group(2)))
            NAPLIB[0] += 1
        elif fname == 'audio.res':
            for e in ENABLE_LINES:
                if l.strip() == e:
                    l = l.replace('// XGM2', 'XGM2', 1)
            if m and m.group(2) == 'music_pack':
                for t in P['tracks']:
                    l = l.replace('"%s"' % t, '"%s"' % STUB_VGM)
                for fa, sl in SLIM_SWAPS:
                    l = l.replace('"%s"' % fa, '"%s"' % sl)    # (17/12) las ediciones recortadas conservan los temas originales
        out.append(l)
    return '\n'.join(out)


def check_aliases():
    """src/audio.h tiene que definir exactamente los alias de SFX_ALIAS (si no, el codigo no compila o suena otra cosa).
    (12/12) MEGA5 usa todos menos shredder_ray_sfx: ese define tiene que estar dentro de `#if TMNT_LITE` (el resto, en `#if TMNT_SLIM`)."""
    t = read(os.path.join(ROOT, 'src', 'audio.h'))
    found = dict(re.findall(r'^#define\s+(\w+)\s+(\w+)', t, re.M))
    found.pop('TMNT_AUDIO_WRAP_H', None)
    if found != SFX_ALIAS:
        sys.exit('ERROR: los alias de src/audio.h no coinciden con SFX_ALIAS (%s vs %s)' % (found, SFX_ALIAS))
    if not re.search(r'#if TMNT_LITE[^\n]*\n#define\s+shredder_ray_sfx\b', t):
        sys.exit('ERROR: src/audio.h: shredder_ray_sfx tiene que ir solo en `#if TMNT_LITE` (MEGA5 conserva el rayo fuerte)')
    if not re.search(r'#if TMNT_SLIM[^\n]*\n#define\s+elevator_door_sfx\b', t):
        sys.exit('ERROR: src/audio.h: los alias comunes tienen que ir en `#if TMNT_SLIM`')


def apply(ed):
    global P
    P = EDITIONS[ed]
    check_aliases()
    restore()
    os.makedirs(BAK, exist_ok=True)
    make_stubs()
    touched = []
    files = sorted(set(P['drop_files']) | set(P['drop_names']) | set(APLIB_SPRITES) | {'audio.res'})
    for fname in files:
        p = os.path.join(RES, fname)
        if not os.path.isfile(p):
            sys.exit('falta ' + p)
        text = read(p)
        shutil.copyfile(p, os.path.join(BAK, fname))
        new = transform(fname, text)
        if new != text:
            write(p, new)
            touched.append(fname)
    with open(ACTIVE, 'w') as f:
        f.write('%s aplicado\n' % P['label'] + ''.join(n + '\n' for n in files))
    print('%s: .res modificados: %s' % (P['label'], ', '.join(touched)))
    # control: lo que quedo sin aplicar
    a = read(os.path.join(RES, 'audio.res'))
    nstub = a.count('"%s"' % STUB_WAV)
    ntrk = a.count('"%s"' % STUB_VGM)
    print('%s: %d voice over -> silencio, %d pistas XGM2 -> vgm vacio, %d sprites FAST -> APLIB' % (P['label'], nstub, ntrk, NAPLIB[0]))
    want = sum(len(v) for v in APLIB_SPRITES.values()) if APLIB_ON else 0
    if NAPLIB[0] != want:
        sys.exit('ERROR: se esperaban %d sprites APLIB y se cambiaron %d' % (want, NAPLIB[0]))
    if ntrk != len(P['tracks']):
        sys.exit('ERROR: se esperaban %d pistas del paquete y se cambiaron %d (cambio el nombre de algun vgm en audio.res?)'
                 % (len(P['tracks']), ntrk))
    if (nstub > 0) != P['vo']:
        sys.exit('ERROR: voice over -> silencio: %d (edicion %s)' % (nstub, P['label']))
    for fa, sl in SLIM_SWAPS:
        if '"%s"' % fa in a or '"%s"' % sl not in a:
            sys.exit('ERROR: el paquete de musica de %s tiene que usar %s (no la alternativa de FULL)' % (P['label'], sl))
    if not re.search(r'^XGM2\s+music_intro_arcade\s+"', a, re.M):
        sys.exit('ERROR: no se pudo activar music_intro_arcade en audio.res (cambio esa linea?)')
    if re.search(r'^WAV\s+intro_title_pcm', a, re.M):
        sys.exit('ERROR: intro_title_pcm sigue en audio.res')


def lite():
    apply('lite')


def mega5():
    apply('mega5')


def full():
    if restore():
        print('FULL: .res restaurados')
    else:
        print('FULL: LITE / MEGA5 no estaba aplicado (nada que restaurar)')


def listing():
    sym = os.path.join(ROOT, 'out', 'symbol.txt')
    sizes = {}
    if os.path.isfile(sym):
        rows = []
        for l in open(sym, encoding='latin1'):
            p = l.split()
            if len(p) == 3 and p[1] not in 'aA':
                rows.append((int(p[0], 16), p[2]))
        rows.sort()
        for i, (a, n) in enumerate(rows):
            j = i + 1
            while j < len(rows) and rows[j][0] == a:
                j += 1
            if j < len(rows):
                sizes[n] = max(sizes.get(n, 0), min(rows[j][0] - a, 0x100000))
    tot = 0
    for fname in sorted(set(DROP_FILES) | set(DROP_NAMES)):
        text = read(os.path.join(RES, fname))
        for l in text.split('\n'):
            m = ENTRY.match(l)
            if m and (fname in DROP_FILES or m.group(2) in DROP_NAMES.get(fname, [])):
                s = sizes.get(m.group(2), 0)
                tot += s
                print('%-18s %-28s %8d' % (fname, m.group(2), s))
    print('total (sin VO ni pistas): %d bytes' % tot)


if __name__ == '__main__':
    arg = sys.argv[1] if len(sys.argv) == 2 else ''
    if arg == 'lite':
        lite()
    elif arg == 'mega5':
        mega5()
    elif arg == 'full':
        full()
    elif arg == '--list':
        listing()
    else:
        sys.exit(__doc__)
