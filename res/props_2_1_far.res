// =============================================================================
// props_2_1_far.res - Objetos del nivel 2-1 que van en la parte FAR de la ROM (12/11)
// =============================================================================
// Salieron de props_2_1.res (NEAR): lo NEAR llego a 0x300AF0 (2,7 KB pasado los 3 MB) y
// tools/mapper/check_mapper.py corta el build. Son sprites que solo carga el motor de sprites
// (street_2_1.c: SPR_addSprite), con FAST: pueden ir mas alla de los 3 MB. Ver props_2_1.res para
// el detalle de cada uno.
//   l21_hydrant_spray 10x9   4 frames de rocio (el cuerpo siempre en x=5)
//   l21_hydrant_jet   14x4   la tapa que sale volando con el chorro
//   l21_bill_front    14x8   el cartel "Stunner" colgado en la pared
//   l21_bill_flat     16x4   [0] cayendo, [1] tirado en la vereda
// =============================================================================
SPRITE l21_hydrant_spray "sprites/l21_hydrant_spray.png" 10 9  FAST 0
SPRITE l21_hydrant_jet   "sprites/l21_hydrant_jet.png"   14 4  FAST 0
SPRITE l21_bill_front    "sprites/l21_bill_front.png"    14 8  FAST 0
SPRITE l21_bill_flat     "sprites/l21_bill_flat.png"     16 4  FAST 0
// (30/11) Vidrios que caen al romperse una ventana (src/glass_fall.c, tools/gen_glass_fall.py desde glass_falen.png). PAL0:
// el gris es el indice 14 (el gris claro de lvl21_pal). Solo los carga SPR_addSprite: FAR.
SPRITE l21_glass_fall    "sprites/glass_fall_21.png"     6 6  FAST 0
// (17/12) Desde props_2_1.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). tele de April del 2-1; solo SPR_addSprite (level2_1.c).
SPRITE tv_april "sprites/tv_april.png" 7 6 FAST 30
