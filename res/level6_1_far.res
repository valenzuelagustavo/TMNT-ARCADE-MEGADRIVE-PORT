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
// (17/12) Desde level6_1.res (zona NEAR -> FAR; mas lugar en los primeros 3 MB). camioneta del skate; solo SPR_addSprite (level6_1.c).
SPRITE  sk_van_b0        "images/lvl_6_skate/sk_van_b0.png"       9 17 FAST 0
SPRITE  sk_van_b1        "images/lvl_6_skate/sk_van_b1.png"       9 17 FAST 0
SPRITE  sk_van_b2        "images/lvl_6_skate/sk_van_b2.png"       9 17 FAST 0
// (18/12) Cache estatico de la ruta (tools/gen_level6_skate_cols.py): columnas resueltas y tiles por columna; stage_bg los lee con FAR_SAFE.
BIN     skate_rcols   "images/lvl_6_skate/skate_rcols.bin"  2 2 0 NONE
BIN     skate_up      "images/lvl_6_skate/skate_up.bin"     2 2 0 NONE
