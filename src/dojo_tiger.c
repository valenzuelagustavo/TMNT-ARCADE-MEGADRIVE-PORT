#include <genesis.h>
#include "build_config.h"
#if TMNT_FULL   // (07/12) LITE no lleva este nivel (tools/gen_lite_res.py): ver DEVLOG 296
#include "dojo_tiger.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "level_dojo.h"        // pal_dojo (rescomp)
#include "level_dojo_far.h"    // dojo_tdoor, dojo_tsil, dojo_tiger, dojo_tshadow, dojo_tflame
#include "level_dojo_bg.h"     // LVLDOJO_WALK_Y_MIN / MAX
#include "stage_level.h"
#include "dojo_props.h"       // dojoPropsCamX (watchdog del tigre)
#include "enemy.h"             // sprVramFits
#include "audio.h"
#include "sfx_mix.h"           // sfxBoom

// ===========================================================================
// PORTA TIGRE -- ver dojo_tiger.h (07/11)
// ===========================================================================
#define CELL_TIGER_W   104
#define CELL_TIGER_H    72
#define CELL_SH_W       80
#define CELL_SH_H        8
#define CELL_FLAME_W    16
#define CELL_FLAME_H    24

static s16 tabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 tclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

// Las puertas (x = borde izquierdo del sprite = borde izquierdo en el arte).
static const s16 doorX[TG_N] = { TG_DOOR0_X, TG_DOOR1_X };

enum { TS_DORMANT, TS_FLASH, TS_CROUCH, TS_LEAP, TS_RUN, TS_POUNCE, TS_OFF, TS_KNOCK, TS_DYING, TS_GONE };
enum { TA_CROUCH = 0, TA_LEAP = 1, TA_RUN = 2 };
static const u8 runSeq[4] = { 0, 1, 2, 1 };

typedef struct {
    u8      st;
    bool    armed;             // (07/11) la oleada lo activo
    u16     t;
    Sprite* door;
    Sprite* sil;
    Sprite* spr;
    Sprite* sh;
    Sprite* fl[3];
    s16     x, lane, z;        // pies (mundo) y altura sobre el piso
    s8      dir;
    s16     hp;
    u8      invuln;
    u8      flash;             // frames que le quedan parpadeando de color
    s16     x0, l0, x1, l1;    // arco
    s16     peak;
    u16     arcT;
    u8      hitMask;
    u8      cd;                // espera para volver a embestir
    u8      anim;              // animacion puesta (0xFF = ninguna)
    u8      look;              // cuadro puesto + 1 (0 = ninguno)
    u8      pal;               // linea de paleta del sprite del tigre
    s8      reSide;            // (20/12) por que borde salio (-1 izquierda, +1 derecha): ahi vuelve a entrar
    u8      streak;            // (20/12) golpes seguidos (TG_COMBO_T)
    u16     lastHit;           // frameCnt del ultimo golpe
    u8      counterK;          // tortuga que lo golpeo por segunda vez + 1: al terminar el retroceso la salta
    u8      counter;           // el salto en curso es el contraataque (intocable, y despues no embiste)
} Tiger;

static Tiger tg[TG_N];
static u16   frameCnt;

// ---------------------------------------------------------------------------
// PARPADEO DE COLOR (paleta PAL3): el tigre es de grises (los de PAL0); al
// recibir un golpe se dibuja con PAL3, que durante el parpadeo alterna una
// version naranja y otra verde. Se guarda y se devuelve lo que tenia PAL3
// (los foot soldiers la cargan al nacer).
// ---------------------------------------------------------------------------
static u16  palSave[16], palOrange[16], palGreen[16];
static bool palOn;
static u8   palPhase;

