// =============================================================================
// level3_1.res  Scene 3: la cloaca (sewer) -- 26/09, fondo nuevo el 28-29/09
// =============================================================================
// Fuentes: bg_sewer.png y bg_sewer_fg.png (exportadas de Aseprite, 1252x288, las
// dos capas del arcade). tools/gen_level3_1_bg.py las prepara (*_md.png, los
// .bin y la tira de caños de arriba). Ver el encabezado del script.
//
// pal_sewer / bg_sewer_tiles / bg_sewer_map
//             El fondo, filas 0..255 (1248x256 = 156x32 tiles): la camara sube
//             32 px sobre el recorte viejo (camYMin en level3_1.c). 2443 tiles
//             unicos (fondo NUEVO del 09/12, bg_sewer_nuevo.png): NO entra en
//             un IMAGE, va en el formato ancho de stage_bg.c y se streamea por
//             columnas. Peor caso en 42 columnas: 767 (18/12: con los tiles casi iguales unificados, antes 861). PAL0, con el agua
//             animada (indices 14 y 15).
// bg_sewer_fg Los caños que pasan por DELANTE, mismas 256 filas: entran
//             enteros y se dibujan en BG_A con prioridad alta. PAL0, el
//             indice 0 transparente.
// sewer_fg_top Lo de los caños que puede quedar DEBAJO DEL HUD (filas 0..63;
//             el HUD va en el plano WINDOW): 6 frames de 8x64, uno por
//             columna distinta; stage_level carga sus tiles una sola vez y
//             los 9 sprites (src/level3_1_fgtop.h) los comparten.
// =============================================================================
// (23/10, rama mapper) NEAR: todo lo de este archivo va en los primeros
// 3 MB de la ROM (sin bank switch). Lo lee el codigo directo de la ROM
// (fondos streameados, tiles por cuadro, mapas) o lo toca el Z80 (audio).
// Ver tools/mapper/README.md.
NEAR

PALETTE pal_sewer      "images/lvl_3_sewer/bg_sewer_md.png"
// (18/11) bg_sewer_tiles se mudo a su _far.res (zona FAR): stage_bg lo lee con FAR_SAFE.
BIN     bg_sewer_map   "images/lvl_3_sewer/bg_sewer_map.bin"   2 2 0 NONE
IMAGE   bg_sewer_fg    "images/lvl_3_sewer/bg_sewer_fg_md.png" NONE ALL
// (30/11) Mudados a level3_1_far.res (zona FAR): sewer_fg_top, sewer_missil, sewer_mis_splash, sewer_explosao, sewer_mouser, sewer_mouser_boom, sewer_mouser_latch, sewer_hole_0, sewer_hole_1, sewer_hole_2, sewer_hole_3, sewer_rat, sewer_gator, sewer_pole.







// (03/11) La caja de PIZZA de despues de los postes: 4 cuadros de 40x48 (cerrada, abriendo, abierta,
// con "ENERGY"), PAL3. tools/gen_sewer_pizza.py (parte de fw_pizza.png del 5-1).
// (12/11) sewer_pizza ya no existe: la caja de pizza es una sola, pizza_box (pizza_far.res, PAL1 = la de las tortugas).
