#!/usr/bin/env python3
# (06/12) Hojas del modo COLOR MODE = COMICS: las cuatro tortugas con los colores del artista en UNA sola paleta.
#
# Entrada (cada tortuga con SU paleta del artista, 16 colores, y su hoja indexada):
# (06/12, noche) Hojas nuevas del artista CON SOMBRA (negro tramado, indice 4 = 010101 que va al negro de la paleta unica):
#   Don : res/sprites/players/orig/comic_artista/don_new_13x13_COMIC_SOMBRA.png   + paleta_jugadores/COMIC_DON.act
#   Raph: res/sprites/players/orig/comic_artista/raph_new_13x13_COMIC_SOMBRA.png  + COMIC_RAPH.act
#   Mike: res/sprites/players/orig/comic_artista/mike_new_13x13_COMIC_SOMBRA.png  + COMIC_MIKE.act
#   Leo : res/sprites/players/orig/comic_artista/leo_new_13x13_COMIC_SOMBRA.png   + COMIC_LEO.act
#   (la hoja de Leo ya viene del artista en el formato del juego: reemplaza a leo_comic_13x13.png de gen_leo_comic_sheet.py,
#   que queda sin uso. OJO: la paleta EMBEBIDA del PNG de Don trae en el indice 8 el 6D9267 (la piel de Leo); la buena es
#   la del .act (92B649), por eso se usa siempre el .act y no la del PNG.)
# Cada una usa los MISMOS indices que las demas con colores distintos (la piel es el 8 en las cuatro, pero verde claro
# en Don, oscuro en Raph, ...). En el juego todas comparten PAL1, asi que no se puede cambiar la paleta por tortuga.
#
# Solucion: los colores DISTINTOS entre las cuatro caben en 15 casillas (PAL1 tiene 16, la 0 es transparente):
#   11 colores comunes (negro, 244924, 4C4D25, 80552A, DBB66D, azul, gris, violeta, blanco, rojo de Raph, naranja de Mike)
#   + las 4 pieles (92B649 Don, 496D24 Raph y sombra de piel de las otras, 6DB649 Mike, 6D9267 Leo).
# Dos colores casi iguales se juntan: 010101 (sombra) con el negro 000000, y el 494924 de Raph con el 4C4D25.
# Cada hoja se REINDEXA (pixel por pixel, por color) a esa paleta unica, asi que las cuatro se ven bien a la vez, tambien
# en 2 jugadores, sin elegir paleta por tortuga. Mismos nombres de salida que antes: res/sprites/players/*_toys_13x13.png
# (los usa chars.res como *_player_toys). La paleta va igual en res/player.c (turtleToysPal): si se cambia aca, cambiarla alla.
import os
import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
P = os.path.join(ROOT, 'res', 'sprites', 'players')

GLOBAL = [0x000000,  # 0 transparente
          0x000000,  # 1 contorno (y la sombra 010101)
          0x244924,  # 2 verde oscuro
          0x4C4D25,  # 3 oliva (y el 494924 de Raph)
          0x6DB649,  # 4 piel de Mike
          0x496D24,  # 5 piel de Raph / sombra de piel de las otras
          0x80552A,  # 6 marron
          0xDBB66D,  # 7 arena, plastron
          0x92B649,  # 8 piel de Don
          0x0049B6,  # 9 azul, Leo
          0x929292,  # 10 gris
          0x490092,  # 11 violeta, Don
          0x6D9267,  # 12 piel de Leo
          0xFFFFFF,  # 13 blanco
          0xDB2424,  # 14 rojo, Raph
          0xFF9200]  # 15 naranja, Mike
ALIAS = {0x010101: 1, 0x494924: 3}
SLOT = {}
for i, c in enumerate(GLOBAL):
    if i > 0:
        SLOT.setdefault(c, i)
SLOT.update(ALIAS)

SRC = {
    'don':  (os.path.join(P, 'orig', 'comic_artista', 'don_new_13x13_COMIC_SOMBRA.png'),  'COMIC_DON.act'),
    'raph': (os.path.join(P, 'orig', 'comic_artista', 'raph_new_13x13_COMIC_SOMBRA.png'), 'COMIC_RAPH.act'),
    'mike': (os.path.join(P, 'orig', 'comic_artista', 'mike_new_13x13_COMIC_SOMBRA.png'), 'COMIC_MIKE.act'),
    'leo':  (os.path.join(P, 'orig', 'comic_artista', 'leo_new_13x13_COMIC_SOMBRA.png'),  'COMIC_LEO.act'),
}

def read_act(path):
    b = open(path, 'rb').read()
    return [(b[i * 3] << 16) | (b[i * 3 + 1] << 8) | b[i * 3 + 2] for i in range(16)]

def main():
    flat = []
    for c in GLOBAL:
        flat += [(c >> 16) & 255, (c >> 8) & 255, c & 255]
    flat += [0] * (768 - len(flat))
    for who, (png, act) in SRC.items():
        S = np.array(Image.open(png))
        pal = read_act(os.path.join(P, 'paleta_jugadores', act))
        lut = np.zeros(256, np.uint8)
        used = {int(v) for v in np.unique(S) if v}
        for i in range(1, 16):
            if i in used:
                lut[i] = SLOT[pal[i]]          # KeyError = un color del artista que no esta en la paleta unica
        D = lut[S]
        D[S == 0] = 0
        out = os.path.join(P, '%s_toys_13x13.png' % who)
        im = Image.fromarray(D, 'P')
        im.putpalette(flat)
        im.save(out, transparency=0)
        moved = {i: int(lut[i]) for i in sorted(used) if lut[i] != i}
        print('%-4s %s | indices que cambian de casilla (de->a): %s' % (who, S.shape, moved))

if __name__ == '__main__':
    main()