static void buildFlashPals(void) {
    for (u16 i = 0; i < 16; i++) {
        u16 c = pal_dojo.data[i];
        s16 r = (s16)(c & 0x00E), g = (s16)((c >> 4) & 0xE), b = (s16)((c >> 8) & 0xE);
        if (i != 0 && r == g && g == b && r != 0) {
            // gris -> rampa de naranja / de verde (r = 2..14: la luminosidad)
            s16 l = r;
            s16 oR = (l + 4 > 14) ? 14 : (l + 4);
            s16 oG = (l * 9) / 14;
            s16 oB = (l * 2) / 14;
            s16 gR = (l * 5) / 14;
            s16 gG = (l + 2 > 14) ? 14 : (l + 2);
            s16 gB = (l * 3) / 14;
            palOrange[i] = (u16)((oB & 0xE) << 8 | (oG & 0xE) << 4 | (oR & 0xE));
            palGreen[i]  = (u16)((gB & 0xE) << 8 | (gG & 0xE) << 4 | (gR & 0xE));
        } else {
            palOrange[i] = palGreen[i] = c;
        }
    }
}

static void flashPalUpdate(bool want) {
    if (want && !palOn) {
        PAL_getColors(PAL3 * 16, palSave, 16);
        palOn = TRUE;
        palPhase = 0;
        PAL_setPalette(PAL3, palOrange, DMA_QUEUE);
    } else if (!want && palOn) {
        PAL_setPalette(PAL3, palSave, DMA_QUEUE);
        palOn = FALSE;
    } else if (want) {
        u8 ph = (u8)((frameCnt >> 2) & 1);
        if (ph != palPhase) {
            palPhase = ph;
            PAL_setPalette(PAL3, ph ? palGreen : palOrange, DMA_QUEUE);
        }
    }
}

// ---------------------------------------------------------------------------
static void sprFree(Sprite** s) {
    if (*s) { SPR_releaseSprite(*s); *s = NULL; }
}

static void tigerFreeAll(Tiger* t) {
    sprFree(&t->door);
    sprFree(&t->sil);
    sprFree(&t->spr);
    sprFree(&t->sh);
    for (u8 i = 0; i < 3; i++) sprFree(&t->fl[i]);
}

