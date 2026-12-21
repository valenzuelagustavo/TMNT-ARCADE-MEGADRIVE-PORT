#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
check_edition.py (01/11) -- revisa out/rom.bin segun la edicion (FULL o LITE) y la copia con nombre
==============================================================================================
Una sola base de codigo, dos ediciones (ver src/build_config.h):

  FULL  cabecera "SEGA SSF"        fin de ROM 0x7FFFFF  (mapper; puede pasar de 4 MB)
  LITE  cabecera "SEGA MEGA DRIVE" fin de ROM 0x3FFFFF  (sin mapper; tiene que entrar en 4 MB)

Uso:  python tools/mapper/check_edition.py full|lite|mega5 [tester] [es|pt]
(12/12) mega5 = FULL con tope de 5 MB (tools/gen_lite_res.py mega5, src/build_config.h): cabecera SSF y falla si pasa de 5 MB.
Sale con codigo 1 si la cabecera no coincide con la edicion pedida o si LITE pasa de 4 MB.
(29/11) El ultimo argumento opcional es el IDIOMA de la ROM (es o pt; sin el, ingles): se comprueba que la ROM
traiga los textos de ese idioma (sonda de src/text.h) y la copia sale con sufijo _es / _pt (antes del _tester).
(16/12) La FULL sin idioma (ingles) lleva los tres con selector al iniciar (TMNT_MULTILANG): se comprueba que traiga EN, ES y PT.
Si todo esta bien copia out/rom.bin a out/tmnt_megadrive_port_<version>_<edicion>.bin
(la version sale de GAME_VERSION en src/scenes.c). Esa copia es la que se publica.

