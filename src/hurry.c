#include "hurry.h"
#include "level1_far.h"     // hurry_sheet (FAR)
#include "enemy.h"           // (09/12) enemyAnyOnScreen

static Sprite* hurrySpr   = NULL;
static u16     hurryTimer = 0;
static s16     hurryLastX = -32768;
static s16     hurryLastY = -32768;

static void hurryHide(void) {
    if (hurrySpr) { SPR_releaseSprite(hurrySpr); hurrySpr = NULL; }
}

void hurryReset(void) {
    hurrySpr   = NULL;          // el SPR_reset del cambio de escena ya lo libero
    hurryTimer = 0;
    hurryLastX = -32768;
    hurryLastY = -32768;
}

void hurryUpdate(s16 camX, s16 camY, bool active) {
    // (09/12) El cartel es para el jugador que se queda quieto SIN enemigos a la vista: con la camara trabada por una
    // oleada (o con cualquier soldier en pantalla) no aparece, y el contador vuelve a 0 (los 6 s empiezan cuando el
    // ultimo enemigo sale de pantalla o muere).
    if (active && enemyAnyOnScreen(camX)) active = FALSE;
    if (!active || camX != hurryLastX || camY != hurryLastY) {
        hurryTimer = 0;
        hurryHide();
    } else if (++hurryTimer >= (u16)((IS_PAL_SYSTEM ? 50 : 60) * HURRY_CAM_STILL_SECS)) {
        hurryTimer = (u16)((IS_PAL_SYSTEM ? 50 : 60) * HURRY_CAM_STILL_SECS);   // sin desbordar
        if (!hurrySpr) {
            hurrySpr = SPR_addSprite(&hurry_sheet, HURRY_X, HURRY_Y,
                                     TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
            if (hurrySpr) SPR_setDepth(hurrySpr, SPR_MIN_DEPTH);
        }
    }
    hurryLastX = camX;
    hurryLastY = camY;
}

void hurryRelease(void) {
    hurryHide();
    hurryTimer = 0;
    hurryLastX = -32768;
    hurryLastY = -32768;
}