static Player* nearestPlayer(Player** pls, u8 nPl, s16 x) {
    Player* best = NULL;
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = tabs((s16)(getPlayerHurtCX(pls[k]) - x));
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

static u16 startWait;      // (12/11) cuadros esperando que el tigre pueda arrancar con enemigos vivos invisibles

void dojoTigerInit(void) {
    memset(tg, 0, sizeof(tg));
    for (u8 i = 0; i < TG_N; i++) { tg[i].st = TS_DORMANT; tg[i].anim = 0xFF; }
    frameCnt = 0;
    startWait = 0;
    palOn = FALSE;
    buildFlashPals();
}

// (17/12) Los sprites de cuadro fijo (puerta pintada y silueta) de los tigres dormidos / en el aviso: dojo_props.c les pide
// volver a subir los tiles de a uno (antes se soltaban y recreaban: dojoTigerHeal).
u8 dojoTigerFixedSprites(Sprite** out) {
    u8 n = 0;
    for (u8 i = 0; i < TG_N; i++) {
        if (tg[i].st != TS_DORMANT && tg[i].st != TS_FLASH) continue;
        if (tg[i].door) out[n++] = tg[i].door;
        if (tg[i].sil)  out[n++] = tg[i].sil;
    }
    return n;
}

void dojoTigerRelease(void) {
    for (u8 i = 0; i < TG_N; i++) tigerFreeAll(&tg[i]);
    if (palOn) { PAL_setPalette(PAL3, palSave, DMA); palOn = FALSE; }
}

// ---------------------------------------------------------------------------
static void tigerAnim(Tiger* t, u8 a, u8 f) {
    if (t->anim != a || t->look != f + 1) {
        t->anim = a;
        t->look = (u8)(f + 1);
        SPR_setAutoAnimation(t->spr, FALSE);
        SPR_setAnimAndFrame(t->spr, a, f);
    }
}

static void tigerRender(Tiger* t, s16 camX) {
    if (!t->spr) return;
    // El agazapado mira a la IZQUIERDA en el arte; el salto y la corrida a la derecha.
    bool flip = (t->anim == TA_CROUCH) ? (t->dir > 0) : (t->dir < 0);
    SPR_setHFlip(t->spr, flip);
    SPR_setPosition(t->spr, (s16)(t->x - camX - CELL_TIGER_W / 2),
                    (s16)(t->lane - t->z - CELL_TIGER_H - stageCamY));
    SPR_setDepth(t->spr, (s16)(-t->lane));
    u8 want = (t->flash > 0) ? PAL3 : PAL0;
    if (t->pal != want) { SPR_setPalette(t->spr, want); t->pal = want; }
    if (t->sh) {
        bool air = (t->st == TS_LEAP || t->st == TS_POUNCE);
        SPR_setVisibility(t->sh, air ? VISIBLE : HIDDEN);
        if (air) {
            SPR_setPosition(t->sh, (s16)(t->x - camX - CELL_SH_W / 2),
                            (s16)(t->lane - CELL_SH_H / 2 - stageCamY));
            SPR_setDepth(t->sh, (s16)(-t->lane + 1));
        }
    }
}

// (11/12) El rugido del tigre (tiger_sfx, SFX de Gustavo): al saltar (la salida de la puerta y la embestida) y al morir.
// Salto: CH2 con prioridad 13 (las explosiones, 12, no lo pisan; las voces, 15, si) y, si CH2 esta ocupado, CH3 con 14.
// Muerte: CH3 con 15 (corta el golpe que lo mato; la explosion de sfxBoom va por CH2 y se oye igual).
static void tigerRoar(void) {
    if (!XGM2_playPCMEx(tiger_sfx, sizeof(tiger_sfx), SOUND_PCM_CH2, 13, TRUE, FALSE))
        XGM2_playPCMEx(tiger_sfx, sizeof(tiger_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
}

// (20/12) Otro punto del eje Y para volver a entrar: al menos TG_REENTER_DY del que tenia al salir.
static s16 otherLane(s16 old) {
    bool up   = (s16)(old - LVLDOJO_WALK_Y_MIN) >= TG_REENTER_DY;
    bool down = (s16)(LVLDOJO_WALK_Y_MAX - old) >= TG_REENTER_DY;
    if (up && (!down || (random() & 1))) {
        s16 top = (s16)(old - TG_REENTER_DY);                       // [MIN .. old - DY]
        return (s16)(LVLDOJO_WALK_Y_MIN + (s16)(random() % (u16)(top - LVLDOJO_WALK_Y_MIN + 1)));
    }
    if (down) {
        s16 lo = (s16)(old + TG_REENTER_DY);                        // [old + DY .. MAX]
        return (s16)(lo + (s16)(random() % (u16)(LVLDOJO_WALK_Y_MAX - lo + 1)));
    }
    return tclamp(old, LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
}

// Se va de la camara por el borde 'side' (-1 / +1): se esconde y despues vuelve a entrar por ahi, en otro Y.
static void goOff(Tiger* t, s8 side) {
    t->st = TS_OFF;
    t->t = 0;
    t->reSide = side;
    t->counterK = 0;
    t->streak = 0;
    t->counter = 0;
    if (t->spr) SPR_setVisibility(t->spr, HIDDEN);
    if (t->sh)  SPR_setVisibility(t->sh, HIDDEN);
}

// Arco: ground (x, lane) interpolado, z en parabola.
static void arcStart(Tiger* t, s16 x1, s16 l1, s16 peak, u16 T) {
    tigerRoar();            // (11/12) todo arco del tigre es un salto: el de la puerta (TS_CROUCH -> TS_LEAP) y la embestida (TS_POUNCE)
    t->x0 = t->x;  t->l0 = t->lane;
    t->x1 = x1;    t->l1 = l1;
    t->peak = peak;
    t->arcT = T;
    t->t = 0;
    t->hitMask = 0;
}

static void arcStep(Tiger* t) {
    s32 tt = t->t, T = t->arcT;
    t->x    = (s16)(t->x0 + (s32)(t->x1 - t->x0) * tt / T);
    t->lane = (s16)(t->l0 + (s32)(t->l1 - t->l0) * tt / T);
    t->z    = (s16)((s32)4 * t->peak * tt * (T - tt) / (T * T));
}

// Le pega a las tortugas que toca (en el piso, no saltando).
static void tigerHurtsPlayers(Tiger* t, Player** pls, u8 nPl, u8 dmg) {
    if (t->z >= TG_HIT_Z) return;
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        if ((t->hitMask & bit) || !playerCanBeHit(pls[k])) continue;
        if (tabs((s16)(getPlayerHurtCX(pls[k]) - t->x)) >= TG_HIT_HALF_W) continue;
        if (tabs((s16)(getPlayerY(pls[k]) - t->lane)) > TG_HIT_DY) continue;
        t->hitMask |= bit;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        playerHitBarsKnockdown(pls[k], t->x, dmg);
    }
}

// Las tortugas le pegan. TRUE si recibio un golpe (pasa a TS_KNOCK o TS_DYING).
// (07/11) Cada golpe cuenta 1: aguanta TG_HP golpes.
static bool tigerGetsHit(Tiger* t, Player** pls, u8 nPl) {
    if (t->invuln) return FALSE;
    for (u8 k = 0; k < nPl; k++) {
        if (!playerAttackHitsBossBand(pls[k], t->x, t->lane, TG_BODY_HALF_W,
                                      (s16)(-(t->z + TG_BODY_H)), (s16)(-(t->z + 2)),
                                      TG_HIT_DY, TG_HIT_DY)) continue;
        XGM2_playPCMEx(hit_foot_sfx, sizeof(hit_foot_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
        t->hp -= CHEAT_DMG(1);   // (30/11) codigo de prueba
        t->flash = TG_FLASH_HIT;
        t->t = 0;
        if (t->hp <= 0) {
            t->st = TS_DYING;
            t->flash = 255;
            addPlayerScore(pls[k], TG_SCORE);
            XGM2_playPCMEx(tiger_sfx, sizeof(tiger_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (11/12) rugido al morir
            sfxBoom(12);
        } else {
            // (20/12) Dos golpes seguidos: al terminar de retroceder salta sobre la tortuga que lo golpeo.
            if (t->streak && (u16)(frameCnt - t->lastHit) <= TG_COMBO_T) t->streak++;
            else t->streak = 1;
            t->lastHit = frameCnt;
            if (t->streak >= 2) { t->counterK = (u8)(k + 1); t->streak = 0; }
            else t->counterK = 0;
            // Retrocede (en contra de su direccion) y despues sigue corriendo.
            t->st = TS_KNOCK;
            t->invuln = (TG_INVULN > TG_KNOCK_T) ? TG_INVULN : TG_KNOCK_T;
            tigerAnim(t, TA_RUN, 0);
        }
        return TRUE;
    }
    return FALSE;
}

// (20/12) Contraataque: salta sobre la tortuga que lo golpeo (la sobrevuela y cae del otro lado, intocable en el aire) y
// despues sigue corriendo hasta salir de la camara (sin embestir: cd al maximo). FALSE si ya no hay a quien saltar.
static bool counterStart(Tiger* t, Player** pls, u8 nPl) {
    Player* p = (t->counterK && t->counterK <= nPl) ? pls[t->counterK - 1] : NULL;
    t->counterK = 0;
    if (!p || isPlayerGameOver(p)) return FALSE;
    s16 px = getPlayerHurtCX(p);
    t->dir = (px >= t->x) ? 1 : -1;
    s16 x1 = (s16)(px + t->dir * TG_COUNTER_BEYOND);
    s16 dist = tabs((s16)(x1 - t->x));
    u16 T = (u16)(dist / 4);
    if (T < TG_POUNCE_T) T = TG_POUNCE_T;
    if (T > TG_COUNTER_TMAX) T = TG_COUNTER_TMAX;
    arcStart(t, x1, tclamp(getPlayerY(p), LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX), TG_POUNCE_PEAK, T);
    t->counter = 1;
    t->invuln = (u8)(T + 1);
    t->st = TS_POUNCE;
    tigerAnim(t, TA_LEAP, 0);
    return TRUE;
}

static void dyingFlames(Tiger* t, s16 camX) {
    if (t->t < TG_DEATH_BLINK_AT) return;
    if (!t->fl[0] && t->t == TG_DEATH_BLINK_AT && sprVramFits((u16)(dojo_tflame.maxNumTile * 3))) {
        for (u8 i = 0; i < 3; i++) {
            t->fl[i] = SPR_addSprite(&dojo_tflame, -32, -32, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (t->fl[i]) SPR_setAutoAnimation(t->fl[i], FALSE);
        }
    }
    static const s8 off[3] = { -24, 0, 24 };
    for (u8 i = 0; i < 3; i++) {
        if (!t->fl[i]) continue;
        SPR_setFrame(t->fl[i], (s16)(((t->t >> 2) + i) % 3));
        SPR_setPosition(t->fl[i], (s16)(t->x + off[i] - camX - CELL_FLAME_W / 2),
                        (s16)(t->lane - CELL_FLAME_H - stageCamY + ((i == 1) ? 0 : 4)));
        SPR_setDepth(t->fl[i], (s16)(-t->lane - 2));
    }
}

// Pasa de silueta a tigre agazapado.
static bool startCrouch(Tiger* t, u8 i, Player** pls, u8 nPl) {
    sprFree(&t->sil);
    if (!sprVramFits((u16)(dojo_tiger.maxNumTile + dojo_tshadow.maxNumTile))) return FALSE;
    t->spr = SPR_addSpriteSafe(&dojo_tiger, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (!t->spr) return FALSE;
    t->sh = SPR_addSprite(&dojo_tshadow, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    if (t->sh) SPR_setVisibility(t->sh, HIDDEN);
    t->x = (s16)(doorX[i] + TG_CROUCH_CX);
    t->lane = TG_CROUCH_FEET;
    t->z = 0;
    t->anim = 0xFF;
    t->look = 0;
    t->pal = PAL0;
    t->hp = TG_HP;
    t->streak = 0; t->counterK = 0; t->counter = 0; t->lastHit = 0; t->reSide = 0;
    t->invuln = 0;
    t->flash = 0;
    Player* np = nearestPlayer(pls, nPl, t->x);
    t->dir = (np && getPlayerHurtCX(np) > t->x) ? 1 : -1;
    tigerAnim(t, TA_CROUCH, 0);
    return TRUE;
}

static void tigerUpdate(Tiger* t, u8 i, Player** pls, u8 nPl, s16 camX) {
    s16 dx = doorX[i];
    s16 sx = (s16)(dx - camX);
    t->t++;

    switch (t->st) {

    case TS_DORMANT: {
        bool onScr = (sx > -96 && sx < 320 + 96);
        if (t->armed) {
            // Se activa: se saca la puerta pintada y queda la silueta.
            sprFree(&t->door);
            if (sprVramFits(dojo_tsil.maxNumTile)) {
                t->sil = SPR_addSpriteSafe(&dojo_tsil, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                if (t->sil) {
                    SPR_setAutoAnimation(t->sil, FALSE);
                    SPR_setDepth(t->sil, SPR_MAX_DEPTH);
                }
            }
            t->st = TS_FLASH;
            t->t = 0;
            break;
        }
        if (!onScr) { sprFree(&t->door); break; }
        if (!t->door) {
            if (!sprVramFits(dojo_tdoor.maxNumTile)) break;
            t->door = SPR_addSprite(&dojo_tdoor, -96, -96, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!t->door) break;
            SPR_setAutoAnimation(t->door, FALSE);
            SPR_setDepth(t->door, SPR_MAX_DEPTH);   // detras de todo, delante del fondo
            t->look = 0;
        }
        // (12/11) QUIETA en el cuadro 0 (tigre "fundido"): antes "respiraba" entre el 0 y el 1 (el
        // resaltado) y parecia que ya se estaba activando. El resaltado/parpadeo es solo el aviso
        // (la silueta de TS_FLASH) cuando le toca salir.
        SPR_setPosition(t->door, sx, (s16)(TG_DOOR_Y - stageCamY));
        break;
    }

    case TS_FLASH: {
        if (!t->sil && sprVramFits(dojo_tsil.maxNumTile)) {     // (10/11) reintenta si no entro
            t->sil = SPR_addSpriteSafe(&dojo_tsil, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (t->sil) { SPR_setAutoAnimation(t->sil, FALSE); SPR_setDepth(t->sil, SPR_MAX_DEPTH); t->look = 0; }
        }
        if (t->sil) {
            u8 f = (u8)((t->t / TG_FLASH_STEP) & 1);
            if (t->look != f + 1) { SPR_setFrame(t->sil, f); t->look = (u8)(f + 1); }
            SPR_setPosition(t->sil, (s16)(sx + TG_SIL_DX), (s16)(TG_DOOR_Y + TG_SIL_DY - stageCamY));
        }
        if (t->t >= TG_FLASH_T) {
            if (startCrouch(t, i, pls, nPl)) { t->st = TS_CROUCH; t->t = 0; }
            else if (t->t >= TG_FLASH_T + TG_CROUCH_RETRY) { tigerFreeAll(t); t->st = TS_GONE; }
            // si no, sin VRAM: reintenta el frame siguiente (la silueta ya no se ve)
        }
        break;
    }

    case TS_CROUCH:
        if (t->t >= TG_CROUCH_T) {
            Player* np = nearestPlayer(pls, nPl, t->x);
            s16 lane = np ? getPlayerY(np) : (s16)((LVLDOJO_WALK_Y_MIN + LVLDOJO_WALK_Y_MAX) / 2);
            lane = tclamp(lane, LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
            arcStart(t, (s16)(t->x + t->dir * TG_LEAP_DX), lane, TG_LEAP_PEAK, TG_LEAP_T);
            t->st = TS_LEAP;
            tigerAnim(t, TA_LEAP, 0);
        }
        break;

    case TS_LEAP:
        arcStep(t);
        tigerHurtsPlayers(t, pls, nPl, TG_POUNCE_DMG);
        if (tigerGetsHit(t, pls, nPl)) break;
        if (t->t >= t->arcT) {
            t->x = t->x1; t->lane = t->l1; t->z = 0;
            t->st = TS_RUN;
            t->t = 0;
            t->cd = 40;
            t->hitMask = 0;
            tigerAnim(t, TA_RUN, 0);
        }
        break;

    case TS_RUN: {
        t->x = (s16)(t->x + t->dir * TG_RUN_PX);
        tigerAnim(t, TA_RUN, runSeq[(t->t / TG_RUN_TICKS) & 3]);
        tigerHurtsPlayers(t, pls, nPl, TG_RUN_DMG);
        if (tigerGetsHit(t, pls, nPl)) break;
        if (t->cd) t->cd--;
        // Embiste: una tortuga adelante, a tiro y en su lane (y en el piso).
        if (!t->cd) {
            for (u8 k = 0; k < nPl; k++) {
                if (isPlayerGameOver(pls[k]) || isPlayerJumping(pls[k])) continue;
                s16 d = (s16)((getPlayerHurtCX(pls[k]) - t->x) * t->dir);
                if (d < TG_POUNCE_MIN || d > TG_POUNCE_NEAR) continue;
                if (tabs((s16)(getPlayerY(pls[k]) - t->lane)) > TG_POUNCE_DY) continue;
                arcStart(t, (s16)(t->x + t->dir * TG_POUNCE_DX), t->lane, TG_POUNCE_PEAK, TG_POUNCE_T);
                t->st = TS_POUNCE;
                tigerAnim(t, TA_LEAP, 0);
                break;
            }
        }
        // (07/11) Salio de pantalla: se esconde y despues vuelve a entrar.
        if ((t->dir < 0 && t->x < camX - TG_EXIT_MARGIN) ||
            (t->dir > 0 && t->x > camX + 320 + TG_EXIT_MARGIN)) {
            goOff(t, (s8)((t->dir > 0) ? 1 : -1));
        }
        break;
    }

    case TS_KNOCK: {
        // (07/11) Retrocede frenando; si estaba en el aire, cae.
        s16 v = (s16)(TG_KNOCK_V0 - (TG_KNOCK_V0 * (s16)t->t) / TG_KNOCK_T);
        if (v > 0) t->x = (s16)(t->x - t->dir * v);
        if (t->z > 0) { t->z = (s16)(t->z - 4); if (t->z < 0) t->z = 0; }
        // (20/12) Si el retroceso lo saca de la camara, sale y vuelve a entrar por otro Y.
        if (t->x < camX - TG_EXIT_MARGIN) { t->z = 0; goOff(t, -1); break; }
        if (t->x > camX + 320 + TG_EXIT_MARGIN) { t->z = 0; goOff(t, 1); break; }
        if (t->t >= TG_KNOCK_T) {
            t->z = 0;
            if (t->counterK && counterStart(t, pls, nPl)) break;     // (20/12) dos golpes seguidos: salta sobre la tortuga
            t->counterK = 0;
            t->st = TS_RUN;
            t->t = 0;
            if (t->cd < 20) t->cd = 20;
            tigerAnim(t, TA_RUN, 0);
        }
        break;
    }

    case TS_OFF:
        // Vuelve por el MISMO borde por el que salio, corriendo hacia el otro extremo, (20/12) en OTRO punto del eje Y.
        if (t->t >= TG_REENTER_T) {
            t->dir = (s8)((t->reSide < 0) ? 1 : -1);
            t->x = (t->dir > 0) ? (s16)(camX - TG_REENTER_X) : (s16)(camX + 320 + TG_REENTER_X);
            t->lane = otherLane(t->lane);
            t->z = 0;
            t->st = TS_RUN;
            t->t = 0;
            t->cd = 30;
            t->hitMask = 0;
            t->anim = 0xFF;
            tigerAnim(t, TA_RUN, 0);
            if (t->spr) SPR_setVisibility(t->spr, VISIBLE);
        }
        break;

    case TS_POUNCE:
        arcStep(t);
        tigerHurtsPlayers(t, pls, nPl, TG_POUNCE_DMG);
        if (tigerGetsHit(t, pls, nPl)) break;
        if (t->t >= t->arcT) {
            t->x = t->x1; t->z = 0;
            if (t->counter) t->lane = t->l1;                 // (20/12) el contraataque cae en la lane de la tortuga
            t->st = TS_RUN;
            t->t = 0;
            t->cd = t->counter ? 255 : TG_POUNCE_CD;         // (20/12) tras el contraataque corre hasta salir (sin embestir)
            t->counter = 0;
            t->hitMask = 0;
            tigerAnim(t, TA_RUN, 0);
        }
        break;

    case TS_DYING: {
        // Se frena (y baja si estaba en el aire), parpadea en llamas y se va.
        if (t->t < TG_DEATH_SLIDE) {
            s16 v = (s16)(TG_RUN_PX - (TG_RUN_PX * t->t) / TG_DEATH_SLIDE);
            t->x = (s16)(t->x + t->dir * v);
        }
        if (t->z > 0) { t->z = (s16)(t->z - 4); if (t->z < 0) t->z = 0; }
        if (t->anim == TA_LEAP && t->z == 0) tigerAnim(t, TA_RUN, 0);
        t->flash = 255;
        if (t->t >= TG_DEATH_BLINK_AT && t->spr)
            SPR_setVisibility(t->spr, ((t->t >> 2) & 1) ? HIDDEN : VISIBLE);
        if (t->sh) SPR_setVisibility(t->sh, HIDDEN);
        dyingFlames(t, camX);
        if (t->t >= TG_DEATH_END) {
            tigerFreeAll(t);
            t->flash = 0;
            t->st = TS_GONE;
        }
        break;
    }

    default: break;
    }

    if (t->invuln) t->invuln--;
    if (t->flash && t->flash != 255) t->flash--;
    if (t->spr && t->st != TS_GONE && t->st != TS_OFF) tigerRender(t, camX);
}

bool dojoTigerStart(u8 door) {
    // (10/11) El tigre solo se activa cuando NO queda ningun foot soldier vivo: con soldiers en
    // pantalla no hay VRAM para la silueta y el tigre y la puerta cambiaban de cuadro esperando.
    // (Devolver FALSE hace que el nivel lo reintente cada cuadro; la camara ya esta clavada.)
    // (12/11) WATCHDOG (reporte de 2 testers de la 0.5.0: camara clavada en la puerta 0 con la puerta
    // todavia pintada y nadie a la vista): si hay enemigos "vivos" pero NINGUNO se ve en pantalla
    // durante TG_WATCH_T cuadros, se los saca y el tigre arranca. Si alguno se ve, se pelea normal.
    Enemy* en = stageEnemies();
    s16 camX = dojoPropsCamX();
    bool any = FALSE, seen = FALSE;
    for (u16 i = 0; en && i < MAX_ENEMIES; i++) {
        if (en[i].state == ENEMY_STATE_INACTIVE) continue;
        any = TRUE;
        if (en[i].sprite && en[i].x > (s16)(camX - TG_WATCH_MARGIN) && en[i].x < (s16)(camX + 320 + TG_WATCH_MARGIN))
            seen = TRUE;
    }
    if (any) {
        if (seen) { startWait = 0; return FALSE; }
        if (++startWait < TG_WATCH_T) return FALSE;
        for (u16 i = 0; i < MAX_ENEMIES; i++) {
            if (en[i].state == ENEMY_STATE_INACTIVE) continue;
            if (en[i].sprite) { SPR_releaseSprite(en[i].sprite); en[i].sprite = NULL; }
            en[i].state = ENEMY_STATE_INACTIVE;
        }
    }
    startWait = 0;
    if (door < TG_N && tg[door].st == TS_DORMANT) tg[door].armed = TRUE;
    return TRUE;
}

// (10/11) TRUE cuando el tigre de esa puerta ya murio (o se rindio): ver los huecos de dojo_props.c.
bool dojoTigerGone(u8 door) { return (bool)(door < TG_N && tg[door].st == TS_GONE); }

u16 dojoTigerAlive(void) {
    u16 n = 0;
    for (u8 i = 0; i < TG_N; i++) if (tg[i].armed && tg[i].st != TS_GONE) n++;
    return n;
}

void dojoTigerUpdate(Player** pls, u8 nPl, s16 camX) {
    frameCnt++;
    bool flashing = FALSE;
    for (u8 i = 0; i < TG_N; i++) {
        if (tg[i].st == TS_GONE) continue;
        tigerUpdate(&tg[i], i, pls, nPl, camX);
        switch (tg[i].st) { case TS_CROUCH: case TS_RUN: case TS_POUNCE: cpuAllyTarget(tg[i].x, tg[i].lane, 0); break; default: break; }   // (03/12) co-op CPU
        if (tg[i].st != TS_GONE && tg[i].flash) flashing = TRUE;
    }
    flashPalUpdate(flashing);
}
#endif // TMNT_FULL
