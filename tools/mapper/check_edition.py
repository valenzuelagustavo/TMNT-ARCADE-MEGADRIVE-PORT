#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
check_edition.py (01/11) -- revisa out/rom.bin segun la edicion (FULL o LITE) y la copia con nombre
==============================================================================================
Una sola base de codigo, dos ediciones (ver src/build_config.h):

  FULL  cabecera "SEGA SSF"        fin de ROM 0x7FFFFF  (mapper; puede pasar de 4 MB)
  LITE  cabecera "SEGA MEGA DRIVE" fin de ROM 0x3FFFFF  (sin mapper; tiene que entrar en 4 MB)

Uso:  python tools/mapper/check_edition.py full|lite
Sale con codigo 1 si la cabecera no coincide con la edicion pedida o si LITE pasa de 4 MB.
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
}


def game_version():
    src = open(os.path.join(ROOT, 'src', 'scenes.c'), encoding='latin1').read()
    m = re.search(r'#define\s+GAME_VERSION\s+"([^"]+)"', src)
    return m.group(1) if m else 'x.y.z'


def main():
    # (25/11) tercer argumento opcional "tester": la copia sale con sufijo _tester (build de testers, no publicar)
    if len(sys.argv) not in (2, 3) or sys.argv[1] not in EXPECT or (len(sys.argv) == 3 and sys.argv[2] != 'tester'):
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
    if ed == 'lite' and len(d) > LIMIT_4MB:
        print('ERROR: LITE no entra en 4 MB (%d KB de 4096 KB): hay que recortar contenido extra' % (len(d) // 1024))
        ok = False
    elif ed == 'lite':
        print('LITE: quedan %d KB hasta los 4 MB' % ((LIMIT_4MB - len(d)) // 1024))
    if not ok:
        print('(si los .o de out/ son de la otra edicion: hacer "clean"; los scripts ya lo hacen)')
        return 1
    suf = '_tester' if len(sys.argv) == 3 else ''
    dst = os.path.join(ROOT, 'out', 'tmnt_megadrive_port_%s_%s%s.bin' % (game_version(), ed, suf))
    if ed == 'full':
        if len(d) > FULL_PAD_SIZE:
            print('ERROR: FULL pasa de 5 MB (%d KB): no se puede rellenar' % (len(d) // 1024))
            return 1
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
        print('FULL: %d KB de ROM + relleno 0xFF hasta %d KB' % (len(d) // 1024, FULL_PAD_SIZE // 1024))
        print('OK -> %s (sin relleno)' % os.path.relpath(dst, ROOT))
        dst = pad
    else:
        shutil.copyfile(ROM, dst)
    print('OK -> %s' % os.path.relpath(dst, ROOT))
    return 0


if __name__ == '__main__':
    sys.exit(main())
