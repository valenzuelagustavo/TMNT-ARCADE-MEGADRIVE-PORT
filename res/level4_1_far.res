// =============================================================================
// level4_1_far.res - Scene 4 (garage): la salida con la capsula del taladro (FAR)
// =============================================================================
// (25/10, rama mapper) Sin NEAR: solo los carga el motor de sprites (pasan por
// FAR_SAFE) y van comprimidos (FAST). Las paletas quedan NEAR (rescomp). Ver
// tools/mapper/README.md.
// =============================================================================
// garage_capsule  tools/gen_drill_capsule.py, desde 17 capturas del arcade
//                 (tools/drill_capsule_src). 104x184, 17 cuadros en una sola
//                 animacion: la capsula sale del piso girando (cuadro 0: solo
//                 la punta del taladro; 16: ya entera). El piso es el borde de
//                 abajo del cuadro y el centro de la capsula, x 52. 8 grises,
//                 su PROPIA paleta (PAL2: los jefes ya no estan). Cuadros a mano.
// cork_bubble     el globo de Leo ("Oh,no.it's that overgrown cork-screw again",
//                 128x32, el de la hoja del arcade: tools/gen_globos.py), PAL1.
SPRITE  garage_capsule "images/lvl_4_garage/garage_capsule.png" 13 23 FAST 0
SPRITE  cork_bubble    "sprites/cork_screw_baloon.png"          16 4  FAST 0
// lets_move_bubble  (30/10) el globo de la tortuga en la camioneta ("Let's move it",
//                 64x32, de la hoja del arcade: tools/gen_globos.py), PAL1. Lo usa
//                 src/garage_van.c con el VO lets_move_vo.
SPRITE  lets_move_bubble "sprites/lets_move_baloon.png"      8 4   FAST 0

// =============================================================================
// level4_1_far.res - los tiles del fondo streameado, en la zona FAR de la ROM (18/11)
// =============================================================================
// La zona NEAR (primeros 3 MB) se paso por el PCM de la intro cantada (check_mapper). Este BIN solo
// lo lee stage_bg.c, una vez al armar el fondo (DMA inmediato) y despues tile por tile por CPU
// (tileCpu): las dos lecturas pasan por FAR_SAFE, asi que puede vivir pasado el 0x300000.
// El mapa (bg_*_map) sigue NEAR en su .res de siempre.
// =============================================================================
BIN     bg_garage_tiles "images/lvl_4_garage/bg_garage_tiles.bin" 2 2 0 NONE

// =============================================================================
// (18/11) garage_boom_big: la explosion GRANDE de Baxter para el barril (tools/gen_garage_boom_big.py)
// =============================================================================
// 8 cuadros x 4 cuartos de 64x64 (fila = cuarto: arriba-izq, arriba-der, abajo-izq, abajo-der), en la
// paleta del fondo (PAL0). La arma level4_1.c con la VRAM libre (FULL / HALF / QUARTER, como Baxter).
// Solo la carga el motor de sprites: comprimida (FAST), puede ir en FAR.
SPRITE  garage_boom_big "images/lvl_4_garage/garage_boom_big.png" 8 8 FAST 0

// =============================================================================
// (19/11) Baxter-MOSCA: jefe del Garage en Mega Mode (tools/gen_baxter_fly.py, src/baxter_fly.c)
// =============================================================================
// Cuerpo: celdas de 112x104 (14x13 tiles), 5 col x 10 filas = una anim por fila (ver baxter_fly_art.h).
// Las manos amarillas van en sprites aparte (horizontal 120x32 y diagonal 104x104) y la bala 16x16.
// Todo comparte UNA paleta (PAL2). Solo las carga el motor de sprites: FAST, pueden ir en FAR.
SPRITE  baxter_fly        "sprites/baxter_fly_gen.png"        14 13 FAST 0
SPRITE  baxter_fly_beam_h "sprites/baxter_fly_beam_h_gen.png" 15 4  FAST 0
SPRITE  baxter_fly_beam_d "sprites/baxter_fly_beam_d_gen.png" 13 13 FAST 0
SPRITE  baxter_fly_bullet "sprites/baxter_fly_bullet_gen.png" 2  2  FAST 0
// (23/11) sombra negra con dithering (5 cuadros de 80x8: tirado, de pie, 3 alturas). Paleta PAL2 (la del cuerpo). tools/gen_baxter_fly.py
SPRITE  baxter_fly_shadow "sprites/baxter_fly_shadow_gen.png" 10 1 FAST 0
// (23/11) globo "That's the final insult!" (96x32, tools/gen_globos.py), PAL1. Lo usa src/baxter_fly.c con baxter_insult_vo.
SPRITE  final_insult_bubble "sprites/final_insult_baloon.png" 12 4 FAST 0

// (21/11) PANTALLA DE CONTROL de Baxter (tools/gen_baxter_control.py): las dos pistolas de los costados (2 cuadros de
// 24x24: normal / disparo; PAL2, la de los foot soldiers) y la mira (2 cuadros de 32x32: apuntando blanca /
// disparo roja; paleta de la imagen, PAL3).
SPRITE  bxc_gun     "sprites/bxc_gun.png"  3 3 FAST 0
SPRITE  bxc_mira    "sprites/bxc_mira.png" 4 4 FAST 0
SPRITE  bxc_orb     "sprites/bxc_orb.png"  4 4 FAST 0
// (30/11) Desde res/level4_1.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
SPRITE  garage_sign20   "images/lvl_4_garage/garage_sign20.png"  6 12 FAST 0
// (14/10) El cartel "20 MPH" arrancado: [0] recibe el golpe, [1] volando
// (tools/gen_garage_sign_fly.py, el cartel parado rotado sobre el pie).
SPRITE  garage_sign20_fly "images/lvl_4_garage/garage_sign20_fly.png" 12 12 FAST 0
SPRITE  garage_oneway   "images/lvl_4_garage/garage_oneway.png"  7 12 FAST 0
SPRITE  garage_barrel   "images/lvl_4_garage/garage_barrel.png"  4 8  FAST 0
SPRITE  garage_car_l    "images/lvl_4_garage/garage_car_l.png"   11 13 FAST 0
SPRITE  garage_car_r    "images/lvl_4_garage/garage_car_r.png"   11 13 FAST 0
// (18/11) garage_boom (la del TNT) ya no se usa: el barril explota con garage_boom_big (level4_1_far.res).
// (12/11) garage_pizza ya no existe: la caja de pizza es una sola, pizza_box (pizza_far.res, PAL1 = la de las tortugas).
SPRITE  april_garage    "sprites/april_gen.png"                  4 10 FAST 12
// (17/12) Desde level4_1.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). overlay de control de Baxter; solo VDP_drawImageEx (level4_1.c).
IMAGE   bxc_overlay "images/lvl_4_garage/baxter_fly_control.png" NONE ALL
