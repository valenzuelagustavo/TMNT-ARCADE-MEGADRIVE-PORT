// =============================================================================
// level_dojo.res  Scene 5-2: THE DOJO (nivel exclusivo de NES) -- 04/11
// =============================================================================
// tools/gen_level_dojo.py lo prepara todo desde
// lvl_dojo/DOJO_PALETA CORES.png (el arte) y lvl_dojo/dojo_reflejo.png (el
// reflejo de las ventanas):
//
// pal_dojo / bg_dojo_tiles / bg_dojo_map
//             El FRENTE, 1264x224, en BG_A a la velocidad de la camara. Formato
//             ancho de stage_bg, streameado por columnas con el cache. El vidrio
//             de las 3 ventanas es transparente (indice 0), salvo las franjas del
//             reflejo, que quedan pintadas: dejan ver BG_B. PAL0.
// bg_dojo_bands_tiles / bg_dojo_band0_map / bg_dojo_band1_map
//             La BANDA de BG_B (StageBands en stage_level.h): el skyline de las
//             ventanas (filas 5-12), a 1/2 de la camara; band1: las filas 0-3 del
//             arte (el HUD las tapa en BG_A), a la camara.
// =============================================================================
// NEAR: lectura directa de la ROM (ver tools/mapper/README.md)
NEAR

PALETTE pal_dojo       "images/lvl_dojo/bg_dojo_md.png"
BIN     bg_dojo_tiles  "images/lvl_dojo/bg_dojo_tiles.bin"       2 2 0 NONE
BIN     bg_dojo_map    "images/lvl_dojo/bg_dojo_map.bin"         2 2 0 NONE
BIN     bg_dojo_bands_tiles "images/lvl_dojo/bg_dojo_bands_tiles.bin" 2 2 0 NONE
BIN     bg_dojo_band0_map   "images/lvl_dojo/bg_dojo_band0_map.bin"   2 2 0 NONE
BIN     bg_dojo_band1_map   "images/lvl_dojo/bg_dojo_band1_map.bin"   2 2 0 NONE
