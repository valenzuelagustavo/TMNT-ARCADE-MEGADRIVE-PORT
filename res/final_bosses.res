// =============================================================================
// final_bosses.res  Jefes de la sala final (9-1): KRANG y SHREDDER (06/10)
// =============================================================================
// Hojas armadas por tools/gen_final_bosses.py a partir de krang_boss.png y
// shredder_boss.png (frames sueltos -> grilla, anclados por la sombra). Todo
// mira a la DERECHA y se dibuja con PAL2: primero Krang, despues Shredder (se
// cargan al aparecer). Animaciones a mano (los .c fijan cada frame).
// (10/12) KRANG: hoja nueva del artista (krang_boss_art.png, 15 colores, paleta propia). La arma
// tools/gen_krang_art.py (cuerpo, puno y cabeza) y en esa paleta salen tambien el laser y la explosion
// (gen_krang_fx.py), el chispazo (gen_krang_zap.py) y el fueguito (gen_krang_flame.py). gen_final_bosses.py
// ya solo hace a Shredder.
//
//   krang_boss      celdas de 144x144, pies en la fila 144 (ver krang.h)
//   krang_fist      64x24: el puno cohete, punta a la derecha (5 frames)
//   krang_head      32x32: fila 0 la cabeza que escapa (5), fila 1 su sombra
//   krang_laserbolt 32x24: un RAYO de los ojos, uno por angulo (3 frames: plano, 45
//                   grados, empinado), como el arcade: salen 5 en fila. (10/12,
//                   tools/gen_krang_bolt.py; reemplaza a krang_eyebeam, el rayo fijo)
//   krang_zap       40x32: el chispazo contra el piso (3 frames: chispa, circulo chico, circulo grande)
//   krang_boom      64x64: la explosion de Baxter en la paleta de Krang, solo
//                   los cuartos de la izquierda (anim 0 arriba, 1 abajo; 8
//                   frames). (13/10, tools/gen_krang_fx.py)
//   shredder_boss   celdas de 160x96, pies en la fila 96 (ver shredder_boss.h)
//   shredder_beam_a / _b  136x152: las dos mitades del rayo de la espada
//                   (10 frames: crece y queda el tridente). Origen a la
//                   izquierda de la mitad A, en la fila 76.
//   shredder_fx     32x32: fila 0 chispitas, fila 1 llamarada, fila 2 brillo
//   shredder_helmet 16x16 x4: el casco (pieza de armadura) que sale volando, girando
// =============================================================================
SPRITE krang_boss      "sprites/krang_boss_gen.png"      18 18 FAST 0
SPRITE krang_fist      "sprites/krang_fist_gen.png"       8  3 FAST 0
SPRITE krang_head      "sprites/krang_head_gen.png"       4  4 FAST 0
SPRITE krang_laserbolt "sprites/krang_laserbolt_gen.png"  4  3 FAST 0
// (10/12) krang_eyeglow 16x16: el brillo de los ojos al apuntar los lasers, encima del cuadro normal de la fila de
//   los lasers (tools/gen_krang_art.py, que tambien limpia esa fila).
SPRITE krang_eyeglow   "sprites/krang_eyeglow_gen.png"    2  2 FAST 0
SPRITE krang_boom      "sprites/krang_boom_gen.png"       8  8 FAST 0
SPRITE krang_zap       "sprites/krang_zap_gen.png"        5  4 FAST 0
// (18/11) krang_flame 32x32: el fueguito bajo la cabeza que escapa (2 frames,
//   tools/gen_krang_flame.py a partir de krang_flame_src.png).
SPRITE krang_flame     "sprites/krang_flame_gen.png"      4  4 FAST 0
SPRITE shredder_boss   "sprites/shredder_boss_gen.png"   20 12 FAST 0
SPRITE shredder_beam_a "sprites/shredder_beam_a_gen.png" 17 19 FAST 0
SPRITE shredder_beam_b "sprites/shredder_beam_b_gen.png" 17 19 FAST 0
SPRITE shredder_fx     "sprites/shredder_fx_gen.png"      4  4 FAST 0
SPRITE shredder_helmet "sprites/shredder_helmet_gen.png"  2  2 FAST 0
// (23/10) El globo "I'm invincible!" de Krang (el 16 de la hoja de globos del
// arcade, tools/gen_globos.py): 64x32, con la paleta de las tortugas (PAL1).
// Sale cuando Krang cae a la sala y cuando se escapa la cabeza (krang.c).
SPRITE krang_inv_bubble "sprites/im_invincible_baloon.png" 8 4 FAST 0
