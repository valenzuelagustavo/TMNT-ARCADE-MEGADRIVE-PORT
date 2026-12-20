// =============================================================================
// level6_1.res  Scene 6: la segunda autopista (skate) -- 26/09
// =============================================================================
// Arte del proyecto del companero (Ray Project, res/images/lvl_6_scene/).
//
// bg_skate      La ruta (bg_freeway2_near.png de Ray, 6376x240, recortado a
//               las 224 filas de abajo). El indice 0 (magenta) es
//               TRANSPARENTE: arriba del guardarrail se ve la capa lejana.
//               1702 tiles unicos (entra en un IMAGE); se streamea en BG_A,
//               PAL0. Peor caso en 42 columnas: 415 tiles.
// bg_skate_far  Cielo con nubes y skyline (bg_l6s_far.png de Ray, 512x256):
//               entero en VRAM, en BG_B con parallax, PAL3.
// =============================================================================
// (18/10) bg_skate ya no es un IMAGE: formato ancho con DICCIONARIO DE
// COLUMNAS (tools/gen_level6_skate_cols.py, desde el mismo bg_skate_p.png).
// 525 columnas unicas de 797: ~31 KB de mapa en vez de 44,6 KB.
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

PALETTE pal_skate     "images/lvl_6_skate/bg_skate_p.png"
// (30/11) skate_tiles se mudo a level6_1_far.res (zona FAR): stage_bg lo lee con FAR_SAFE.
// (18/12, DEVLOG 467) skate_cols ya no va a la ROM: el cache de la ruta es ESTATICO (ver SbgRaw.rcols en stage_bg.h). skate_rcols y skate_up
// (las columnas resueltas y los tiles de cada una) estan en level6_1_far.res; aca, lo chico que stage_bg lee sin FAR_SAFE.
BIN     skate_upoff   "images/lvl_6_skate/skate_upoff.bin"  2 2 0 NONE
BIN     skate_slot    "images/lvl_6_skate/skate_slot.bin"   2 2 0 NONE
BIN     skate_coloff  "images/lvl_6_skate/skate_coloff.bin" 2 2 0 NONE
IMAGE bg_skate_far "images/lvl_6_skate/bg_skate_far_p0.png" NONE ALL

// (12/10) La version en PATINETA (tools/gen_level6_skate.py):
//   bg_skate_p / bg_skate_far_p0  la ruta con 3 celestes en sus indices libres
//                 (9, 13, 14) y el cielo pasado a esa paleta: los dos en PAL0,
//                 PAL3 queda para el helicoptero.
//   sk_cop_body / sk_cop_rotor  el helicoptero (FootSoldier_helicopter.png):
//                 el cuerpo (1 frame) y el rotor (2 frames), PAL3 (su paleta).
//                 Cortados con opt SPRITE: 9 + 5 sprites de hardware.
//   sk_copter_purple  la misma paleta con los rosas en violeta
//   sk_bullet / sk_flame  la bala y la llamita (sacadas del video), PAL3
//   sk_board_turtle / sk_board_foot  las patinetas (la de las tortugas sacada
//                 del video), 64x24, PAL1
//   sk_shadow     la sombra del helicoptero en la ruta, PAL0
// (10/12) El helicoptero AL 90 % (sk_cop_body_90.png / sk_cop_rotor_90.png de Gustavo, tools/gen_cop_90.py): cuerpo 104x112 (antes 112x120) y rotor 2 x 152x72 (antes 2 x 168x80).
SPRITE  sk_cop_body      "images/lvl_6_skate/sk_cop_body.png"     13 14 NONE 0 NONE SPRITE SLOW
SPRITE  sk_cop_rotor     "images/lvl_6_skate/sk_cop_rotor.png"    19 9  NONE 0 NONE SPRITE SLOW
PALETTE sk_copter_purple "images/lvl_6_skate/sk_copter_purple.png"
SPRITE  sk_bullet        "images/lvl_6_skate/sk_bullet.png"       2 2  FAST 0
SPRITE  sk_flame         "images/lvl_6_skate/sk_flame.png"        2 3  FAST 0
// (20/11) sk_missile: el misil de TRAAG (traag_missil_new) en la paleta PAL2 (tools/gen_skate_missile.py):
// 2 frames de 80x16, mira a la DERECHA (se espeja: la punta a la izquierda). Lo sueltan los helicopteros violetas.
SPRITE  sk_missile       "sprites/skate_missile.png"              10 2 FAST 4
// (22/11) Patinetas: hoja de 2 cuadros (128x24, tools/gen_board_flame.py): el cuadro 0 y el 1 solo difieren en la
// llamita de atras (2 tiles). SIN compresion y opt NONE: el layout de tiles es fijo y el juego sube solo los 2 tiles
// que cambian (level6_1.c, boardFlameUpdate). La de los foots va espejada: mira a la derecha como la de las tortugas.
// (19/12) La de las tortugas: 4 filas (una por tortuga, en el orden de charIndex: Leo, Mike, Don, Raph) x 2 cuadros de llama,
// la cubierta con el color de la bandana de cada una (tools/gen_board_colors.py, sobre sk_board_turtle_f.png).
SPRITE  sk_board_turtle  "images/lvl_6_skate/sk_board_turtle_c.png" 8 3  NONE 0 NONE NONE
SPRITE  sk_board_foot    "images/lvl_6_skate/sk_board_foot_f.png"   8 3  NONE 0 NONE NONE
SPRITE  sk_shadow        "images/lvl_6_skate/sk_shadow.png"       6 3  FAST 0

// (09/11) FINAL: la camioneta de las tortugas (tools/gen_skate_van.py, desde TURTLE_VAN.png del garage)
// como los objetos 40 y 41 del arcade: el cuerpo (dibujo abierto, 3 tiras de 80 px = 3 cuadros) y la puerta.
// Paleta propia (PAL3: al final ya no hay helicopteros).
// (08/12) El cuerpo de la camioneta son 3 sprites de UN cuadro (antes sk_van_body: 3 cuadros). SGDK reserva en la VRAM el maximo de
// tiles de todos los cuadros por Sprite (3 x 172); asi cada tira reserva solo los suyos (165 + 163 + 138). tools/gen_skate_van.py.
// (17/12) sk_van_b0: movido a level6_1_far.res (NEAR -> FAR, mas lugar en los 3 MB)
// (17/12) sk_van_b1: movido a level6_1_far.res (NEAR -> FAR, mas lugar en los 3 MB)
// (17/12) sk_van_b2: movido a level6_1_far.res (NEAR -> FAR, mas lugar en los 3 MB)
// (10/12) Sin sk_van_door: la puerta son los 4 cuadros de sk_van_b0/b1 (hojas de 288x136). La camioneta AL 90 % (sk_van_body_90.png / sk_van_door_90.png de Gustavo): 3 tiras de 72x136 (9x17 tiles, antes 80x144) y la puerta de 64x64 (antes 72x64). tools/gen_skate_van.py.
// (20/11) Globo "Hang on, guys!" sobre la camioneta (tools/gen_globos.py), con la paleta de las tortugas (PAL1).
SPRITE  hang_on_guys_bubble "sprites/hang_on_guys_baloon.png" 8 4 FAST 0
