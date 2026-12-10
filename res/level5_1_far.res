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
// (22/11) JEFE MOUSER (Mega Mode, src/mouser_boss.c). (09/12) Ahora es el MOUSER MADRE: hoja generada por
// tools/gen_mother_mouser.py desde mother_mouser.png (la hoja de Gustavo): celdas de 112x112, 7 animaciones
// (0 camina, 1 cupula abierta/mordisco, 2 embestida, 3 agachado, 4 salto, 5 golpeado, 6 muerte). 13 colores + el
// transparente (con la sombra negra con dithering). Paleta PAL2 (la carga mbPaletteLoad).
// Se saco mouser_fire (la bola de fuego). mouser_boom (09/12, tools/gen_mother_mouser.py): la explosion de la autopista con la paleta del jefe (PAL2).
SPRITE  mouser_boss  "images/lvl_5_freeway/mother_mouser_sheet.png" 14 14 FAST 0
// mouser_jump_shadow (23/11): la sombra del salto, la misma elipse con dithering del piso en 4 tamanos (88x8 cada uno;
// se achica con la altura). Generada por tools/gen_mother_mouser.py. Paleta PAL2 (la del jefe).
SPRITE  mouser_jump_shadow "images/lvl_5_freeway/mouser_jump_shadow.png" 11 1 FAST 0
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
// (30/11) Desde res/level5_1.res: solo los carga SPR_addSprite (FAST); ninguno sube sus tiles a mano.
// (12/10) Actores de la autopista (tools/gen_level5_actors.py, desde los rips
// foot_car.png, foot_motocycle.png y foot_with_bomb.png):
//   fw_car_l / fw_car_r  las dos mitades (96x104) del auto lleno de foot
//                        soldiers; anim 0 rojo, 1 amarillo (27/11: arte nuevo,
//                        "carros e motos.png"; el azul sale del rojo con otra
//                        paleta, ver carStart). PAL3 (la paleta de la hoja).
//   fw_moto              la moto (120x64), en la paleta del auto (PAL3)
//   fw_thrower           el morado con el misil / la goma, celdas de 64x104:
//                        anim 0 camina con el misil, 1 lo tira, 2 camina con
//                        la goma, 3 la tira, 4 con las manos vacias. PAL2.
//   fw_missile / fw_tire lo que tiran (PAL2)
//   fw_pizza             la caja de pizza del 2-1 en la paleta de la ruta (PAL0)
SPRITE  fw_car_l   "images/lvl_5_freeway/fw_car_l.png"    12 13 FAST 0
SPRITE  fw_car_r   "images/lvl_5_freeway/fw_car_r.png"    12 13 FAST 0
// (08/11) El del misil / la goma como en el arcade: el CUERPO y el OBJETO son sprites aparte
// (tools/rip_arcade_carrier.py, de la ROM; antes fw_thrower los traia pegados).
//   fw_thr_body   celdas de 64x72 (pies en la fila 64): anim 0 carga (2), 1 apunta, 2 tira
//                 (E0, F0, vacio), 3 camina vacio (8). PAL2.
//   fw_thr_rocket 64x32, 3 cuadros: carga (y 74), carga (y 73), apunta. PAL2.
//   fw_thr_tire   64x64, 1 cuadro. PAL2.
// (14/11) fw_thr_body -> res/level5_1_far.res (FAR)
// (14/11) fw_thr_rocket -> res/level5_1_far.res (FAR)
// (14/11) fw_thr_tire -> res/level5_1_far.res (FAR)
// (14/11) fw_missile -> res/level5_1_far.res (FAR)
// (14/11) fw_tire -> res/level5_1_far.res (FAR)
// (13/10) la explosion de la bomba: los cuartos de la izquierda de la de
// Baxter (anim 0 arriba, 1 abajo; 8 frames de 64x64, PAL2); el codigo pone
// los de la derecha espejados
// (14/11) fw_bomb_boom -> res/level5_1_far.res (FAR)
// (12/11) fw_pizza ya no existe: la caja de pizza es una sola, pizza_box (pizza_far.res, PAL1 = la de las tortugas).
// (23/10) Arte nuevo del artista:
//   fw_moto_alone  la moto SIN el foot soldier (120x64, misma paleta que
//                  fw_moto: PAL3). Cuando le pegan al de la moto, el soldier
//                  muere (la muerte del morado) y la moto sigue sola.
//   fw_valla       la valla con pinchos de la BARRICADA del final (vallas.png
//                  pasada a la paleta de la ruta por tools/gen_freeway_end.py:
//                  PAL0). 96x104.
//   fw_tire_pile   las gomas apiladas detras de las vallas (pile_tire.png,
//                  2 frames de 56x80: 0 tres gomas, 1 dos). Ya viene en el
//                  orden de indices de los foot soldiers: PAL2.
// (14/11) fw_moto_alone -> res/level5_1_far.res (FAR)
SPRITE  fw_valla      "images/lvl_5_freeway/fw_valla_md.png"         12 13 FAST 0
