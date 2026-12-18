// =============================================================================
// lang_select.c (16/12, rehecha el 17/12) -- pantalla de SELECCION DE IDIOMA (edicion FULL, TMNT_MULTILANG)
// =============================================================================
// Va una sola vez por encendido, despues del logo de SEGA (showSegaIntro devuelve SCENE_LANGUAGE la primera
// vez) y antes del logo de KONAMI. ARRIBA / ABAJO mueven la seleccion, A / C / START confirman (cualquiera de los
// dos mandos).
//
// (17/12) Arte de Gustavo ("TELA IDIOMA verde separado.png", cortado por tools/gen_lang_select.py en res/images/lang_select/):
//   - ls_bg  (BG_B): el fondo verde de caparazon.
//   - ls_ui  (BG_A): el titulo LANGUAGE, el cuadro (con las 3 opciones en negro) y el logo TMNT.
//   - ls_opt (3 sprites): cada opcion (bandera + nombre) es un sprite de 14x3 tiles, asi se la puede oscurecer / hacer flashear sola
//     cambiandole la paleta, sin depender de la grilla de 8x8 del plano. La opcion elegida va en PAL1 (color normal) y las otras dos en PAL2
//     (la misma paleta a la mitad de brillo). Al cambiar de opcion la nueva hace un flash corto (PAL1 mas clara a ratos); al confirmar
//     parpadea mas rapido antes de salir.
//   - Sonidos: los de la seleccion de personaje (csCursorSfx / csConfirmSfx de scenes.c): refill_life_sfx al mover, pause_sfx al confirmar.
// Sin SRAM: se pregunta en cada arranque (el idioma elegido vive en gameLang).
// =============================================================================
#include <genesis.h>
#include "scenes.h"
#include "lang.h"
#include "audio.h"
#include "font_default.h"

#if TMNT_MULTILANG
#include "lang_multi.h"     // ls_bg / ls_ui / ls_opt (rescomp; res/lang_multi.res solo entra en estas ROM)

u8 gameLang = LANG_EN;

#define LS_SPR_TILES   160   // area de sprites de esta pantalla: 3 opciones x 42 tiles = 126
#define LS_OPT_X       107   // esquina de cada sprite (tools/gen_lang_select.py las imprime)
#define LS_OPT_Y0       74
#define LS_OPT_STEP     27
#define LS_FLASH_MOVE   14   // cuadros del flash al mover la seleccion
#define LS_FLASH_OK     36   // cuadros del parpadeo al confirmar
#define LS_PAL_NORMAL  PAL1
#define LS_PAL_DIM     PAL2

