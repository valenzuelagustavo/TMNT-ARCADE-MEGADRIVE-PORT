// =============================================================================
// level5_1_far.res - sprites de la autopista que van en la parte FAR de la ROM (14/11)
// =============================================================================
// La zona NEAR (los primeros 3 MB, lo que el codigo lee directo de la ROM) paso de 3 MB por
// 8,7 KB (check_mapper). Estos sprites solo los carga el motor de sprites (SPR_addSprite, FAST),
// no hace falta que esten en NEAR (igual que level7_1_far.res / props_2_1_far.res) y ninguno se
// usa por su paleta (.palette) ni por tilesets sueltos: salen de res/level5_1.res sin tocar el
// arte ni los tamanos. Paleta PAL2 (ver los comentarios de level5_1.res).
// =============================================================================
SPRITE  fw_thr_body   "images/lvl_5_freeway/fw_thr_body.png"   8 9  FAST 0
SPRITE  fw_thr_rocket "images/lvl_5_freeway/fw_thr_rocket.png" 8 4  FAST 0
SPRITE  fw_thr_tire   "images/lvl_5_freeway/fw_thr_tire.png"   8 8  FAST 0
SPRITE  fw_missile "images/lvl_5_freeway/fw_missile.png"  8 4   FAST 0
SPRITE  fw_tire    "images/lvl_5_freeway/fw_tire.png"     8 7   FAST 0
SPRITE  fw_bomb_boom "images/lvl_5_freeway/fw_bomb_boom.png" 8 8 FAST 0
SPRITE  fw_moto_alone "images/lvl_5_freeway/fw_moto_alone-sheet.png" 15 8 FAST 0
// (27/11) las motos de las oleadas de SOLO motos (level5_1.c, bikesStart/bikesWheelie): un sprite de 136x96 con 2 animaciones
// (0 = moto normal, 1 = empinada). Optimizado a pocos sprites de VDP (8: el tope de pantalla es 80), PAL3.
SPRITE  fw_moto_ww "images/lvl_5_freeway/fw_moto_ww.png" 17 12 NONE 0 NONE SPRITE SLOW
SPRITE  fw_tire_pile  "images/lvl_5_freeway/pile_tire.png"           7 10 FAST 0
// (22/11) JEFE MOUSER (Mega Mode, src/mouser_boss.c). Hoja generada por tools/gen_mouser_boss.py desde
// mouser_boss.png (16 colores con la sombra negra con dithering): celdas de 104x104, 6 animaciones
// (0 camina, 1 bola de fuego, 2 boca abierta, 3 golpeado, 4 salto, 5 tirado). Paleta PAL2 (la carga mbSpawn).
SPRITE  mouser_boss  "images/lvl_5_freeway/mouser_boss_sheet.png" 13 13 FAST 0
SPRITE  mouser_fire  "images/lvl_5_freeway/mouser_fire.png"       4 4   FAST 0
// mouser_jump_shadow (23/11): la sombra del salto, la misma elipse con dithering del piso en 4 tamanos (88x8 cada uno;
// se achica con la altura). Generada por tools/gen_mouser_boss.py. Paleta PAL2 (la del jefe).
SPRITE  mouser_jump_shadow "images/lvl_5_freeway/mouser_jump_shadow.png" 11 1 FAST 0
// mouser_boom: la explosion de la muerte, con la paleta del jefe (PAL2)
SPRITE  mouser_boom  "images/lvl_5_freeway/mouser_boom.png"       8 8   FAST 0

// =============================================================================
// level5_1_far.res - los tiles del fondo streameado, en la zona FAR de la ROM (18/11)
// =============================================================================
// La zona NEAR (primeros 3 MB) se paso por el PCM de la intro cantada (check_mapper). Este BIN solo
// lo lee stage_bg.c, una vez al armar el fondo (DMA inmediato) y despues tile por tile por CPU
// (tileCpu): las dos lecturas pasan por FAR_SAFE, asi que puede vivir pasado el 0x300000.
// El mapa (bg_*_map) sigue NEAR en su .res de siempre.
// =============================================================================
BIN     bg_freeway_tiles  "images/lvl_5_freeway/bg_freeway_tiles.bin" 2 2 0 NONE
