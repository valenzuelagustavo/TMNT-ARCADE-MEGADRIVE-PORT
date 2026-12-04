#include "player_badge.h"
#include "menus.h"      // char_select_badge (rescomp)
#include "enemy.h"      // sprVramFits

// Ver player_badge.h
#define PB_W          30      // el arte ocupa 30x29 de la celda de 32x32
#define PB_H          29
#define PB_GAP         2      // px entre la punta del globo y la cabeza

static Sprite* pbS[MAX_PLAYERS];
static u16     pbT;
static bool    pbArmed = FALSE;

void playerBadgeReset(void) {
    for (u16 k = 0; k < MAX_PLAYERS; k++) pbS[k] = NULL;
    pbT = 0;
    pbArmed = TRUE;
}

static void pbRelease(u8 k) {
    if (pbS[k]) { SPR_releaseSprite(pbS[k]); pbS[k] = NULL; }
}

void playerBadgeUpdate(Player** pls, u8 nPl, s16 camX, s16 camY) {
    if (!pbArmed) return;
    const u16 dur = (u16)((IS_PAL_SYSTEM ? 50 : 60) * PB_SECS);

    if (pbT == 0) {
        // Primer cuadro: parpadeo de la tortuga y alta del globo de cada una.
        for (u8 k = 0; k < nPl && k < MAX_PLAYERS; k++) {
            Player* p = pls[k];
            if (!p->sprite || isPlayerGameOver(p) || p->isSlash) continue;
            p->blinkTimer = (u8)dur;            // lo baja updatePlayer; es solo visual
            if (!sprVramFits(char_select_badge.maxNumTile)) continue;
            pbS[k] = SPR_addSprite(&char_select_badge, -64, -64, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
            if (!pbS[k]) continue;
            SPR_setAutoAnimation(pbS[k], FALSE);
            SPR_setAnimAndFrame(pbS[k], p->cpu ? 4 : k, (u16)(p->charIndex & 3));   // fila = jugador (la 5ta, "CPU", si la maneja la CPU), cuadro = tortuga
            SPR_setDepth(pbS[k], SPR_MIN_DEPTH);                        // por delante de todo
        }
    }

    if (++pbT > dur) {
        for (u8 k = 0; k < MAX_PLAYERS; k++) pbRelease(k);
        pbArmed = FALSE;
        return;
    }

    for (u8 k = 0; k < nPl && k < MAX_PLAYERS; k++) {
        if (!pbS[k]) continue;
        Player* p = pls[k];
        if (!p->sprite || isPlayerGameOver(p)) { pbRelease(k); continue; }
        // Arriba de la cabeza (borde de arriba de la hurtbox), centrado en el cuerpo.
        s16 feetY = (s16)(getPlayerY(p) - playerDrawZ(p) - camY);
        s16 x = (s16)(getPlayerHurtCX(p) - camX - PB_W / 2);
        s16 y = (s16)(feetY + PLAYER_HURT_Y0 - PB_GAP - PB_H);
        if (x < 0) x = 0;
        if (x > 320 - PB_W) x = (s16)(320 - PB_W);
        if (y < 0) y = 0;
        SPR_setPosition(pbS[k], x, y);
    }
}
