#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
check_mapper.py (23/10) -- revisa el reparto de la ROM para el mapper SSF
=======================================================================
Con ENABLE_BANK_SWITCH, SGDK usa las regiones 6 y 7 (0x300000-0x3FFFFF) como
ventanas para los datos "FAR". Todo lo que el juego lee DIRECTO de la ROM (el
codigo, los .res marcados NEAR: fondos streameados, tiles por cuadro, audio)
tiene que quedar en los primeros 3 MB (< 0x300000); lo FAR puede ir despues.

Lee out/symbol.txt, out/rom.bin y los res/*.res y dice:
  - cuanto ocupa la ROM y si pasa de 4 MB (ahi el mapper deja de ser opcional);
  - donde termina lo NEAR y cuanto queda hasta 0x300000;
  - cuanto hay en FAR y que .res lo aportan.
Sale con codigo 1 si la ROM pasa de 4 MB y (a) lo NEAR no entra en 3 MB, o (b) el
SGDK no tiene el arreglo de LZ4W_LOOKBACK en src/mapper.c (ver mas abajo).

LZ4W_LOOKBACK (05/11): los sprites/imagenes FAR comprimidos (LZ4W) pueden copiar bytes de
la ROM que quedaron hasta ~32 KB ANTES del stream. Si el dato esta en los primeros 64 KB
de una pagina de 512 KB que SGDK mapeo en la region 6, esos bytes se leen de la region 5
(otra cosa) y el grafico sale corrupto (globos del 1-1 en el 0x40211C). Pasa solo con
datos pasados los 4 MB (paginas 8+), por eso "lo que pasa de 4 MB se ve roto". El arreglo
vive en C:\SGDK\src\mapper.c (setBankPair: mapea la pagina N-1 en la region 6 y la N en
la 7) y hay que recompilar lib_ssf (build_sgdk_lib_ssf.bat). Parche: sgdk_mapper_lz4w_lookback.patch.

Uso (desde la raiz del proyecto, despues de compilar):
    python tools/mapper/check_mapper.py
"""
import os
import re
import sys
import glob
import collections

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
NEAR_LIMIT = 0x300000
ROM_4MB = 0x400000


def res_files():
    out = {}
    for f in sorted(glob.glob(os.path.join(ROOT, 'res', '*.res'))):
        near = False
        names = []
        for l in open(f, encoding='latin1'):
            code = l.split('//')[0].strip()
            if not code:
                continue
            if re.match(r'^NEAR$', code):
                near = True
                continue
            m = re.match(r'^(\w+)\s+(\w+)\s+"', code)
            if m:
                names.append((m.group(1), m.group(2)))
        out[os.path.basename(f)] = (near, names)
    return out


def sgdk_fix_state():
    """(tiene_el_arreglo, lib_desactualizada); None si no se encuentra C:\\SGDK."""
    gdk = os.environ.get('GDK_WIN', 'C:\\SGDK')
    src = os.path.join(gdk, 'src', 'mapper.c')
    lib = os.path.join(gdk, 'lib_ssf', 'libmd.a')
    if not os.path.isfile(src):
        return None
    has = 'LZ4W_LOOKBACK' in open(src, encoding='latin1').read()
    stale = (not os.path.isfile(lib)) or os.path.getmtime(lib) < os.path.getmtime(src)
    return has, stale


def main():
    rom = open(os.path.join(ROOT, 'out', 'rom.bin'), 'rb').read()
    end = len(rom) - 1
    while end > 0 and rom[end] in (0x00, 0xFF):
        end -= 1
    used = end + 1

    syms = []
    for l in open(os.path.join(ROOT, 'out', 'symbol.txt'), encoding='latin1'):
        p = l.split()
        if len(p) < 3 or p[1] in 'aA':
            continue
        a = int(p[0], 16)
        if a < used:
            syms.append((a, p[2]))
    syms.sort()

    files = res_files()
    owner = {}
    names = []
    for f, (near, lst) in files.items():
        for t, n in lst:
            names.append((n, f, near))
    names.sort(key=lambda x: -len(x[0]))

    def own(sym):
        for n, f, near in names:
            if sym == n or sym.startswith(n + '_'):
                return f, near
        return None, None

    # (18/11) Los BIN de un .res FAR (p.ej. bg_sewer_tiles en level3_1_far.res) tampoco terminan en
    # _data pero tambien son FAR: se reconocen por su nombre.
    far_bins = set(n for f, (near, lst) in files.items() if not near for t, n in lst if t == 'BIN')

    far_kb = collections.Counter()
    near_end = 0
    far_start = None
    for i, (a, n) in enumerate(syms):
        nxt = syms[i + 1][0] if i + 1 < len(syms) else used
        f, near = own(n)
        # Los blobs FAR: datos (no las estructuras ni las paletas) de un .res sin NEAR
        is_far = (f is not None and not near and n.endswith('_data')
                  and not n.endswith('palette_data'))
        if f is not None and not near and n in far_bins:
            is_far = True
        if is_far:
            far_kb[f] += nxt - a
            far_start = a if far_start is None else min(far_start, a)
        else:
            near_end = max(near_end, nxt)

    print('ROM usada      : %7.1f KB (%s 4 MB)' % (used / 1024, 'MAS de' if used > ROM_4MB else 'dentro de'))
    if used > ROM_4MB:
        print('*** Pasa de 4 MB (%.1f KB de mas): lo que queda pasado el 0x400000 depende del arreglo' % ((used - ROM_4MB) / 1024))
        print('*** LZ4W_LOOKBACK del mapper de SGDK (sin el, globos y cuadros de sprites salen corruptos).')
    print('NEAR hasta     : 0x%06X = %7.1f KB  (limite 3 MB: quedan %.1f KB)'
          % (near_end, near_end / 1024, (NEAR_LIMIT - near_end) / 1024))
    print('FAR            : %7.1f KB desde 0x%06X' % (sum(far_kb.values()) / 1024, far_start or 0))
    for f, s in far_kb.most_common():
        print('    %-22s %7.1f KB' % (f, s / 1024))
    nears = [f for f, (near, _) in files.items() if near]
    print('Archivos NEAR  : ' + ', '.join(n[:-4] for n in nears))
    if near_end > NEAR_LIMIT:
        msg = 'lo NEAR pasa de 3 MB (0x%06X)' % near_end
        if used > ROM_4MB:
            print('ERROR: ' + msg + ' y la ROM pasa de 4 MB: con el mapper se leerian datos equivocados.')
            return 1
        print('AVISO: ' + msg + '. Mientras la ROM no pase de 4 MB funciona igual, pero hay que bajarlo antes de crecer.')
    else:
        print('OK')
    if used > ROM_4MB:
        st = sgdk_fix_state()
        if st is None:
            print('AVISO: no encuentro SGDK (GDK_WIN / C:\\SGDK): no pude comprobar el arreglo LZ4W_LOOKBACK de src\\mapper.c.')
        elif not st[0]:
            print('ERROR: la ROM pasa de 4 MB y C:\\SGDK\\src\\mapper.c NO tiene el arreglo LZ4W_LOOKBACK:')
            print('       los graficos comprimidos cerca del inicio de una pagina (>= 0x400000) salen corruptos.')
            print('       Aplicar tools\\mapper\\sgdk_mapper_lz4w_lookback.patch y correr build_sgdk_lib_ssf.bat.')
            return 1
        elif st[1]:
            print('ERROR: mapper.c tiene el arreglo pero lib_ssf\\libmd.a es mas vieja: correr tools\\mapper\\build_sgdk_lib_ssf.bat y recompilar.')
            return 1
        else:
            print('SGDK: arreglo LZ4W_LOOKBACK presente y lib_ssf actualizada.')
        # (11/11) Cuadros de sprite SIN comprimir en FAR: el DMA en cola los lee del banco ya cambiado.
        gdk = os.environ.get('GDK_WIN', 'C:\\SGDK')
        spr = os.path.join(gdk, 'src', 'sprite_eng.c')
        lib = os.path.join(gdk, 'lib_ssf', 'libmd.a')
        if os.path.isfile(spr):
            if 'TMNT port (11/11)' not in open(spr, encoding='latin1').read():
                print('AVISO: C:\\SGDK\\src\\sprite_eng.c NO tiene el arreglo de DMA FAR (sgdk_sprite_far_dma.patch):')
                print('       cuadros chicos sin comprimir (proyectiles, efectos) pasados los 3 MB pueden salir rotos en')
                print('       consola real. Aplicar el patch y correr tools\\mapper\\build_sgdk_lib_ssf.bat.')
            elif os.path.isfile(lib) and os.path.getmtime(lib) < os.path.getmtime(spr):
                print('AVISO: sprite_eng.c tiene el arreglo de DMA FAR pero lib_ssf\\libmd.a es mas vieja: correr build_sgdk_lib_ssf.bat.')
            else:
                print('SGDK: arreglo de DMA FAR de sprites presente y lib_ssf actualizada.')
            # (11/11b) Subida de tiles que se perdia con la cola DMA llena (0.5.1, Dojo 5-2 en consola real).
            if 'TMNT port (11/11b)' not in open(spr, encoding='latin1').read():
                print('AVISO: C:\\SGDK\\src\\sprite_eng.c NO tiene el reintento de subida de tiles (sgdk_sprite_upload_retry.patch):')
                print('       con muchos sprites a la vez (Dojo) la cola DMA se llena y puertas/huecos quedan con tiles rotos.')
                print('       Aplicar el patch y correr tools\\mapper\\build_sgdk_lib_ssf.bat.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
