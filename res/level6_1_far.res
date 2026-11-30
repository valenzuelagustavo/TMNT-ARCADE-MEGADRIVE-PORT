// =============================================================================
// level6_1_far.res - los tiles del fondo streameado, en la zona FAR de la ROM (30/11)
// =============================================================================
// La zona NEAR (primeros 3 MB) estaba al limite (check_mapper). Este BIN solo lo lee
// stage_bg.c, una vez al armar el fondo (DMA inmediato) y despues tile por tile por CPU
// (tileCpu): las dos lecturas pasan por FAR_SAFE, asi que puede vivir pasado el 0x300000
// (igual que bg_sewer_tiles, bg_garage_tiles y bg_freeway_tiles desde el 18/11).
// El mapa y el diccionario de columnas siguen NEAR en su .res de siempre.
// =============================================================================
BIN     skate_tiles   "images/lvl_6_skate/skate_tiles.bin"  2 2 0 NONE
