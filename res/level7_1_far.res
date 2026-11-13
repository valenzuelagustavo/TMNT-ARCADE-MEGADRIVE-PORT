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
