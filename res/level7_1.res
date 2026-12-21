// =============================================================================
// level7_1.res  Scene 7: la fabrica (factory) -- 26/09
// =============================================================================
// Arte del proyecto del companero (Ray Project, res/images/factory/).
//
// bg_factory     2024x224, 16 colores, 1600 tiles unicos: se streamea
//                (stage_bg.c) en BG_B con PAL0. Peor caso en 42 columnas: 358.
//                El indice 0 es un color de verdad (negro): el color de fondo
//                del VDP se fija a PAL0[0].
// bg_factory_fg  Las dos columnas de reticulado que pasan por DELANTE (21
//                tiles): enteras en VRAM, en BG_A con prioridad alta. Misma
//                paleta que el fondo (PAL0).
// La colision (col_factory.bin) la lee tools/gen_level7_1.py y no va a la ROM.
// =============================================================================
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

IMAGE bg_factory    "images/lvl_7_factory/bg_factory.png"    NONE ALL
IMAGE bg_factory_fg "images/lvl_7_factory/bg_factory_fg.png" NONE ALL
// (18/10) Lo de las columnas que cae en la franja del HUD (filas 0..3 de BG_A,
// que no scrollean): frames de 8x32 que stage_level muestra como sprites
// (fgTop). Sale de tools/gen_level7_1_fgtop.py (con src/level7_1_fgtop.h).
SPRITE factory_fg_top "images/lvl_7_factory/factory_fg_top.png" 1 4 FAST 0
// (18/10) INTRO: los Mousers llevandose a Splinter cruzan la pantalla hacia la
// derecha antes de que entren las tortugas. 3 frames de 72x64 (9x8 tiles),
// paleta propia (va en PAL3, que en la fabrica esta libre hasta Granitor).
// Sale de tools/gen_factory_intro.py (desde mousers_splinter.png).
// (17/12) mousers_splinter: movido a level7_1_far.res (NEAR -> FAR, mas lugar en los 3 MB)

// (18/10) SPLINTER ATADO en la pared de la sala de Granitor (0 quieto, 1-3
// forcejea), de tools/gen_factory_splinter.py (desde splinter_tide.png), con
// los colores ya en la paleta de las tortugas (PAL1):
//   splinter_tide_ts  el cuerpo, 4 frames de 5x10 tiles uno abajo del otro,
//                     SIN optimizar (los 50 tiles de cada frame seguidos):
//                     va en BG_A como overlay de stage_level
//   splinter_rope     la soga en la franja del HUD, sprite 1x4 tiles, 4 frames
TILESET splinter_tide_ts "images/lvl_7_factory/splinter_tide_ts.png" NONE NONE
SPRITE splinter_rope "images/lvl_7_factory/splinter_rope.png" 1 4 FAST 0

// (18/10) Actores de la fabrica (tools/gen_factory_fx.py, ver factory_fx.c):
//   factory_capsule   (09/12) la capsula del taladro de la Factory, sacada de las capturas del arcade (tools/gen_factory_capsule.py)
//                     en PAL0 (la del fondo): celdas de 80x80, anim 0 = la subida (14 cuadros, el ultimo es la capsula cerrada),
//                     anim 1 = la capsula sin puerta. factory_capsule_door (5x8, 14 cuadros de la puerta bajando) y
//                     factory_capsule_inner (5x8, el interior oscuro del hueco) completan la capsula (ver factory_fx.c)
//   factory_bee       abejas 32x32 (PAL3, la del blanco): anims 0-2 azul a la
//                     izquierda / de frente / a la derecha, 3-5 naranja (golpe);
//                     3 frames (la helice)
//   factory_bee_shot  sus tiros 16x24: "/" "|" "\"
//   factory_laser     el laser de la pared, tramo 8x32: (09/11) rosa/blanco del arcade en PAL3
//                     (tools/gen_factory_laser.py); el titileo va por codigo
SPRITE factory_capsule       "images/lvl_7_factory/factory_capsule_gen.png"       10 10 NONE 0
SPRITE factory_capsule_door  "images/lvl_7_factory/factory_capsule_door_gen.png"  5 8 NONE 0
SPRITE factory_capsule_inner "images/lvl_7_factory/factory_capsule_inner_gen.png" 5 8 NONE 0
// (27/11) factory_bee -> res/level7_1_far.res (FAR): lo NEAR paso de 3 MB (check_mapper)
SPRITE factory_bee_shot "images/lvl_7_factory/factory_bee_shot_gen.png" 2 3 FAST 0
SPRITE factory_laser    "images/lvl_7_factory/factory_laser_gen.png"    1 4 FAST 0

// (30/10) La VAN de las tortugas estrellada al principio del nivel: el techo (verde) y
// el paragolpes (verde) van como SPRITES encima del fondo (bg_factory no tiene
// verde). tools/gen_van_overlay.py los recorta de "VAN_VERDE FACTORY.png"; usan
// los colores de las tortugas (PAL1). Ver vanInit71 en level7_1.c.
SPRITE van_roof   "images/lvl_7_factory/van_roof_gen.png"   8 4 FAST 0
SPRITE van_bumper "images/lvl_7_factory/van_bumper_gen.png" 8 8 FAST 0

// (03/11) Las DOS cajas de pizza de la pelea con Granitor (cuadros de 40x48: 0 cerrada, 1-2 abriendo, 3 con
// "ENERGY"), con los grises/amarillo de la paleta del fondo (PAL0). tools/gen_factory_pizza.py (desde fw_pizza.png).
// (03/11) Hueco del piso de donde salen los Mousers (tools/gen_factory_hole.py):
// 3 poses (se abre), negro de la paleta del blanco (PAL3).
SPRITE factory_hole "images/lvl_7_factory/factory_hole.png" 3 2 FAST 0
// (12/11) factory_pizza ya no existe: la caja de pizza es una sola, pizza_box (pizza_far.res, PAL1 = la de las tortugas).

// (09/11) Las 3 ventanas ROTAS (tools/gen_factory_window.py): cuadro k = ventana k, 40x64,
// PAL0 (la del fondo). Las rompen los soldiers que saltan por ellas (kind 15 del arcade).
SPRITE factory_window "images/lvl_7_factory/factory_window_gen.png" 5 8 FAST 0
