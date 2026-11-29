// =============================================================================
// mode_select.res (03/11) -- pantalla de SELECCION DE MODO: MEGA / ARCADE
// =============================================================================
// FAR (sin directiva NEAR), como menus.res: solo las carga VDP_drawImageEx / VDP_loadTileSet.
// NONE (sin comprimir), por lo mismo que title_menu_bg (ver menus.res): no pedirle un bloque
// grande al heap para descomprimir.
// =============================================================================
// (25/11) Arte nuevo: res/images/mode_select/TMNT PAINEL PIXEL_MODELO_15 CORES.png, recortado por
// tools/gen_mode_select2.py (los ms_*.png anteriores y gen_mode_select.py quedan sin usar). Todas las
// piezas comparten la MISMA paleta de 16 entradas; el codigo la carga en lineas distintas (PAL0 fondo y
// banner, PAL1 panel MEGA, PAL2 panel ARCADE) para hacer el flash del elegido sin tocar lo demas.
// (28/11) ms2_bg es una celda de 128x240 (16x30 tiles) generada por tools/gen_mode_select_bg.py a partir de
// "TMNT PAINEL genesis.png" (mismos indices 1/2 de paleta): se repite 4 veces por el plano B (64 columnas) y se
// desplaza en horizontal sin costura. Las demas van en el plano A, en la misma posicion que en la maqueta.
IMAGE ms2_bg     "images/mode_select/ms2_bg_h.png"   NONE ALL   // 128x240 (16x30)  fondo, celda que se repite en x (28/11)
IMAGE ms2_banner "images/mode_select/ms2_banner.png" NONE ALL   // 208x32  (26x4)  en tile (7,2)
IMAGE ms2_mega   "images/mode_select/ms2_mega.png"   NONE ALL   // 136x144 (17x18) en tile (2,7)
IMAGE ms2_arcade "images/mode_select/ms2_arcade.png" NONE ALL   // 136x144 (17x18) en tile (21,7)
