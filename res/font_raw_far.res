// =============================================================================
// font_raw_far.res - la fuente por defecto de SGDK SIN COMPRIMIR (23/11)
// =============================================================================
// font_default (libreria de SGDK) esta comprimida (BEST): VDP_loadFont(&font_default) la descomprime en un
// bloque del heap (MEM_alloc ~3 KB) cada vez que una escena "devuelve la fuente". Un volcado de un
// "ILLEGAL INSTRUCTION" al saltear los creditos con START tenia la pila llena de los tiles de esa fuente
// (solo indices 0 y 15), o sea que el descompresor escribio sobre la pila. Esta copia (mismo PNG, 96 tiles,
// NONE NONE) se sube directo desde la ROM por DMA, sin pedir memoria. Se usa con FONT_DEFAULT_LOAD()
// (src/font_default.h).
TILESET font_default_raw "images/font/font_default_raw.png" NONE NONE