(04/11) (12/11: ahora en un archivo aparte, _full_pad5mb.bin; _full.bin queda sin relleno) La copia FULL rellena sale con 0xFF hasta 5 MB (0x500000): el Everdrive MD v2.6
solo activa el bank switching con ROMs de mas de 4 MB, y los testers que la rellenaban a
mano la corrompian. Los bytes de relleno nunca se leen; out/rom.bin queda tal cual.
"""
import os
import re
import shutil
import struct
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
ROM = os.path.join(ROOT, 'out', 'rom.bin')
LIMIT_4MB = 0x400000
FULL_PAD_SIZE = 0x500000      # (04/11) tamano publicado de FULL (Everdrive MD v2.6)
EXPECT = {
    'full': ('SEGA SSF', 0x7FFFFF),
    'lite': ('SEGA MEGA DRIVE', 0x3FFFFF),
    'mega5': ('SEGA SSF', 0x7FFFFF),     # (12/12) como FULL, pero con tope de 5 MB
}


# (29/11) Cadenas que tienen que estar (y las que no) segun el idioma: sirve para cazar una ROM compilada con el
# flag equivocado. Sale de src/text.h: en las ROM ES/PT la 'a' de la fuente es la Á, la 'd' la Ã, etc.
LANG_PROBE = {
    'en': (b'2 TURTLES\0', b'2 TORTUGAS'),
    'es': (b'2 TORTUGAS', b'2 TURTLES\0'),
    'pt': (b'2 TARTARUGAS', b'2 TURTLES\0'),
}


def game_version():
    src = open(os.path.join(ROOT, 'src', 'scenes.c'), encoding='latin1').read()
    m = re.search(r'#define\s+GAME_VERSION\s+"([^"]+)"', src)
    return m.group(1) if m else 'x.y.z'


def main():
    # (25/11) argumento opcional "tester": la copia sale con sufijo _tester (build de testers, no publicar)
    # (29/11) argumento opcional "es" o "pt": idioma de la ROM (sin el, ingles)
    rest = sys.argv[2:]
    tester = 'tester' in rest
    lang = next((a for a in rest if a in ('es', 'pt')), 'en')
    if len(sys.argv) < 2 or sys.argv[1] not in EXPECT or any(a not in ('tester', 'es', 'pt') for a in rest) \
            or len(rest) != len(set(rest)) or ('es' in rest and 'pt' in rest):
        print(__doc__)
        return 2
    ed = sys.argv[1]
    d = open(ROM, 'rb').read()
    system = d[0x100:0x110].decode('latin1').strip()
    rom_end = struct.unpack('>I', d[0x1A4:0x1A8])[0]
    want_sys, want_end = EXPECT[ed]
    ok = True
    print('edicion %s: cabecera "%s", fin de ROM 0x%X, tamano %d KB' % (ed.upper(), system, rom_end, len(d) // 1024))
    if system != want_sys:
        print('ERROR: la cabecera deberia decir "%s"' % want_sys)
        ok = False
    if rom_end != want_end:
        print('ERROR: el fin de ROM deberia ser 0x%X' % want_end)
        ok = False
    want_txt, forbid_txt = LANG_PROBE[lang]
    # (16/12) FULL en ingles (sin es / pt) = ROM con selector de idioma (TMNT_MULTILANG, src/lang.h): trae los TRES idiomas
    # (LITE y MEGA5 siguen siendo de un solo idioma).
    multi = (ed == 'full' and lang == 'en')
    if multi:
        for l in ('en', 'es', 'pt'):
            if LANG_PROBE[l][0] not in d:
                print('ERROR: la FULL con selector de idioma no trae los textos de "%s" (%r): compilada con -DTMNT_MULTILANG=0?' % (l, LANG_PROBE[l][0]))
                ok = False
    elif want_txt not in d:
        print('ERROR: la ROM no trae los textos de "%s" (%r): compilada con otro TMNT_LANG?' % (lang, want_txt))
        ok = False
    if forbid_txt in d and not multi:
        print('ERROR: la ROM "%s" trae textos de otro idioma (%r)' % (lang, forbid_txt))
        ok = False
    print(('idiomas EN / ES / PT (selector): textos verificados' if multi else 'idioma %s: textos verificados' % lang.upper()) if ok else 'idioma %s: FALLO' % lang.upper())
    if ed == 'lite' and len(d) > LIMIT_4MB:
        print('ERROR: LITE no entra en 4 MB (%d KB de 4096 KB): hay que recortar contenido extra' % (len(d) // 1024))
        ok = False
    elif ed == 'lite':
        print('LITE: quedan %d KB hasta los 4 MB' % ((LIMIT_4MB - len(d)) // 1024))
    if ed == 'mega5' and len(d) > FULL_PAD_SIZE:
        print('ERROR: MEGA5 no entra en 5 MB (%d KB de %d KB): hay que recortar contenido' % (len(d) // 1024, FULL_PAD_SIZE // 1024))
        ok = False
    elif ed == 'mega5':
        print('MEGA5: quedan %d KB hasta los 5 MB (la ROM mide %d KB, alineada a 128 KB)' % ((FULL_PAD_SIZE - len(d)) // 1024, len(d) // 1024))
    if not ok:
        print('(si los .o de out/ son de la otra edicion: hacer "clean"; los scripts ya lo hacen)')
        return 1
    suf = ('_' + lang if lang != 'en' else '') + ('_tester' if tester else '')
    dst = os.path.join(ROOT, 'out', 'tmnt_megadrive_port_%s_%s%s.bin' % (game_version(), ed, suf))
    if ed in ('full', 'mega5'):
        if len(d) > FULL_PAD_SIZE:
            # (01/12) Ya no corta el build: la ROM pasa de 5 MB (el tamano publicado para el Everdrive MD v2.6),
            # asi que no hay nada que rellenar. Sale solo _full.bin (la ROM tal cual, alineada a 128 KB por sizebnd);
            # NO se genera _pad5mb. El mapper SSF aguanta mas de 5 MB; lo que no esta probado es una v2.6 con este
            # archivo: si los testers con esa flashera avisan que no arranca, hay que volver a entrar en 5 MB.
            shutil.copyfile(ROM, dst)
            print('AVISO: FULL pasa de 5 MB (%d KB, %d KB de mas): sin relleno ni _pad5mb; probar en Everdrive v2.6'
                  % (len(d) // 1024, (len(d) - FULL_PAD_SIZE) // 1024))
            print('OK -> %s' % os.path.relpath(dst, ROOT))
            return 0
        # (12/11) Salen DOS archivos: _full.bin (la ROM tal cual) y _full_pad5mb.bin (rellena con 0xFF
        # hasta 5 MB: la que hay que dar a los testers con Everdrive basicos / v2.6).
        shutil.copyfile(ROM, dst)
        pad = dst[:-4] + '_pad5mb.bin'
        out = d + b'\xff' * (FULL_PAD_SIZE - len(d))
        with open(pad, 'wb') as f:
            f.write(out)
        # Relectura: que el archivo escrito mida 5 MB y empiece igual que la ROM.
        chk = open(pad, 'rb').read()
        if len(chk) != FULL_PAD_SIZE or chk[:len(d)] != d:
            print('ERROR: el archivo rellenado no coincide con la ROM')
            return 1
        print('%s: %d KB de ROM + relleno 0xFF hasta %d KB' % (ed.upper(), len(d) // 1024, FULL_PAD_SIZE // 1024))
        print('OK -> %s (sin relleno)' % os.path.relpath(dst, ROOT))
        dst = pad
    else:
        shutil.copyfile(ROM, dst)
    print('OK -> %s' % os.path.relpath(dst, ROOT))
    return 0


if __name__ == '__main__':
    sys.exit(main())
