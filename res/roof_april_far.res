// =============================================================================
// roof_april_far.res - Cinematica del rescate de April: fondos y sprites (FAR)
// =============================================================================
// (23/10, rama mapper) Separado de roof_april.res para que vaya en la parte FAR
// de la ROM (puede quedar mas alla de los 3 MB, con bank switch): todo esto lo
// cargan las funciones de SGDK (VDP_loadTileSet, VDP_setTileMapEx con DMA
// inmediato, motor de sprites), que pasan por FAR_SAFE. Ver roof_april.res para
// el detalle de las escenas, paletas y compresion.
// =============================================================================
// (10/11) Escenas A y C en dos capas (BG_B atras + BG_A adelante); tools/gen_roof_layers.py
// (10/11) Cuadros de la animacion (humo y fuego) de cada capa de las escenas A y C. Streaming de tiles
// (NO sprite): cada cuadro es una tira de celdas de 8x8 (solo las que cambian entre cuadros, ver
// src/roof_cells.h) apiladas en una imagen de 8 px de ancho, asi el cuadro k es un bloque CONTIGUO en ROM
// (se indexa por k * n * 32 bytes). NONE NONE: el dedup de rescomp rompe el mapeo 1:1. Son FAR sin
// comprimir: el codigo los copia a un buffer de RAM con FAR_SAFE y de ahi los sube con DMA_QUEUE
// (cinematic_fire.c, roofLayerFill). A: 3 cuadros por capa. C: 7 cuadros por capa.
TILESET roof_a_back_anim  "images/roof_april_scene/genesis/roof_a_back_anim.png"  NONE NONE
TILESET roof_a_front_anim "images/roof_april_scene/genesis/roof_a_front_anim.png" NONE NONE
TILESET roof_c_back_anim  "images/roof_april_scene/genesis/roof_c_back_anim.png"  NONE NONE
TILESET roof_c_front_anim "images/roof_april_scene/genesis/roof_c_front_anim.png" NONE NONE
IMAGE  roof_a_back   "images/roof_april_scene/genesis/roof_a_back.png"   NONE
IMAGE  roof_a_front  "images/roof_april_scene/genesis/roof_a_front.png"  NONE
IMAGE  roof_bg_b     "images/roof_april_scene/genesis/roof_bg_b.png"     NONE
IMAGE  roof_c_back   "images/roof_april_scene/genesis/roof_c_back.png"   NONE
IMAGE  roof_c_front  "images/roof_april_scene/genesis/roof_c_front.png"  NONE
SPRITE roof_climb     "images/roof_april_scene/genesis/roof_climb.png"     7 8 FAST 0
SPRITE roof_climb_far "images/roof_april_scene/genesis/roof_climb_far.png" 5 6 FAST 0
SPRITE roof_tiny     "images/roof_april_scene/genesis/roof_tiny.png"     6  8 FAST 0
SPRITE roof_far      "images/roof_april_scene/genesis/roof_far.png"      9 11 FAST 0
SPRITE roof_near     "images/roof_april_scene/genesis/roof_near.png"    14 15 FAST 0
SPRITE roof_splinter "images/roof_april_scene/genesis/roof_splinter.png" 6  8 FAST 0
SPRITE roof_baloon   "images/roof_april_scene/genesis/roof_baloon.png"   8  4 FAST 0
