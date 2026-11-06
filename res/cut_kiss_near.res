// =============================================================================
// cut_kiss_near.res  (05/11) Datos CRUDOS de la cutscene del beso (SCENE_CUT_KISS), NEAR
// =============================================================================
// Los arma tools/gen_cut_kiss.py. El codigo (cut_scenes.c) los lee por puntero y sube los tiles con
// DMA_queueDma, asi que tienen que quedar en los primeros 3 MB de la ROM (ver tools/mapper/README.md).
// Estaban en cutscenes.res (FAR) y quedaban pasados los 3 MB: check_mapper.py fallaba y el .bat
// no dejaba tmnt_megadrive_port_<version>_full.bin. Paletas y globo siguen en cutscenes.res.
// =============================================================================
NEAR

BIN     kiss_tiles "images/lvl_4_garage/kiss/kiss_tiles.bin" 2 2 0 NONE
BIN     kiss_map   "images/lvl_4_garage/kiss/kiss_map.bin"   2 2 0 NONE
BIN     kiss_delta "images/lvl_4_garage/kiss/kiss_delta.bin" 2 2 0 NONE
