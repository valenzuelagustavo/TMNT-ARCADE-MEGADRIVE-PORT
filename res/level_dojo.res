// =============================================================================
// level_dojo.res  Scene 5-2: THE DOJO (nivel exclusivo de NES) -- 04/11, fondo final 05/11
// =============================================================================
// tools/gen_level_dojo.py lo prepara todo desde
// lvl_dojo/DOJO_FINAL.png (el arte; el reflejo de las 6 ventanas sale de lo
// que es blanco en todas):
//
// pal_dojo / bg_dojo_tiles / bg_dojo_map
//             El FRENTE, 2464x224, en BG_A a la velocidad de la camara. Formato
//             ancho de stage_bg, streameado por columnas con el cache. El vidrio
//             de las 3 ventanas es transparente (indice 0), salvo las franjas del
//             reflejo, que quedan pintadas: dejan ver BG_B. PAL0.
// bg_dojo_bands_tiles / bg_dojo_band0_map / bg_dojo_band1_map
//             La BANDA de BG_B (StageBands en stage_level.h): el skyline de las
//             ventanas (filas de tile 4-12), a 1/2 de la camara, solo en las
//             columnas que muestra cada grupo de ventanas; band1: las filas 0-3
//             del arte (el HUD las tapa en BG_A), a la camara.
// =============================================================================
// NEAR: lectura directa de la ROM (ver tools/mapper/README.md)
NEAR

PALETTE pal_dojo       "images/lvl_dojo/bg_dojo_md.png"
// (27/11) pal_scorpion: la paleta del escorpion (la del artista, 16 colores; la carga dojo_scorpion.c en PAL3 durante la oleada).
// El sprite (dojo_scorpion) esta en level_dojo_far.res.
PALETTE pal_scorpion   "images/lvl_dojo/dojo_scorpion.png"
// (30/11) bg_dojo_tiles se mudo a level_dojo_far.res (zona FAR): stage_bg lo lee con FAR_SAFE.
BIN     bg_dojo_map    "images/lvl_dojo/bg_dojo_map.bin"         2 2 0 NONE
BIN     bg_dojo_bands_tiles "images/lvl_dojo/bg_dojo_bands_tiles.bin" 2 2 0 NONE
BIN     bg_dojo_band0_map   "images/lvl_dojo/bg_dojo_band0_map.bin"   2 2 0 NONE
BIN     bg_dojo_band1_map   "images/lvl_dojo/bg_dojo_band1_map.bin"   2 2 0 NONE

// (05/11) Utileria (tools/gen_dojo_props.py, desde "sprites_bambu e vela.png"), PAL0:
//   dojo_candle  32x64  anim 0: candelabro con la llama (3 cuadros); anim 1: el inclinado
//                       con el apagavelas, sale volando
//   dojo_cane    8x72   UNA caña (tools/gen_dojo_cane.py): cuadro 0 = agujerito, 1..5 = subiendo (a mano). (10/11: reemplaza a dojo_bamboo, las 4 pegadas)
//   dojo_hole    40x24  buraco del piso (tools/gen_dojo_hole.py): 0 = grietas, 1 = rotura, 2 = hueco completo
SPRITE  dojo_candle  "images/lvl_dojo/dojo_candle.png" 4 8 FAST 10
SPRITE  dojo_cane    "images/lvl_dojo/dojo_cane.png"   1 9 FAST 0
SPRITE  dojo_hole    "images/lvl_dojo/dojo_hole.png"   5 3 FAST 0
// (25/11) dojo_exit_hole 104x48 x8 cuadros (tools/gen_dojo_exit_hole.py, desde "BURACO DOJO FINAL.png"): la puerta secreta del piso
// que se abre al derrotar a Shogun (0 = el piso entero, 7 = el hueco negro). Va en el mundo en (2315, 156) (level_dojo.c). PAL0.
// (17/12) dojo_exit_hole: movido a level_dojo_far.res (NEAR -> FAR, mas lugar en los 3 MB)
// (08/11) door_dojo 48x80 x4 cuadros (tools/gen_dojo_door.py, desde door_dojo.png): una de las puertas del fondo
// abriendose (0 = cerrada, calza exacta con la pintada; 3 = el hueco negro). Se va a mano, y al reves para cerrar. PAL0.
SPRITE  door_dojo    "images/lvl_dojo/door_dojo_md.png"    6 10 FAST 0
