// =============================================================================
// mode_select.res (03/11) -- pantalla de SELECCION DE MODO: MEGA / ARCADE
// =============================================================================
// Las genera tools/gen_mode_select.py (conversion AUTOMATICA de
// images/mode_select/mode_select_src.png; mas adelante se puede reemplazar por
// arte redibujado: mismos nombres y tamanos). Cada parte tiene SU paleta de 16
// colores (PAL0 mega, PAL1 arcade, PAL2 banner) para poder oscurecer la que no
// esta elegida. FAR (sin directiva NEAR), como menus.res: solo las carga
// VDP_drawImageEx. NONE (sin comprimir), por lo mismo que title_menu_bg (ver
// menus.res): no pedirle un bloque grande al heap para descomprimir.
// =============================================================================
IMAGE ms_banner "images/mode_select/ms_banner.png" NONE ALL   // 240x32  (30x4 tiles)
IMAGE ms_mega   "images/mode_select/ms_mega.png"   NONE ALL   // 144x144 (18x18)
IMAGE ms_arcade "images/mode_select/ms_arcade.png" NONE ALL   // 144x144 (18x18)
