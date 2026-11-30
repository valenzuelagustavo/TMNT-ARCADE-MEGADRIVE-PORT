// =============================================================================
// level5_1.res  Scene 5: la autopista (freeway) -- 26/09
// =============================================================================
// Arte del proyecto del companero (Ray Project, res/images/lvl_6_scene/).
//
// bg_freeway  La ruta con los edificios (bg_freeway_near.png de Ray, 2104x256,
//             recortado a las 224 filas de abajo). 15 colores; el indice 0
//             (negro) es TRANSPARENTE: por los huecos se ve la capa lejana.
//             Tiene 2369 tiles unicos: NO entra en un IMAGE (indice de 11
//             bits). tools/gen_level5_1.py arma tiles + mapa en el formato
//             ancho de stage_bg.c; se streamea en BG_A con PAL0. Peor caso en
//             42 columnas: 716 tiles.
// bg_freeway_far  El skyline (bg_l6_far.png de Ray, 512x256 = el ancho del
//             plano): entero en VRAM, en BG_B con parallax. (12/10) Desde
//             bg_freeway_far_p0.png: los mismos tiles con los indices de la
//             paleta de la ruta, en PAL0 (PAL3 queda para los actores).
// =============================================================================
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

PALETTE pal_freeway       "images/lvl_5_freeway/bg_freeway.png"
// (18/11) bg_freeway_tiles se mudo a su _far.res (zona FAR): stage_bg lo lee con FAR_SAFE.
BIN     bg_freeway_map    "images/lvl_5_freeway/bg_freeway_map.bin"   2 2 0 NONE
IMAGE   bg_freeway_far    "images/lvl_5_freeway/bg_freeway_far_p0.png" NONE ALL

// (30/11) Mudados a level5_1_far.res (zona FAR): fw_car_l, fw_car_r, fw_valla.
SPRITE  fw_moto    "images/lvl_5_freeway/fw_moto.png"     15 8  NONE 0
// (14/11) fw_tire_pile -> res/level5_1_far.res (FAR)