// Mismos sonidos que la seleccion de personaje (scenes.c, csCursorSfx / csConfirmSfx).
static void lsCursorSfx(void) {
    XGM2_playPCMEx(refill_life_sfx, sizeof(refill_life_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
}
static void lsConfirmSfx(void) {
    XGM2_playPCMEx(pause_sfx, sizeof(pause_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// Variantes de una paleta de 16 colores (cada canal es 0..7 en 3 bits: color MD 0x0BBB0GGG0RRR0 -> componentes en los bits 1-3, 5-7, 9-11).
static u16 lsMix(u16 c, u8 mode) {
    u16 out = 0;
    for (u8 sh = 1; sh <= 9; sh += 4) {
        u16 v = (u16)((c >> sh) & 7);
        if (mode == 0) v = (u16)(v >> 1);                     // oscura: la mitad
        else           v = (u16)(v + ((7 - v + 1) >> 1));     // clara: la mitad del camino al blanco
        out |= (u16)(v << sh);
    }
    return out;
}

static void lsMakePal(const u16* src, u16* dim, u16* light) {
    for (u8 i = 0; i < 16; i++) {
        dim[i]   = lsMix(src[i], 0);
        light[i] = lsMix(src[i], 1);
    }
}

SceneId showLanguageSelect(void) {
    clearScene();

    // Area de sprites chica: el fondo + el cuadro son unos cientos de tiles (ver scenes.c, showCharSelect). Al salir se restaura el 752.
    SPR_end();
    SPR_initEx(LS_SPR_TILES);

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);

    // clearScene dejo las paletas en negro: se arma todo y se revela con un fade.
    u16 tileBase = TILE_USER_INDEX;
    VDP_drawImageEx(BG_B, &ls_bg, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tileBase), 0, 0, FALSE, TRUE);
    tileBase = (u16)(tileBase + ls_bg.tileset->numTile);
    VDP_drawImageEx(BG_A, &ls_ui, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tileBase), 0, 0, FALSE, TRUE);

    // Paletas: PAL0 = fondo y cuadro, PAL1 = opcion elegida (normal / clara), PAL2 = opciones sin elegir (oscura). Las tres imagenes
    // comparten la paleta del PNG fuente (indice por indice).
    u16 palNormal[16], palDim[16], palLight[16];
    memcpy(palNormal, ls_ui.palette->data, 32);
    lsMakePal(palNormal, palDim, palLight);
    u16 fade[48];
    memcpy(&fade[0],  palNormal, 32);
    memcpy(&fade[16], palNormal, 32);
    memcpy(&fade[32], palDim, 32);

    u8 sel = gameLang;
    Sprite* opt[LANG_COUNT];
    for (u8 i = 0; i < LANG_COUNT; i++) {
        opt[i] = SPR_addSprite(&ls_opt, LS_OPT_X, (s16)(LS_OPT_Y0 + i * LS_OPT_STEP),
                               TILE_ATTR(i == sel ? LS_PAL_NORMAL : LS_PAL_DIM, FALSE, FALSE, FALSE));
        if (opt[i]) SPR_setAnim(opt[i], i);
    }
    SPR_update();

    PAL_fadeIn(0, 47, fade, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    // No heredar el START con el que se pudo salir del logo de SEGA: primero hay que soltar todo.
    u16 prev = (u16)(JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2));
    u16 flash = 0;           // cuadros de flash que quedan en la opcion elegida
    u16 flashLen = LS_FLASH_MOVE;
    bool done = FALSE;
    while (TRUE) {
        u16 now = (u16)(JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2));
        u16 hit = (u16)(now & ~prev);
        prev = now;
        if (!done) {
            u8 before = sel;
            if (hit & BUTTON_UP)   sel = (u8)((sel + LANG_COUNT - 1) % LANG_COUNT);
            if (hit & BUTTON_DOWN) sel = (u8)((sel + 1) % LANG_COUNT);
            if (sel != before) {
                lsCursorSfx();
                for (u8 i = 0; i < LANG_COUNT; i++)
                    if (opt[i]) SPR_setPalette(opt[i], i == sel ? LS_PAL_NORMAL : LS_PAL_DIM);
                flash = flashLen = LS_FLASH_MOVE;
            }
            if (hit & (BUTTON_A | BUTTON_C | BUTTON_START)) {
                lsConfirmSfx();
                done = TRUE;
                flash = flashLen = LS_FLASH_OK;
            }
        }
        // Flash: la paleta de la elegida alterna clara / normal cada 2 cuadros (cada 3 al confirmar).
        if (flash) {
            u8 period = done ? 3 : 2;
            bool bright = (bool)((((flashLen - flash) / period) & 1) == 0);
            PAL_setColors(16, bright ? palLight : palNormal, 16, CPU);
            flash--;
            if (!flash) PAL_setColors(16, palNormal, 16, CPU);
        }
        SPR_update();
        SYS_doVBlankProcess();
        if (done && !flash) break;
    }

    gameLang = sel;
    PAL_fadeOutAll(20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    SPR_end();
    SPR_initEx(752);           // presupuesto de sprites del resto del juego
    SPR_update();
    FONT_DEFAULT_LOAD();
    clearScene();
    return SCENE_KONAMI;
}

#else
SceneId showLanguageSelect(void) { return SCENE_KONAMI; }   // sin selector (LITE / MEGA5 / ROM ES-PT): no deberia llamarse
#endif
