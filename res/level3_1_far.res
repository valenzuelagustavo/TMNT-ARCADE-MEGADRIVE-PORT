
// =============================================================================
// level3_1_far.res - los tiles del fondo streameado, en la zona FAR de la ROM (18/11)
// =============================================================================
// La zona NEAR (primeros 3 MB) se paso por el PCM de la intro cantada (check_mapper). Este BIN solo
// lo lee stage_bg.c, una vez al armar el fondo (DMA inmediato) y despues tile por tile por CPU
// (tileCpu): las dos lecturas pasan por FAR_SAFE, asi que puede vivir pasado el 0x300000.
// El mapa (bg_*_map) sigue NEAR en su .res de siempre.
// =============================================================================
BIN     bg_sewer_tiles "images/lvl_3_sewer/bg_sewer_tiles.bin" 2 2 0 NONE
// (30/11) Desde res/level3_1.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
SPRITE  sewer_fg_top   "images/lvl_3_sewer/sewer_fg_top.png"   1 8 FAST 0
// (29/09) Misil que sale del AGUA cuando una tortuga camina por el canal, y
// su explosion. Arte de Traag (traag_missil / traag_explosao) remapeado a la
// paleta de los foot soldiers (PAL2) por tools/gen_sewer_missile.py: en la
// cloaca PAL3 es de Baxter. Misil: 2 frames de 64x32 (mira a la DERECHA).
// Explosion: 7 frames de 32x32 (impacta de derecha a izquierda), a mano.
// (16/10) El MISIL es ahora el de la hoja "Robot Enemies" (tools/
// gen_robot_enemies.py), en la paleta del foot blanco: PAL3 (con Baxter no
// salen misiles). 2 frames de 64x32 con la llama, mira a la DERECHA. La
// explosion sigue siendo la de Traag en PAL2. gen_sewer_missile.py ya no se usa.
SPRITE  sewer_missil   "sprites/sewer_missil.png"   8 4 FAST 4
// (16/10) Salpicon del misil al salir del agua: 5 frames de 64x64, PAL3, a mano.
SPRITE  sewer_mis_splash "sprites/sewer_mis_splash.png" 8 8 FAST 0
SPRITE  sewer_explosao "sprites/sewer_explosao.png" 4 4 FAST 0
// (13/10) Mousers que salen de los huecos de la pared (level3_1.c): la rata
// y la explosion de Baxter pasadas a la paleta del foot blanco (PAL3 durante
// el nivel) por tools/gen_sewer_mouser.py.
// (16/10) sewer_mouser.png es ahora el Mouser AZUL de la hoja "Robot Enemies"
// (tools/gen_robot_enemies.py), ya en la paleta del blanco. Fila 8 nueva: sale
// del hueco caminando (RAT_ANIM_EMERGE). gen_sewer_mouser.py solo hace la
// explosion.
SPRITE  sewer_mouser      "sprites/sewer_mouser.png"      5 5 FAST 5
SPRITE  sewer_mouser_boom "sprites/sewer_mouser_boom.png" 4 4 FAST 0
// (03/11) Mouser prendido del brazo: 3 poses de las capturas del arcade, 48x40
// (tools/gen_sewer_mouser_latch.py). El frame lo fija el mash de la tortuga.
SPRITE  sewer_mouser_latch "sprites/sewer_mouser_latch.png" 6 5 FAST 0
// (13/10) La pared sana sobre los huecos de los Mousers, y como se raja
// (tools/gen_sewer_holes.py): 3 frames cada uno (sana, rajadura chica,
// grande); despues se suelta y queda el hueco del fondo. PAL0.
SPRITE  sewer_hole_0 "images/lvl_3_sewer/sewer_hole_0.png" 6 5 FAST 0
SPRITE  sewer_hole_1 "images/lvl_3_sewer/sewer_hole_1.png" 6 4 FAST 0
SPRITE  sewer_hole_2 "images/lvl_3_sewer/sewer_hole_2.png" 6 4 FAST 0
SPRITE  sewer_hole_3 "images/lvl_3_sewer/sewer_hole_3.png" 6 4 FAST 0
SPRITE  sewer_hole_4 "images/lvl_3_sewer/sewer_hole_4.png" 6 5 FAST 0
// (18/10) Ratas DECORATIVAS de la primera parte (level3_1.c, swRat): corren
// por la base de la pared, sin interaccion. tools/gen_sewer_rat.py pasa
// rat.png (RGBA) a la paleta del fondo (PAL0). Celdas de 32x16: [0] quieta,
// [1] corriendo (3 frames). time 0: los frames van a mano.
SPRITE  sewer_rat "images/lvl_3_sewer/sewer_rat.png" 4 2 FAST 0
// (03/12) El REY RATA del final del nivel (level3_1.c, xr*): 1 cuadro de 80x96 (10x12 tiles; el
// arte es 74x90, tools/gen_sewer_ratking.py lo pasa a ese lienzo con los pies abajo). Paleta
// PROPIA de 15 colores: va en PAL3 (la de Baxter, que ya no esta) y la carga el nivel. time 0.
SPRITE  sewer_ratking "images/lvl_3_sewer/ratking_pad.png" 10 12 FAST 0
// (01/11) El CAIMAN del arcade (level3_1.c, swGator): 2 cuadros de 128x32 (16x4
// tiles): [0] boca abierta, [1] boca cerrada. PAL0 (la del fondo; ocre sobre el
// agua violeta; sin los indices 1 y 14 del ciclo del agua). tools/gen_sewer_gator.py pal0.
// time 0: los cuadros van a mano.
SPRITE  sewer_gator "images/lvl_3_sewer/sewer_gator_pal0.png" 16 4 FAST 0
// (03/11) Los POSTES con pinchos de la trampa (level3_1.c, swPoleUpdate): 1 cuadro de 16x176
// (2x22 tiles). PAL3 (la del foot blanco, la unica con blancos; en PAL0 salian grises azulados).
// Los 6 postes comparten los mismos tiles. tools/gen_sewer_poles.py. time 0.
SPRITE  sewer_pole "images/lvl_3_sewer/sewer_pole_pal3.png" 2 22 FAST 0

// (04/12) Slash, jefe de la cloaca (src/slash_boss.c): la hoja de las 8 filas (la de players/, celdas de 104x104) y su granada (tools/gen_slash_boss.py)
SPRITE  slash_boss "sprites/players/slash_new_13x13.png" 13 13 FAST 0
SPRITE  slash_grenade "images/lvl_3_sewer/slash_grenade.png" 2 2 FAST 0
// (04/12) sombra de Slash en picada: una elipse negra con dithering total, 4 tamanos (PAL3: indice 1 = negro)
// (15/12) Globo de Slash al caer en la plataforma: "You're history, slimeballs!" (96x32, paleta de las tortugas, PAL1; lo arma
// tools/gen_globos_lang.py con la forma de any_prettier). Solo lo carga SPR_addSprite (slash_boss.c): puede ir en FAR.
SPRITE  youre_history_bubble "sprites/youre_history_slimeballs_baloon.png" 12 4 FAST 0
SPRITE  slash_shadow "images/lvl_3_sewer/slash_shadow.png" 8 2 FAST 0
