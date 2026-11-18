
// =============================================================================
// level3_1_far.res - los tiles del fondo streameado, en la zona FAR de la ROM (18/11)
// =============================================================================
// La zona NEAR (primeros 3 MB) se paso por el PCM de la intro cantada (check_mapper). Este BIN solo
// lo lee stage_bg.c, una vez al armar el fondo (DMA inmediato) y despues tile por tile por CPU
// (tileCpu): las dos lecturas pasan por FAR_SAFE, asi que puede vivir pasado el 0x300000.
// El mapa (bg_*_map) sigue NEAR en su .res de siempre.
// =============================================================================
BIN     bg_sewer_tiles "images/lvl_3_sewer/bg_sewer_tiles.bin" 2 2 0 NONE
