// =============================================================================
// level7_1_far.res - Splinter liberado en la fabrica (7-1), parte FAR de la ROM (12/11)
// =============================================================================
// Cuando Granitor cae, Splinter baja atado hasta el piso y se suelta. Sprites generados por
// tools/gen_factory_splinter_free.py (con la paleta de las tortugas, PAL1: en la fabrica PAL0 es el
// fondo, PAL2 los foot soldiers y PAL3 Granitor):
//   splinter_tied  5x10 tiles, 1 cuadro: el cuerpo atado (el mismo dibujo que el overlay de BG_A,
//                  que no se puede mover en vertical); baja mientras se alarga la soga.
//   splinter_free  7x10 tiles, 3 cuadros: parado moviendo los brazos (splinter_free.png).
// FAR: solo los carga el motor de sprites (FAST), no hace falta que esten en los primeros 3 MB.
// =============================================================================
SPRITE splinter_tied "images/lvl_7_factory/splinter_tied_gen.png" 5 10 FAST 0
SPRITE splinter_free "images/lvl_7_factory/splinter_free_gen.png" 7 10 FAST 0
// (27/11) Desde res/level7_1.res (lo NEAR paso de 3 MB): abejas 32x32 de la fabrica (PAL3), solo las carga SPR_addSprite (factory_fx.c).
SPRITE factory_bee      "images/lvl_7_factory/factory_bee_gen.png"      4 4 FAST 0
// (30/11) Globo "We gotta save Splinter" al entrar al nivel (tools/gen_globos_lang.py), paleta de las tortugas (PAL1). Solo lo carga
// SPR_addSprite (level7_1.c): puede ir en FAR.
SPRITE we_got_to_save_splinter_bubble "sprites/we_got_to_save_splinter_baloon.png" 8 4 FAST 0
// (30/11) Vidrios que caen al romperse una ventana (src/glass_fall.c, tools/gen_glass_fall.py). PAL0: el gris es el indice 5
// (el gris claro de bg_factory). Solo los carga SPR_addSprite: FAR.
SPRITE factory_glass_fall "sprites/glass_fall_71.png" 6 6 FAST 0
// (17/12) Desde level7_1.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). intro de Splinter; solo SPR_addSprite (level7_1.c).
SPRITE mousers_splinter "images/lvl_7_factory/mousers_splinter_gen.png" 9 8 FAST 0
