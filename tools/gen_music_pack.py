#!/usr/bin/env python3
"""(28/11) Genera el paquete de musica XGM2 multi-pista.

Lee tools/music_pack.txt (nombre|archivo, el orden es el indice de pista) y:
  1. reescribe en res/audio.res el bloque entre  // MUSIC_PACK_BEGIN  y  // MUSIC_PACK_END  con UNA linea
     `XGM2 music_pack "a.vgm" "b.vgm" ...` (rescomp convierte las pistas juntas y comparte las muestras PCM iguales);
  2. escribe res/music_ids.h: music_<nombre> pasa a ser un puntero DENTRO de music_pack (music_pack + indice) y
     playMusicRaw (scenes.c) lo reconoce y hace XGM2_load(music_pack) + XGM2_playTrack(indice).

Uso (desde la raiz del proyecto):  python tools/gen_music_pack.py
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = []
for line in open(os.path.join(ROOT, 'tools', 'music_pack.txt'), encoding='utf-8'):
    line = line.strip()
    if not line or line.startswith('#'):
        continue
    name, f = line.split('|')
    if not os.path.exists(os.path.join(ROOT, 'res', f)):
        sys.exit('FALTA el archivo: res/' + f)
    spec.append((name, f))
names = [n for n, _ in spec]
assert len(set(names)) == len(names), 'nombres repetidos'

# --- audio.res ---
p = os.path.join(ROOT, 'res', 'audio.res')
b = open(p, 'rb').read().decode('utf-8')
i = b.index('// MUSIC_PACK_BEGIN')
j = b.index('// MUSIC_PACK_END')
j = b.index('\n', j) + 1 if '\n' in b[j:] else len(b)
eol = '\r\n' if b[b.index('\n', i) - 1] == '\r' else '\n'
block = ('// MUSIC_PACK_BEGIN (generado por tools/gen_music_pack.py desde tools/music_pack.txt: NO editar a mano)' + eol +
         'XGM2 music_pack ' + ' '.join('"' + f + '"' for _, f in spec) + eol +
         '// MUSIC_PACK_END' + eol)
b = b[:i] + block + b[j:]
open(p, 'wb').write(b.encode('utf-8'))

# --- music_ids.h ---
h = ['// GENERADO por tools/gen_music_pack.py (desde tools/music_pack.txt): NO editar a mano.',
     '// (28/11) Los temas del paquete XGM2 multi-pista `music_pack` (res/audio.res). music_<nombre> es un puntero DENTRO de',
     '// music_pack (music_pack + indice de pista): sirve para playMusicVol / tablas / comparar, y playMusicRaw (scenes.c)',
     '// lo traduce a XGM2_load(music_pack) + XGM2_playTrack(indice). NO se puede pasar a XGM2_play directo.',
     '#ifndef MUSIC_IDS_H', '#define MUSIC_IDS_H', '',
     '#include "audio.h"      // music_pack (lo declara rescomp)', '',
     '#define MUSIC_PACK_COUNT  %d' % len(spec),
     '#define MUSIC_PACK_TRACK(n)  ((const u8*)music_pack + (n))', '']
for k, (n, f) in enumerate(spec):
    h.append('#define %-26s MUSIC_PACK_TRACK(%2d)   /* %s */' % (n, k, f))
h += ['', '#endif', '']
open(os.path.join(ROOT, 'res', 'music_ids.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(h))
print('music_pack: %d pistas' % len(spec))
