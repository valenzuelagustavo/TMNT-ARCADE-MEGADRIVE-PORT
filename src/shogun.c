#include "shogun.h"
#include "difficulty.h"    // diffBossHp / diffBossTrack
#include "audio.h"         // boss_hit, hit_turtles, boss_scream_rocksteady_vo
#include "sfx_mix.h"       // sfxBoom
#include "boss_flash.h"
#include "stage_level.h"
#include "enemy.h"         // sprVramFits

// ===========================================================================
// SHOGUN -- ver shogun.h (07/11)
// ===========================================================================

static s16 sabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 sclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

static s16 sStep(u8* acc, u16 q) {
    u16 s = (u16)(*acc + q);
    *acc = (u8)(s & 0xFF);
    return (s16)(s >> 8);
}

static s16 sToward(s16 v, s16 to, s16 step) {
    if (v < to) return (to - v < step) ? to : (s16)(v + step);
    if (v > to) return (v - to < step) ? to : (s16)(v - step);
    return v;
}

static Player* shogunNearest(Player** pls, u8 nPl, s16 x) {
    Player* best = pls[0];
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = sabs((s16)(getPlayerHurtCX(pls[k]) - x));
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

static u16 sgPal[16], sgPalBurn[16];

static void shogunLoadPal(void) {
    for (u16 i = 0; i < 16; i++) sgPal[i] = dojo_shogun.palette->data[i];
    bossFlashBurn(sgPal, sgPalBurn);
    PAL_setPalette(PAL3, sgPal, DMA);
}

static void boomsReset(void);   // (07/11) explosiones de la muerte, mas abajo

void shogunInit(Shogun* s) {
    memset(s, 0, sizeof(Shogun));
    boomsReset();
    s->state = SHOGUN_INACTIVE;
    s->dir = -1;
    s->anim = 0xFF;
    s->headState = HEAD_NONE;
    s->hp = diffBossHp(SHOGUN_HP); diffBossTrack(&s->hp);
}

static void sgEnter(Shogun* s, ShogunState st) { s->state = st; s->timer = 0; }

// Pone la animacion (con la variante SIN cabeza si ya se le separo).
static void sgPlay(Shogun* s, u8 a, u8 f) {
    u8 real = (u8)(a + ((s->headless && a != SHOGUN_ANIM_DEATH) ? SHOGUN_ANIM_HEADLESS : 0));
    s->anim = real;
    SPR_setAutoAnimation(s->sprite, FALSE);
    SPR_setAnimAndFrame(s->sprite, real, f);
}

// La hoja sale de rescomp con tiempo 0: la caminata se avanza a mano.
static void sgWalk(Shogun* s) {
    u8 real = (u8)(SHOGUN_ANIM_WALK + (s->headless ? SHOGUN_ANIM_HEADLESS : 0));
    u8 ticks = s->headless ? SHOGUN_WALK_HL_TICKS : SHOGUN_WALK_TICKS;
    if (s->anim != real) {
        s->anim = real;
        s->walkT = 0;
        SPR_setAutoAnimation(s->sprite, FALSE);
        SPR_setAnimAndFrame(s->sprite, real, 0);
    }
    s->walkT++;
    SPR_setFrame(s->sprite, (s16)((s->walkT / ticks) & 3));
}

void shogunSpawn(Shogun* s, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot) {
    shogunLoadPal();
    bossFlashReset(&s->flashLow);
    if (!s->sprite)
        s->sprite = SPR_addSpriteSafe(&dojo_shogun, -160, -160, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    s->hp = diffBossHp(SHOGUN_HP); diffBossTrack(&s->hp);
    s->arenaLeft = arenaLeft;   s->arenaRight = arenaRight;
    s->laneTop = laneTop;       s->laneBot = laneBot;
    // (07/11) Aparece YA ADENTRO, a la derecha, en el medio de la franja (titilando).
    s->xq = (s16)((arenaRight - SHOGUN_ENTER_DX) * 4);
    s->yq = (s16)(((laneTop + laneBot) / 2) * 4);
    s->dir = -1;
    s->headless = FALSE;
    s->headState = HEAD_NONE;
    s->flash = s->invuln = 0;
    s->streak = s->streakT = 0;
    s->atkCd = 0;
    s->fightT = 0;
    s->goneT = 0;
    s->headCd[0] = s->headCd[1] = 0;
    s->anim = 0xFF;
    sgEnter(s, SHOGUN_ENTER);
    if (s->sprite) {
        sgPlay(s, SHOGUN_ANIM_WALK, 0);           // parado
        SPR_setVisibility(s->sprite, HIDDEN);     // arranca invisible: titila al aparecer
    }
}

bool shogunIsDying(const Shogun* s)    { return s->state == SHOGUN_DEATH || s->state == SHOGUN_GONE; }
bool shogunIsFinished(const Shogun* s) { return s->state == SHOGUN_GONE && s->goneT >= SHOGUN_GONE_WAIT; }

static bool shogunCanBeHit(const Shogun* s) {
    return s->sprite && s->state != SHOGUN_INACTIVE && s->state != SHOGUN_ENTER &&
           s->state != SHOGUN_SPLIT && s->state != SHOGUN_DEATH && s->state != SHOGUN_GONE;
}

// ---------------------------------------------------------------------------
// CABEZA
// ---------------------------------------------------------------------------
#define HEAD_CELL_CX   28
#define HEAD_CELL_CY   24
#define HEAD_SH_CX     16
#define HEAD_SH_CY      8
#define BOOM_CELL      28

// ---------------------------------------------------------------------------
// (07/11) EXPLOSIONES EN CADENA de la muerte (como Granitor): SHOGUN_BOOMS
// explosiones de dojo_boom (3 cuadros: chica -> grande), una cada
// SHOGUN_BOOM_GAP frames, repartidas sobre el cuerpo. Cada una toma un sprite
// del pool al empezar y lo suelta al terminar; sin VRAM esa no se ve (suena).
// ---------------------------------------------------------------------------
static const s8 boomOff[SHOGUN_BOOMS][2] = {   // (dx, altura sobre los pies)
    {   0, 54 }, { -22, 78 }, {  20, 30 }, { -16, 26 },
    {  24, 82 }, { -26, 50 }, {   6, 64 },
};
static struct {
    u8      state;           // 0 libre, 1 esperando, 2 explotando
    u16     t;
    s16     x, y;            // centro (mundo)
    Sprite* s;
} booms[SHOGUN_BOOMS];

// Al arrancar el nivel: punteros de una partida anterior ya no valen (clearScene).
static void boomsReset(void) { memset(booms, 0, sizeof(booms)); }

static void boomsRelease(void) {
    for (u16 i = 0; i < SHOGUN_BOOMS; i++) {
        if (booms[i].s) { SPR_releaseSprite(booms[i].s); booms[i].s = NULL; }
        booms[i].state = 0;
    }
}

static void boomsChain(s16 x, s16 y) {
    boomsRelease();
    for (u16 i = 0; i < SHOGUN_BOOMS; i++) {
        booms[i].state = 1;
        booms[i].t = (u16)(i * SHOGUN_BOOM_GAP);       // espera
        booms[i].x = (s16)(x + boomOff[i][0]);
        booms[i].y = (s16)(y - boomOff[i][1]);
    }
}

static void boomsUpdate(s16 camX) {
    u16 live = 0;
    for (u16 i = 0; i < SHOGUN_BOOMS; i++) if (booms[i].s) live++;
    for (u16 i = 0; i < SHOGUN_BOOMS; i++) {
        if (booms[i].state == 1) {
            if (booms[i].t) { booms[i].t--; continue; }
            booms[i].state = 2;
            booms[i].t = 0;
            sfxBoom(12);
            if (live < SHOGUN_BOOM_POOL && sprVramFits(dojo_boom.maxNumTile)) {
                booms[i].s = SPR_addSprite(&dojo_boom, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
                if (booms[i].s) {
                    live++;
                    SPR_setAutoAnimation(booms[i].s, FALSE);
                    SPR_setAnimAndFrame(booms[i].s, 0, 0);
                    SPR_setDepth(booms[i].s, (s16)(SPR_MIN_DEPTH + 1 + i));
                }
            }
        } else if (booms[i].state == 2) {
            booms[i].t++;
            u16 f = booms[i].t / SHOGUN_BOOM_TICKS;
            if (f >= 3) {
                if (booms[i].s) { SPR_releaseSprite(booms[i].s); booms[i].s = NULL; live--; }
                booms[i].state = 0;
                continue;
            }
            if (booms[i].s) {
                if (booms[i].t % SHOGUN_BOOM_TICKS == 0) SPR_setFrame(booms[i].s, (s16)f);
                SPR_setPosition(booms[i].s, (s16)(booms[i].x - camX - BOOM_CELL),
                                (s16)(booms[i].y - BOOM_CELL - stageCamY));
            }
        }
    }
}

static void headFree(Shogun* s) {
    if (s->head)   { SPR_releaseSprite(s->head);   s->head   = NULL; }
    if (s->headSh) { SPR_releaseSprite(s->headSh); s->headSh = NULL; }
}

// La crea pegada al cuello. Sin VRAM no hay cabeza (el cuerpo sigue igual).
static void headStart(Shogun* s, s16 x, s16 lane) {
    headFree(s);
    s->headState = HEAD_NONE;
    u16 need = (u16)(dojo_head.maxNumTile + dojo_head_sh.maxNumTile);
    if (!sprVramFits(need)) return;
    s->headSh = SPR_addSprite(&dojo_head_sh, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    s->head   = SPR_addSprite(&dojo_head,    -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (!s->head || !s->headSh) { headFree(s); return; }
    SPR_setAutoAnimation(s->head, FALSE);
    SPR_setAnimAndFrame(s->head, 2, 0);           // sale volando con el pelo
    s->hx = x;  s->hl = lane;  s->hz = SHOGUN_NECK_Z;
    s->headT = 0;
    s->orbitA = 0;
    s->headState = HEAD_RISE;
}

static s16 approach(s16 v, s16 to, s16 base) {
    s16 d = sabs((s16)(to - v));
    return sToward(v, to, (s16)(base + d / 10));
}

static void headOrbitPoint(const Shogun* s, s16* tx, s16* tl) {
    s16 mid  = (s16)((s->arenaLeft + s->arenaRight) / 2);
    s16 lmid = (s16)((s->laneTop + s->laneBot) / 2);
    s16 rx = (s16)((s->arenaRight - s->arenaLeft) / 2 - SHOGUN_ORBIT_MARGIN);
    s16 ry = (s16)((s->laneBot - s->laneTop) / 2);
    *tx = (s16)(mid  + (s16)(((s32)cosFix16(s->orbitA) * rx) >> FIX16_FRAC_BITS));
    *tl = (s16)(lmid + (s16)(((s32)sinFix16(s->orbitA) * ry) >> FIX16_FRAC_BITS));
}

static void headUpdate(Shogun* s, Player** pls, u8 nPl, s16 bodyX, s16 bodyY) {
    if (s->headState == HEAD_NONE || s->headState == HEAD_DONE || !s->head) return;
    s->headT++;
    for (u8 k = 0; k < 2; k++) if (s->headCd[k]) s->headCd[k]--;

    bool shadow = TRUE;
    switch (s->headState) {
    case HEAD_RISE: {
        // Pegada al cuello al principio; sube a la vez que el cuerpo se queda golpeado.
        u16 t = s->headT;
        s16 z = (s16)(SHOGUN_NECK_Z + (s32)(SHOGUN_HEAD_RISE_Z - SHOGUN_NECK_Z) * t / SHOGUN_SPLIT_T);
        s->hz = z;
        s->hx = bodyX;
        s->hl = bodyY;
        if ((t & 7) == 0) SPR_setFrame(s->head, (s16)((t >> 3) & 1));
        break;
    }
    case HEAD_ORBIT: {
        s->orbitA = (u16)((s->orbitA + SHOGUN_ORBIT_STEP) & 1023);
        s16 tx, tl;
        headOrbitPoint(s, &tx, &tl);
        s->hx = approach(s->hx, tx, SHOGUN_HEAD_HOME);
        s->hl = approach(s->hl, tl, SHOGUN_HEAD_HOME);
        s->hz = approach(s->hz, SHOGUN_ORBIT_Z, 2);
        if (s->headT % SHOGUN_HEAD_BLINK == 0)
            SPR_setFrame(s->head, (s16)((s->headT / SHOGUN_HEAD_BLINK) & 1));
        // Lastima (una vez cada SHOGUN_HEAD_CD por tortuga). Saltando se esquiva.
        for (u8 k = 0; k < nPl; k++) {
            if (s->headCd[k & 1] || !playerCanBeHit(pls[k])) continue;
            if (sabs((s16)(getPlayerHurtCX(pls[k]) - s->hx)) >= SHOGUN_HEAD_HIT_DX) continue;
            if (sabs((s16)(getPlayerY(pls[k]) - s->hl)) >= SHOGUN_HEAD_HIT_DY) continue;
            s->headCd[k & 1] = SHOGUN_HEAD_CD;
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerHitBars(pls[k], s->hx, SHOGUN_HEAD_DMG);
        }
        break;
    }
    case HEAD_DROP:
        // Cae al piso y queda tirada (se va con el cuerpo).
        shadow = FALSE;
        if (s->hz > 12) { s->hz = (s16)(s->hz - 4); if (s->hz < 12) s->hz = 12; }
        break;
    default: break;
    }

    // Nunca debajo del HUD (limite de sprites por linea, ver tora.c).
    s16 z = s->hz;
    s16 zMax = (s16)(s->hl - HEAD_CELL_CY - SHOGUN_HUD_BOTTOM);
    if (z > zMax) z = zMax;
    s16 sx = (s16)(s->hx - s->camX);
    SPR_setPosition(s->head, (s16)(sx - HEAD_CELL_CX), (s16)(s->hl - z - HEAD_CELL_CY - stageCamY));
    SPR_setDepth(s->head, (s16)(-s->hl - 2));
    SPR_setVisibility(s->headSh, shadow ? VISIBLE : HIDDEN);
    if (shadow) {
        SPR_setPosition(s->headSh, (s16)(sx - HEAD_SH_CX), (s16)(s->hl - HEAD_SH_CY - stageCamY));
        SPR_setDepth(s->headSh, (s16)(-s->hl + 1));
    }
}

// ---------------------------------------------------------------------------
// SHOGUN
// ---------------------------------------------------------------------------
static void shogunStartSplit(Shogun* s, s16 x, s16 y) {
    s->headless = TRUE;
    headStart(s, x, y);
    sgEnter(s, SHOGUN_SPLIT);
    sgPlay(s, SHOGUN_ANIM_HURT, 0);
    s->flash = 0;
    XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
    stageShake(10);
}

static void shogunKill(Shogun* s) {
    s->hp = 0;
    sgEnter(s, SHOGUN_DEATH);
    s->blinks = 0;
    PAL_setPalette(PAL3, sgPal, DMA);
    sgPlay(s, SHOGUN_ANIM_DEATH, 0);
    if ((s->headState == HEAD_RISE || s->headState == HEAD_ORBIT) && s->head) {
        s->headState = HEAD_DROP;
        SPR_setAnimAndFrame(s->head, 3, 0);       // tirada
    }
    // (07/11) Explosiones en cadena sobre el cuerpo (como Granitor).
    boomsChain((s16)(s->xq >> 2), (s16)(s->yq >> 2));
    XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
    // El mismo grito de Tora (Rocksteady), por CH2 para que el golpe de CH3 no lo corte.
    XGM2_playPCMEx(boss_scream_rocksteady_vo, sizeof(boss_scream_rocksteady_vo),
                   SOUND_PCM_CH2, 15, TRUE, FALSE);
}

bool shogunPlayerHits(Shogun* s, Player** pls, u8 nPl, s8* killer) {
    if (!shogunCanBeHit(s) || s->invuln) return FALSE;
    s16 x = (s16)(s->xq >> 2), y = (s16)(s->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        s16 top = isPlayerJumping(pls[k]) ? SHOGUN_BODY_TOP_AIR : SHOGUN_BODY_TOP;
        if (!playerAttackHitsBossBand(pls[k], x, y, SHOGUN_BODY_HALF_W,
                                      (s16)(-top), (s16)(-SHOGUN_BODY_BOT),
                                      SHOGUN_HIT_DY_UP, SHOGUN_HIT_DY_DOWN)) continue;
        s16 dmg = isPlayerSpecialAttack(pls[k]) ? SHOGUN_SPECIAL_DMG
                : (isPlayerJumpKicking(pls[k]) ? SHOGUN_JUMPKICK_DMG : 1);
        XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
        s->hp -= dmg;
        s->flash = 8;
        s->invuln = SHOGUN_HURT_TICKS;
        if (s->hp <= 0) {
            shogunKill(s);
            if (killer) *killer = (s8)k;
            return TRUE;
        }
        // Solo se frena persiguiendo o con la lanza alzada (golpeando no: super armor).
        bool winding = (s->state == SHOGUN_ATTACK && s->timer < SHOGUN_WIND);
        bool stagger = (s->state == SHOGUN_CHASE || winding || s->state == SHOGUN_HURT);
        if (!stagger) return FALSE;
        s->streakT = SHOGUN_STREAK_RESET;
        if (++s->streak > SHOGUN_STREAK_MAX) {      // anti-trabado: absorbe y...
            s->streak = 0;
            s->flash = 0;
            s->dir = (getPlayerHurtCX(pls[k]) >= x) ? 1 : -1;
            if (random() & 1) {                      // ...contraataca
                sgEnter(s, SHOGUN_ATTACK);
                sgPlay(s, SHOGUN_ANIM_ATTACK, 0);
                s->timer = SHOGUN_WIND - 8;          // aviso corto
            } else {                                 // ...o retrocede (07/11)
                s->anim = 0xFF;
                sgEnter(s, SHOGUN_CHASE);
                s->backT = SHOGUN_BACK_T;
                s->atkCd = 0;
            }
            return FALSE;
        }
        sgEnter(s, SHOGUN_HURT);
        sgPlay(s, SHOGUN_ANIM_HURT, 0);
        return FALSE;
    }
    return FALSE;
}

static void shogunRender(Shogun* s) {
    s16 x = (s16)(s->xq >> 2), y = (s16)(s->yq >> 2);
    // El centro de las piernas esta en x 30 de la celda: al espejar queda en 128-30.
    s16 ox = (s->dir < 0) ? (s16)(SHOGUN_FRAME_W - SHOGUN_CX) : (s16)SHOGUN_CX;
    SPR_setHFlip(s->sprite, s->dir < 0);
    SPR_setPosition(s->sprite, (s16)(x - s->camX - ox), (s16)(y - SHOGUN_FRAME_H - stageCamY));
    SPR_setDepth(s->sprite, (s16)(-y));
}

void shogunUpdate(Shogun* s, Player** pls, u8 nPl, s16 camX) {
    if (s->state == SHOGUN_INACTIVE) return;
    if (s->state == SHOGUN_GONE) { s->goneT++; return; }
    if (!s->sprite) return;
    s->camX = camX;
    s16 x = (s16)(s->xq >> 2), y = (s16)(s->yq >> 2);
    Player* tgt = shogunNearest(pls, nPl, x);
    s16 px = getPlayerHurtCX(tgt);
    s16 py = getPlayerY(tgt);
    s16 dX = (s16)(px - x), dY = (s16)(py - y);
    bool gameOn = !isPlayerGameOver(tgt);

    s->timer++;
    if (s->flash)   s->flash--;
    if (s->invuln)  s->invuln--;
    if (s->atkCd)   s->atkCd--;
    if (s->streakT && --s->streakT == 0) s->streak = 0;
    // El reloj de la cabeza solo corre peleando (no entrando, no separandose).
    if (!s->headless && (s->state == SHOGUN_CHASE || s->state == SHOGUN_ATTACK || s->state == SHOGUN_HURT))
        s->fightT++;

    switch (s->state) {

    case SHOGUN_ENTER:
        // (07/11) Aparece titilando, quieto, mirando a la tortuga mas cercana.
        s->dir = (dX >= 0) ? 1 : -1;
        if (s->timer >= SHOGUN_APPEAR_T) {
            s->anim = 0xFF;
            sgEnter(s, SHOGUN_CHASE);
        }
        break;

    case SHOGUN_CHASE: {
        sgWalk(s);
        s->dir = (dX >= 0) ? 1 : -1;
        if (s->backT) {
            // (07/11) Retrocede mirando a la tortuga (anti-trabado).
            s->backT--;
            s->xq -= (s16)(s->dir * SHOGUN_BACK_PX * 4);
            break;
        }
        if (!gameOn) break;
        // Se le separa la cabeza (por tiempo).
        if (!s->headless && s->fightT >= SHOGUN_HEAD_T) {
            shogunStartSplit(s, x, y);
            break;
        }
        if (s->atkCd == 0 && sabs(dX) <= SHOGUN_ATK_DX && sabs(dY) <= SHOGUN_ALIGN_DY) {
            sgEnter(s, SHOGUN_ATTACK);
            sgPlay(s, SHOGUN_ANIM_ATTACK, 0);
            break;
        }
        u16 wq = s->headless ? SHOGUN_WALK_HL_Q : SHOGUN_WALK_Q;
        s16 sx = sStep(&s->accX, wq);
        s16 sy = sStep(&s->accY, SHOGUN_LANE_Q);
        if (sabs(dX) > SHOGUN_MIN_DIST) s->xq += (dX >= 0) ? sx * 4 : -sx * 4;
        s->yq = (s16)(sToward(y, py, sy) * 4);
        break;
    }

    case SHOGUN_ATTACK:
        if (s->timer == SHOGUN_WIND) SPR_setFrame(s->sprite, 1);
        if (s->timer >= SHOGUN_WIND && s->timer < SHOGUN_WIND + SHOGUN_HIT_T) {
            s16 hx = (s16)(x + s->dir * SHOGUN_HIT_DX);
            for (u8 k = 0; k < nPl; k++) {
                if (!playerCanBeHit(pls[k])) continue;
                if (sabs((s16)(getPlayerHurtCX(pls[k]) - hx)) >= SHOGUN_HIT_W) continue;
                s16 ky = (s16)(getPlayerY(pls[k]) - y);
                if (ky < -SHOGUN_HIT_DY_UP || ky > SHOGUN_HIT_DY_DOWN) continue;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitBarsKnockdown(pls[k], x, SHOGUN_SPEAR_DMG);
            }
        }
        if (s->timer >= SHOGUN_ATK_T) {
            s->atkCd = s->headless ? SHOGUN_CD_HL : SHOGUN_CD;
            s->anim = 0xFF;
            sgEnter(s, SHOGUN_CHASE);
        }
        break;

    case SHOGUN_HURT:
        if (s->timer >= SHOGUN_HURT_TICKS) { s->anim = 0xFF; sgEnter(s, SHOGUN_CHASE); }
        break;

    case SHOGUN_SPLIT:
        // El cuerpo se queda "golpeado" mientras la cabeza sale. Quieto.
        if (s->timer >= SHOGUN_SPLIT_T) {
            if (s->headState == HEAD_RISE) {
                s->headState = HEAD_ORBIT;
                s->headT = 0;
                SPR_setAnimAndFrame(s->head, 0, 0);
            }
            s->atkCd = SHOGUN_CD_HL;
            s->anim = 0xFF;
            sgEnter(s, SHOGUN_CHASE);
        }
        break;

    case SHOGUN_DEATH:
        s->flash = 0;
        if (s->timer < 3 * SHOGUN_DEATH_STEP) {
            SPR_setFrame(s->sprite, (s16)(s->timer / SHOGUN_DEATH_STEP));
        } else if (((s->timer - 3 * SHOGUN_DEATH_STEP) & 7) == 0) {
            if (++s->blinks > SHOGUN_DEATH_BLINK * 2) {
                SPR_releaseSprite(s->sprite);
                s->sprite = NULL;
                headFree(s);
                boomsRelease();
                s->headState = HEAD_DONE;
                s->state = SHOGUN_GONE;
                s->goneT = 0;
                return;
            }
            bool vis = (s->blinks & 1) ? FALSE : TRUE;
            SPR_setVisibility(s->sprite, vis ? VISIBLE : HIDDEN);
            if (s->head)   SPR_setVisibility(s->head,   vis ? VISIBLE : HIDDEN);
            if (s->headSh) SPR_setVisibility(s->headSh, HIDDEN);
        }
        boomsUpdate(camX);
        break;

    default:
        break;
    }

    if (s->state != SHOGUN_DEATH && bossFlashStep(&s->flashLow, s->hp, diffBossHp(SHOGUN_HP)))
        PAL_setPalette(PAL3, s->flashLow.on ? sgPalBurn : sgPal, DMA_QUEUE);

    if (s->state != SHOGUN_ENTER) {
        x = sclamp((s16)(s->xq >> 2), s->arenaLeft, s->arenaRight);
        s->xq = (s16)(x * 4);
    }
    x = (s16)(s->xq >> 2);
    y = sclamp((s16)(s->yq >> 2), s->laneTop, s->laneBot);
    s->yq = (s16)(y * 4);

    if (s->state == SHOGUN_ENTER) {
        // Visible una parte del ciclo que crece de 1/8 a 8/8: titila cada vez menos.
        u16 on = (u16)(1 + (u32)s->timer * SHOGUN_APPEAR_STEP / SHOGUN_APPEAR_T);
        SPR_setVisibility(s->sprite, ((s->timer % SHOGUN_APPEAR_STEP) < on) ? VISIBLE : HIDDEN);
    } else if (s->state != SHOGUN_DEATH)
        SPR_setVisibility(s->sprite, (s->flash & 1) ? HIDDEN : VISIBLE);
    shogunRender(s);
    headUpdate(s, pls, nPl, x, y);
}

void shogunRelease(Shogun* s) {
    if (s->sprite) { SPR_releaseSprite(s->sprite); s->sprite = NULL; }
    headFree(s);
    boomsRelease();
    s->headState = HEAD_NONE;
    s->state = SHOGUN_INACTIVE;
}
