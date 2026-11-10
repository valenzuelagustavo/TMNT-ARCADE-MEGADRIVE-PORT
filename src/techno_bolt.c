// ===========================================================================
// techno_bolt.c - el RAYO del pod de la pared del TECHNODROME (10/11)
// Ver techno_bolt.h.
// ===========================================================================
#include <genesis.h>
#include "techno_bolt.h"
#include "level8_1_far.h"   // techno_bolt
#include "audio.h"          // electric_shock_sfx, shock_pain_vo

#define SCREEN_W      320
#define TB_SPR_W       16
#define TB_SPR_H      128    // dos sprites (el de abajo en vflip, empalma justo)
#define TB_INIT_H      16    // la punta, justo arriba del primero (techno_bolt_init)
#define TB_JUMP_OK     14    // saltando mas alto que esto se pasa por arriba del rayo
#define TB_LANE_UP     12    // el rayo tambien llega un poco "arriba" de la lane de arriba
#define TB_DY_FULL     12    // tolerancia de lane (media altura de la caja del arcade)

// Esperas entre rayos (arcade: electric_beam_waits)
static const u8 waits[8] = { 80, 70, 60, 50, 50, 40, 30, 20 };
// Alcance (px de profundidad desde laneT) cada 4 cuadros al prenderse (arcade: 24, 58, 154, 188)
static const u16 reachT[4] = { 24, 58, 154, 188 };

static Sprite* sprA = NULL;
static Sprite* sprB = NULL;
static Sprite* sprI = NULL;     // la punta
static bool    on;
static u16     t;          // cuadros en el estado actual
static u16     waitT;
static u8      hitMask;

static void freeSprites(void) {
    if (sprA) { SPR_releaseSprite(sprA); sprA = NULL; }
    if (sprB) { SPR_releaseSprite(sprB); sprB = NULL; }
    if (sprI) { SPR_releaseSprite(sprI); sprI = NULL; }
}

void tbInit(void) {
    sprA = sprB = sprI = NULL;
    on = FALSE; t = 0; hitMask = 0;
    waitT = 60;
}

void tbRelease(void) {
    freeSprites();
    on = FALSE; t = 0;
}

static s16 iabs(s16 v) { return (s16)(v < 0 ? -v : v); }

void tbUpdate(Player** pls, u8 nPl, s16 camX, s16 camY, s16 laneT, bool run) {
    s16 sx = (s16)(TB_X - TB_SPR_W / 2 - camX);
    // Solo corre mientras el pod se ve (y la fase lo pide)
    if (!run || sx < -TB_SPR_W - 8 || sx > SCREEN_W + 8) {
        if (on) { freeSprites(); on = FALSE; t = 0; waitT = 40; }
        return;
    }

    t++;
    if (!on) {
        if (t >= waitT) {
            on = TRUE; t = 0; hitMask = 0;
            sprA = SPR_addSpriteSafe(&techno_bolt, 0, -256, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            sprB = SPR_addSpriteSafe(&techno_bolt, 0, -256, TILE_ATTR(PAL3, FALSE, TRUE, FALSE));
            if (sprA) { SPR_setAutoAnimation(sprA, FALSE); SPR_setDepth(sprA, -100); }
            if (sprB) { SPR_setAutoAnimation(sprB, FALSE); SPR_setDepth(sprB, -100); }
            sprI = SPR_addSpriteSafe(&techno_bolt_init, 0, -256, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (sprI) { SPR_setAutoAnimation(sprI, FALSE); SPR_setDepth(sprI, -100); }
            XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx),
                           SOUND_PCM_CH3, 8, TRUE, FALSE);
        }
        return;
    }

    if (t >= TB_ON_T) {
        freeSprites();
        on = FALSE; t = 0;
        waitT = waits[random() & 7];
        return;
    }

    // Alcance actual del rayo (crece en los primeros cuadros, como en el arcade)
    u8 ri = (u8)(t >> 2);
    s16 reach = (s16)reachT[ri > 3 ? 3 : ri];
    s16 frame = (s16)((t >> 1) & 1);                  // titila

    if (sprA) {
        SPR_setFrame(sprA, frame);
        SPR_setPosition(sprA, sx, (s16)(TB_TOP_Y - camY));
    }
    if (sprI) {                                       // la punta: mismo cuadro que el rayo
        SPR_setFrame(sprI, frame);
        SPR_setPosition(sprI, sx, (s16)(TB_TOP_Y - TB_INIT_H - camY));
    }
    if (sprB) {
        SPR_setFrame(sprB, frame);
        // Aparece cuando el rayo ya llega mas abajo de lo que cubre el primer sprite
        SPR_setVisibility(sprB, reach >= 154 ? VISIBLE : HIDDEN);
        SPR_setPosition(sprB, sx, (s16)(TB_SPR_H + TB_TOP_Y - camY));
    }
    if (!sprA) return;                                // sin VRAM: sin rayo (ni dano)

    // Descarga: la tortuga sobre el rayo (x del pod, lanes desde laneT hasta 'reach')
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        if (hitMask & bit) continue;
        Player* p = pls[k];
        if (!playerCanBeHitAir(p)) continue;
        if (iabs((s16)(getPlayerHurtCX(p) - TB_X)) > TB_HIT_DX) continue;
        s16 y = getPlayerY(p);
        if (y < laneT - TB_LANE_UP || y > laneT + reach + TB_DY_FULL) continue;
        if (getPlayerJumpZ(p) > TB_JUMP_OK) continue;
        hitMask |= bit;
        playerElectroHit(p, TB_X, TB_DMG);
        XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx),
                       SOUND_PCM_CH3, 15, TRUE, FALSE);
        XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo),
                       SOUND_PCM_CH2, 12, TRUE, FALSE);
    }
}
