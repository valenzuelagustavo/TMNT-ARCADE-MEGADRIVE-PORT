#!/usr/bin/env python3
# =============================================================================
# gen_level6_skate_cols.py  (18/10) -- ruta de las patinetas (Scene 6) en
# formato ancho con DICCIONARIO DE COLUMNAS
# =============================================================================
# Antes iba como IMAGE de rescomp (bg_skate: 797x28 celdas, 44.632 bytes de
# tilemap). La ruta repite mucho: hay 525 columnas distintas, asi que se
# guardan solo esas (28 celdas seguidas cada una) mas un indice por columna:
# ~31 KB. Para ganar lugar en la ROM (ver rom-pasaba-4mb en el proyecto).
#
# Entrada: res/images/lvl_6_skate/bg_skate_p.png (la de gen_level6_skate.py)
# Salida:  skate_tiles.bin, skate_cols.bin, skate_coloff.bin (y skate_map.bin,
#          que NO va a la ROM). La paleta la toma rescomp del mismo png.
#
# (18/12, DEVLOG 467) DOS CAMBIOS para bajar la carga de CPU del nivel (el streaming del fondo era ~24 % del cuadro):
#   1. TILES UNIFICADOS SIN PERDIDA: la ruta usa varios indices de la paleta que la Mega Drive ve del MISMO color (rescomp trunca
#      cada canal con >> 5: 6=10=3, 7=8=15=5, 11=12=1). Se unifican en el indice mas chico antes de armar los tiles:
#      2245 -> 1035 tiles unicos, peor caso en 42 columnas 419 -> 283 y ~1,3 tiles nuevos por columna en vez de 5,2 (cada subida de
#      un tile por CPU cuesta ~2000 ciclos). El PNG fuente NO se toca; en pantalla no cambia ni un pixel. SKATE_EQ=0 lo apaga.
#   2. CACHE ESTATICO (stage_raw.build_cols_static): cada tile tiene un slot FIJO de VRAM (coloreo de grafo: dos tiles que alguna
#      vez estan en pantalla a la vez no comparten slot, ni en la ruta ciclica ni en el empalme con la curva final desde cualquiera
#      de sus puntos de arranque). Asi el runtime (stage_bg.c, SbgRaw.rcols) no cuenta referencias ni suelta columnas: copia la
#      columna ya resuelta y sube solo los tiles que no estan en su slot. Salidas extra: skate_rcols/_up/_upoff/_slot.bin y
#      src/level6_1_skate.h (LVL61_SKATE_SLOTS = .bgSlots del nivel).
# Uso:     python3 tools/gen_level6_skate_cols.py
# =============================================================================
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stage_raw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
D = os.path.join(ROOT, 'res', 'images', 'lvl_6_skate')
# (09/11) bg_skate_road.png = la ruta + la CURVA del final (tools/gen_skate_curve.py): las primeras 797
# columnas son la ruta que se repite; las otras 85 la curva (ver sbgCurveArm en stage_bg.c).
ROAD_COLS = 797            # = LVL61_ROAD_COLS de level6_1.c
CURVE_PHASE, CURVE_PERIOD = 8, 64     # = LVL61_CURVE_PHASE / _PERIOD: sbgCurveArm empalma la curva en las columnas j % 64 == 8

import tempfile
from PIL import Image
src = os.path.join(D, 'bg_skate_road.png')
if os.environ.get('SKATE_EQ', '1') != '0':
    img, m = stage_raw.unify_md_equivalent(Image.open(src))
    print('indices iguales en la Mega Drive que se unifican:', {i: j for i, j in m.items() if i != j})
    tmpdir = tempfile.mkdtemp()
    src = os.path.join(tmpdir, 'bg_skate_road_eq.png')
    img.save(src)
n, nslots = stage_raw.build_cols_static(src, D, 'skate', ROAD_COLS, range(CURVE_PHASE, ROAD_COLS, CURVE_PERIOD))
with open(os.path.join(ROOT, 'src', 'level6_1_skate.h'), 'w') as f:
    f.write('// GENERADO por tools/gen_level6_skate_cols.py -- NO EDITAR A MANO\n')
    f.write('#ifndef _LEVEL6_1_SKATE_H_\n#define _LEVEL6_1_SKATE_H_\n')
    f.write('#define LVL61_SKATE_SLOTS %d     // slots de VRAM del cache estatico (con el slot 0 vacio)\n' % nslots)
    f.write('#endif\n')
