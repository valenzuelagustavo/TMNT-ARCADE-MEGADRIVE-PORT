// =============================================================================
// lang_select.c (16/12) -- pantalla de SELECCION DE IDIOMA (edicion FULL, TMNT_MULTILANG)
// =============================================================================
// Va una sola vez por encendido, despues del logo de SEGA (showSegaIntro devuelve SCENE_LANGUAGE la primera
// vez) y antes del logo de KONAMI. ARRIBA / ABAJO mueven el cursor, A / C / START confirman (cualquiera de los
// dos mandos). Usa la fuente arcade CON acentos (title_font_lat, res/lang_multi.res): la N con tilde y la E con
// circunflejo salen de los glifos de src/text.h (N_TIL, E_CIR). OJO: la fuente arcade NO tiene / > * + = < (vacios):
// el cursor es un guion y los textos solo usan letras, digitos y - . : ! ? ' ( ) ,
// Sin SRAM: se pregunta en cada arranque (el idioma elegido vive en gameLang).
// =============================================================================
#include <genesis.h>
#include "scenes.h"
#include "lang.h"
#include "font_default.h"

#if TMNT_MULTILANG
#include "lang_multi.h"     // title_font_lat (rescomp; res/lang_multi.res solo entra en estas ROM)
#include "level1.h"         // title_font_pal

u8 gameLang = LANG_EN;

#define LS_COL_OPT   15     // columna de los nombres de idioma (40 columnas de pantalla)
#define LS_ROW_TITLE 7
#define LS_ROW_OPT   12     // una fila cada dos
#define LS_ROW_HINT  21

// Glifos con acento de la fuente latina (mismos codigos que N_TIL / E_CIR de text.h; no se incluye text.h
// para no depender de L3, que ya elige por gameLang).
#define LS_N_TIL "m"
#define LS_E_CIR "g"

static const char* const lsName[LANG_COUNT] = {
    "ENGLISH",
    "ESPA" LS_N_TIL "OL",
    "PORTUGU" LS_E_CIR "S",
};

static void lsCenter(const char* s, u16 row) {
    u16 n = (u16)strlen(s);
    VDP_drawText(s, (u16)((40 - n) / 2), row);
}

static void lsDrawCursor(u8 sel, bool on) {
    for (u8 i = 0; i < LANG_COUNT; i++)
        VDP_drawText((on && i == sel) ? "-" : " ", LS_COL_OPT - 2, (u16)(LS_ROW_OPT + i * 2));
}

SceneId showLanguageSelect(void) {
    clearScene();

    VDP_setScreenWidth320();
    VDP_loadFont(&title_font_lat, DMA);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);

    lsCenter("LANGUAGE - IDIOMA", LS_ROW_TITLE);
    for (u8 i = 0; i < LANG_COUNT; i++)
        VDP_drawText(lsName[i], LS_COL_OPT, (u16)(LS_ROW_OPT + i * 2));
    lsCenter("UP - DOWN - START", LS_ROW_HINT);

    u8 sel = gameLang;
    lsDrawCursor(sel, TRUE);
    PAL_fadeIn(0, 15, title_font_pal.data, 20, FALSE);
    while (PAL_isDoingFade()) SYS_doVBlankProcess();

    // No heredar el START con el que se pudo salir del logo de SEGA: primero hay que soltar todo.
    u16 prev = (u16)(JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2));
    u16 blink = 0;
    while (TRUE) {
        u16 now = (u16)(JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2));
        u16 hit = (u16)(now & ~prev);
        prev = now;
        if (hit & BUTTON_UP)   { sel = (u8)((sel + LANG_COUNT - 1) % LANG_COUNT); blink = 0; }
        if (hit & BUTTON_DOWN) { sel = (u8)((sel + 1) % LANG_COUNT);              blink = 0; }
        if (hit & (BUTTON_A | BUTTON_C | BUTTON_START)) break;
        lsDrawCursor(sel, (bool)(((blink >> 3) & 1) == 0));
        blink++;
        SYS_doVBlankProcess();
    }

    gameLang = sel;
    FONT_DEFAULT_LOAD();
    clearScene();
    return SCENE_KONAMI;
}

#else
SceneId showLanguageSelect(void) { return SCENE_KONAMI; }   // sin selector (LITE / MEGA5 / ROM ES-PT): no deberia llamarse
#endif
