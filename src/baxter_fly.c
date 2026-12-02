#include "baxter_fly.h"
#include "baxter_fly_art.h"
#include "difficulty.h"
#include "boss_flash.h"   // (20/11) parpadeo rojo con poca vida
#include "audio.h"        // baxter_hit_sfx, boss_hit
#include "enemy.h"        // sprDefragLock
#include "sfx_mix.h"
#include "boss_vo.h"
#include "chars.h"        // jump_shadow
#include "level4_1_far.h" // baxter_fly* (rescomp)

// ===========================================================================
// BAXTER-MOSCA -- ver baxter_fly.h
// ===========================================================================
// Coordenadas: x = X del PELO (mundo); gy = lane del piso; z = altura de los PIES sobre la lane.
// El pelo esta BXF_FEET_OFF px arriba de los pies cuando esta parado, asi que su Y de mundo es
// gy - z - BXF_FEET_OFF. Las hojas estan ancladas por el pelo (celda BXF_CW x BXF_CH, pelo en
// (BXF_HX, BXF_HY)); los cuadros tirados (FALL 3, DOWN) estan anclados por los pies.
// ===========================================================================
#define BXF_SCR_W        320
#define BXF_FEET_OFF     58
#define BXF_HALF_W       22     // colision: ancho del cuerpo
#define BXF_HIT_TOP      16     // ... del pelo para arriba
#define BXF_HIT_BOT      56     // ... y para abajo (los pies)
#define BXF_HIT_LANE     26     // lane: |y tortuga - gy|
#define BXF_INVULN       10
// (20/11) anti-spam en tierra: si lo golpean con los pies en el piso (z <= BXF_GROUND_Z) queda invulnerable este
// tiempo y, pasado el golpe, despega rapido (BXF_TAKEOFF_FAST px/f en vez de 2) en vez de seguir caminando.
#define BXF_INVULN_GND   40
#define BXF_GROUND_Z      8
#define BXF_TAKEOFF_FAST  5
#define BXF_SPEED_X       3     // (20/11) vuelo de lado a lado un poco mas rapido (era 2)
#define BXF_SPEED_Z       2
#define BXF_SPEED_G       1
#define BXF_FLY_Z_LO     64
#define BXF_FLY_Z_HI     96
#define BXF_TOP_MARGIN   32     // el pelo no sube mas arriba de esto en pantalla
#define BXF_AIM_DX      110     // rafaga: distancia horizontal a la tortuga
#define BXF_BEAMD_Z      (BXF_BEAMD_DY + BXF_BEAMD_TIP_Y - BXF_FEET_OFF)   // altura a la que la mano llega al piso
#define BXF_BEAMD_REACH  (BXF_BEAMD_DX + BXF_BEAMD_TIP_X)                  // X del extremo, desde el pelo
#define BXF_DEAD_T      120    // tirado (24 quieto + parpadeo) antes de desaparecer
#define BXF_BULLET_DMG    1
#define BXF_BEAM_DMG      2
#define BXF_WALK_SPEED_Q 300    // 1,17 px/f (Q8)

// (20/11) el cuadro 14 de la hoja (alas arriba) no trae el arma: el vuelo alterna 0,1,2,1 (alas atras/arriba/atras/arriba)
static const u8 bxfFlyPat[4] = { 0, 1, 2, 1 };
#define FLYF(b) bxfFlyPat[((b)->timer >> 2) & 3]

// (20/11) Parpadeo con poca vida (ultimo cuarto, 4 cuadros quemado / 4 normal, como los otros jefes): PAL2 es
// solo de Baxter-mosca (cuerpo, balas y manos), asi que se cambian los colores de la linea.
static BossFlash bxfFlash;
static u16 bxfPalBurn[16];

static s16 xabs(s16 v) { return (v < 0) ? (s16)-v : v; }
static s16 xclamp(s16 v, s16 a, s16 c) { return (v < a) ? a : ((v > c) ? c : v); }
static s16 stepTo(s16 cur, s16 tgt, s16 st) {
    if (cur < tgt) { cur = (s16)(cur + st); if (cur > tgt) cur = tgt; }
    else if (cur > tgt) { cur = (s16)(cur - st); if (cur < tgt) cur = tgt; }
    return cur;
}
static s16 hairY(const BaxterFly* b) { return (s16)(b->gy - b->z - BXF_FEET_OFF); }
// altura maxima (pies) para que el pelo no se salga por arriba de la pantalla en esta lane
static s16 zCeil(const BaxterFly* b, s16 gy) {
    return (s16)(gy - stageCamY - BXF_FEET_OFF - BXF_TOP_MARGIN);
}

// ---------------------------------------------------------------------------
// Sprites
// ---------------------------------------------------------------------------
// (23/11) Sombra: la misma elipse negra con dithering que la de Bebop / Rocksteady / Mouser (baxter_fly_shadow, de
// tools/gen_baxter_fly.py; PAL2 = la del cuerpo). Un solo sprite, SIEMPRE visible (antes eran 2 ovalos grises de las
// tortugas y solo aparecian en el aire, asi que en el piso no tenia sombra o quedaba separada de los pies). Cuadros:
// 0 = tirado (ancha), 1 = de pie, 2..4 = se achica con la altura. Centrada en la linea del piso (gy), donde pisan los pies.
#define BXF_SH_W   80
static void shadowPlace(BaxterFly* b, s16 camX, bool show) {
    Sprite** sp = &b->shSpr[0];
    if (!show) { if (*sp) SPR_setVisibility(*sp, HIDDEN); return; }
    if (!*sp) {
        *sp = SPR_addSprite(&baxter_fly_shadow, -96, -96, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!*sp) return;
        SPR_setAutoAnimation(*sp, FALSE);
        SPR_setFrame(*sp, 1);
    }
    bool tumbled = (b->anim == BXF_ANIM_DOWN) || (b->anim == BXF_ANIM_FALL && b->frame == 3);
    u8 k;
    if (tumbled && b->z <= BXF_GROUND_Z) k = 0;
    else if (b->z <= BXF_GROUND_Z)       k = 1;
    else if (b->z < 32)                  k = 2;
    else if (b->z < 64)                  k = 3;
    else                                 k = 4;
    SPR_setVisibility(*sp, VISIBLE);
    SPR_setFrame(*sp, k);
    SPR_setPosition(*sp, (s16)(b->x - camX - BXF_SH_W / 2), (s16)(b->gy - stageCamY - 4));
    SPR_setDepth(*sp, (s16)(-(b->gy) + 1));
}

static void setAnim(BaxterFly* b, u8 anim, u8 frame) {
    if (!b->spr) return;
    if (b->anim == anim && b->frame == frame) return;
    SPR_setAnimAndFrame(b->spr, anim, frame);
    b->anim = anim; b->frame = frame;
}

static void beamRelease(BaxterFly* b) {
    if (b->beamSpr) { SPR_releaseSprite(b->beamSpr); b->beamSpr = NULL; }
    b->beamKind = 0;
}

// (kind 1 horizontal, 2 diagonal) cuadro f
static void beamShow(BaxterFly* b, u8 kind, u8 f, s16 camX) {
    if (b->beamKind != kind) {
        beamRelease(b);
        const SpriteDefinition* d = (kind == 1) ? &baxter_fly_beam_h : &baxter_fly_beam_d;
        b->beamSpr = SPR_addSprite(d, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!b->beamSpr) return;
        SPR_setAutoAnimation(b->beamSpr, FALSE);
        b->beamKind = kind;
    }
    if (!b->beamSpr) return;
    SPR_setFrame(b->beamSpr, f);
    s16 w  = (kind == 1) ? BXF_BH_W : BXF_BD_W;
    s16 ox = (kind == 1) ? BXF_BEAMH_DX : BXF_BEAMD_DX;
    s16 oy = (kind == 1) ? BXF_BEAMH_DY : BXF_BEAMD_DY;
    s16 sx = (b->dir > 0) ? (s16)(b->x + ox) : (s16)(b->x - ox - w);
    SPR_setHFlip(b->beamSpr, b->dir < 0);
    SPR_setPosition(b->beamSpr, (s16)(sx - camX), (s16)(hairY(b) + oy - stageCamY));
    SPR_setDepth(b->beamSpr, (s16)(-(b->gy) - 1));
}

static void place(BaxterFly* b, s16 camX) {
    if (!b->spr) return;
    bool tumbled = (b->anim == BXF_ANIM_DOWN) || (b->anim == BXF_ANIM_FALL && b->frame == 3);
    bool feet    = (b->anim == BXF_ANIM_FALL) || (b->anim == BXF_ANIM_DOWN);
    s16 sx = tumbled ? (s16)(b->x - camX - BXF_CW / 2)
                     : (s16)(b->x - camX - ((b->dir > 0) ? BXF_HX : BXF_CW - BXF_HX));
    s16 sy = feet ? (s16)(b->gy - b->z - stageCamY - BXF_CH)
                  : (s16)(hairY(b) - stageCamY - BXF_HY);
    SPR_setHFlip(b->spr, b->dir < 0);
    SPR_setPosition(b->spr, sx, sy);
    SPR_setDepth(b->spr, (s16)(-(b->gy)));
    SPR_setVisibility(b->spr, (b->blink & 2) ? HIDDEN : VISIBLE);
    shadowPlace(b, camX, b->state != BXF_GONE && !(b->blink & 2));   // parpadea con el cuerpo
}

// ---------------------------------------------------------------------------
// Balas
// ---------------------------------------------------------------------------
static void bulletFree(BxfBullet* t) {
    if (t->spr) { SPR_releaseSprite(t->spr); t->spr = NULL; }
    t->active = 0;
}

// (x, lane, z) = de donde sale; (vx, vz) en px/f
static void bulletSpawn(BaxterFly* b, s16 x, s16 z, s8 vx, s8 vz) {
    for (u8 i = 0; i < BXF_BULLETS; i++) {
        BxfBullet* t = &b->bul[i];
        if (t->active) continue;
        if (!t->spr) {
            t->spr = SPR_addSprite(&baxter_fly_bullet, -32, -32, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!t->spr) return;
            SPR_setAutoAnimation(t->spr, FALSE);
        }
        SPR_setFrame(t->spr, 0);
        SPR_setHFlip(t->spr, vx < 0);
        if (vz == 0) SPR_setFrame(t->spr, 2);       // (20/11) la de la ametralladora de pie: horizontal
        t->active = 1; t->hit = 0;
        t->x = x; t->y = b->gy; t->z = z; t->vx = vx; t->vz = vz;
        return;
    }
}

static void bulletsUpdate(BaxterFly* b, Player** pls, u8 nPl, s16 camX) {
    for (u8 i = 0; i < BXF_BULLETS; i++) {
        BxfBullet* t = &b->bul[i];
        if (!t->active) continue;
        if (t->hit) {                              // chispa
            if (--t->hit == 0) { bulletFree(t); continue; }
        } else {
            t->x = (s16)(t->x + t->vx);
            t->z = (s16)(t->z + t->vz);
            if (t->z <= 0) { t->z = 0; t->hit = 6; if (t->spr) SPR_setFrame(t->spr, 1); }
            else if (t->x < camX - 16 || t->x > camX + BXF_SCR_W + 16) { bulletFree(t); continue; }
            else {
                for (u8 k = 0; k < nPl; k++) {
                    Player* p = pls[k];
                    if (isPlayerGameOver(p) || !playerCanBeHitAir(p)) continue;
                    s16 dy = (s16)(getPlayerY(p) - t->y);
                    if (dy < -14 || dy > 14) continue;
                    if (xabs((s16)(getPlayerHurtCX(p) - t->x)) > 14) continue;
                    s16 pz = getPlayerJumpZ(p);
                    if (xabs((s16)(t->z - (pz + 24))) > 22) continue;
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                    playerHitProjectile(p, t->x, BXF_BULLET_DMG);
                    t->hit = 6; if (t->spr) SPR_setFrame(t->spr, 1);
                    break;
                }
            }
        }
        if (t->spr) {
            SPR_setPosition(t->spr, (s16)(t->x - camX - 8), (s16)(t->y - t->z - stageCamY - 8));
            SPR_setDepth(t->spr, (s16)(-(t->y) - 2));
        }
    }
}

static void bulletsFreeAll(BaxterFly* b) {
    for (u8 i = 0; i < BXF_BULLETS; i++) bulletFree(&b->bul[i]);
}

// Dispara desde la boca de la pistola: air = pose de vuelo (hacia abajo) o de pie (rasante)
static void fireBullet(BaxterFly* b, bool air, bool snd) {
    s16 mx = (air) ? BXF_MUZZLE_DX : BXF_MUZZLE_GDX;
    s16 my = (air) ? BXF_MUZZLE_DY : BXF_MUZZLE_GDY;
    s16 wx = (s16)(b->x + b->dir * mx);
    s16 wy = (s16)(hairY(b) + my);               // Y de mundo de la boca
    s16 bz = (s16)(b->gy - wy);                  // ... como altura sobre la lane
    if (bz < 4) bz = 4;
    bulletSpawn(b, wx, bz, (s8)(b->dir * 4), (s8)(air ? -3 : 0));
    if (snd) sfxMachinegun(14);
    if (air) b->flashT = 4;
}

// ---------------------------------------------------------------------------
// Estados
// ---------------------------------------------------------------------------
static Player* targetPlayer(BaxterFly* b, Player** pls, u8 nPl) {
    if (b->target < 0 || b->target >= (s8)nPl || isPlayerGameOver(pls[(u8)b->target])) {
        s16 bd = 0x7FFF; b->target = -1;
        for (u8 k = 0; k < nPl; k++) {
            if (isPlayerGameOver(pls[k])) continue;
            s16 d = xabs((s16)(getPlayerHurtCX(pls[k]) - b->x));
            if (d < bd) { bd = d; b->target = (s8)k; }
        }
    }
    return (b->target >= 0) ? pls[(u8)b->target] : pls[0];
}

static void setState(BaxterFly* b, BxfState s) {
    b->state = s; b->timer = 0; b->phase = 0; b->step = 0; b->hitMask = 0;
    if (s != BXF_BEAM_AIR && s != BXF_BEAM_GND) b->beamF = 0;
}

static void goFly(BaxterFly* b, s16 camX) {
    // proximo punto de vuelo: ALTO, cruzando de un lado a otro
    bool toRight = (b->x < camX + BXF_SCR_W / 2);
    b->tx  = (s16)(toRight ? b->arenaR - (s16)(random() % 50) : b->arenaL + (s16)(random() % 50));
    b->tgy = (s16)(b->laneMax - (s16)(random() % 36));
    s16 zc = zCeil(b, b->tgy);
    b->tz  = (s16)(BXF_FLY_Z_LO + (s16)(random() % (BXF_FLY_Z_HI - BXF_FLY_Z_LO)));
    if (b->tz > zc) b->tz = zc;
    if (b->tz < 20) b->tz = 20;
    setState(b, BXF_FLY);
    b->atkT = (u16)(60 + random() % 70);
}

static void startHurt(BaxterFly* b) {
    b->vz = 0;
    setState(b, BXF_HURT);
}

// Mueve hacia (tx, tz, tgy); TRUE si llego
static bool moveToward(BaxterFly* b, s16 spx, s16 spz, s16 spg) {
    b->x  = stepTo(b->x,  b->tx,  spx);
    b->z  = stepTo(b->z,  b->tz,  spz);
    b->gy = stepTo(b->gy, b->tgy, spg);
    return (b->x == b->tx && b->z == b->tz && b->gy == b->tgy);
}

static void faceTarget(BaxterFly* b, Player* t) {
    b->dir = (getPlayerHurtCX(t) >= b->x) ? 1 : -1;
}

// Mano aerea: x del pelo para que la mano toque a la tortuga, a la altura justa
static void beamAirAim(BaxterFly* b, Player* t) {
    faceTarget(b, t);
    b->tx  = (s16)(xclamp((s16)(getPlayerHurtCX(t) - b->dir * BXF_BEAMD_REACH), b->arenaL, b->arenaR));
    b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
    b->tz  = BXF_BEAMD_Z;
}

// (02/12) La "mira" de las fases de vuelo era demasiado precisa y rapida: segun el tercio de vida (tier) se
// acerca mas despacio (se saltea 1 de cada 4 / 8 cuadros de movimiento) y, antes de rafaga o mano aerea, da un
// RODEO: va a un punto senuelo desplazado respecto del punto de ataque y recien despues apunta a la tortuga.
static const u8 bxfDetourPct[3] = { 70, 45, 25 };      // % de ataques apuntados que arrancan con un rodeo
#define BXF_DETOUR_MIN   24
#define BXF_DETOUR_VAR   24                             // dura 24..47 cuadros
#define BXF_DETOUR_DX    55                             // desplazamiento en X: 55..99 px
#define BXF_DETOUR_DZ    22                             // en altura: +-(8..29)
#define BXF_DETOUR_DG    14                             // en lane: +-(6..19)

static bool aimStepOk(const BaxterFly* b) {
    return (b->tier == 0) ? ((b->timer & 3) != 3) : ((b->tier == 1) ? ((b->timer & 7) != 7) : TRUE);
}

static void rollDetour(BaxterFly* b) {
    u8 tr = (b->tier > 2) ? 2 : b->tier;
    if ((u8)(random() % 100) < bxfDetourPct[tr]) {
        b->detour = (u8)(BXF_DETOUR_MIN + random() % BXF_DETOUR_VAR);
        b->detDx  = (s8)((random() & 1) ? (BXF_DETOUR_DX + random() % 45) : -(BXF_DETOUR_DX + random() % 45));
        b->detDz  = (s8)((random() & 1) ? (8 + random() % (BXF_DETOUR_DZ - 7)) : -(8 + random() % (BXF_DETOUR_DZ - 7)));
        b->detDg  = (s8)((random() & 1) ? (6 + random() % (BXF_DETOUR_DG - 5)) : -(6 + random() % (BXF_DETOUR_DG - 5)));
    } else {
        b->detour = 0;
    }
}

static void chooseAttack(BaxterFly* b, Player* t, s16 camX) {
    u8 r = (u8)(random() % 100);
    faceTarget(b, t);
    // (20/11) pesos 36/26/18/20 -> 42/40/10/8: cada cruce de lado a lado termina disparando o con la mano al piso
    if (r < 42) {                       // rafaga: a BXF_AIM_DX de la tortuga
        b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * BXF_AIM_DX), b->arenaL, b->arenaR);
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->tz  = (s16)(zCeil(b, b->tgy) < 84 ? zCeil(b, b->tgy) : 84);
        if (b->tz < 30) b->tz = 30;
        setState(b, BXF_APPROACH); b->phase = 0;           // phase 0 -> rafaga
        rollDetour(b);
    } else if (r < 82) {                // mano en el aire
        beamAirAim(b, t);
        setState(b, BXF_APPROACH); b->phase = 1;           // phase 1 -> mano aerea
        rollDetour(b);
    } else if (r < 92) {                // picada
        b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * 70), b->arenaL, b->arenaR);
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->tz  = 4;
        setState(b, BXF_APPROACH); b->phase = 2;           // phase 2 -> picada
    } else {                            // aterriza y camina
        b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * 100), b->arenaL, b->arenaR);
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->tz  = 0;
        setState(b, BXF_APPROACH); b->phase = 3;           // phase 3 -> aterrizar
    }
    (void)camX;
}

// Ataques a los jugadores con la mano (frames de dano) -- caja de la mano
static void beamHits(BaxterFly* b, Player** pls, u8 nPl) {
    if (b->beamKind == 0) return;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (b->hitMask & (1 << k)) continue;
        if (isPlayerGameOver(p) || !playerCanBeHitAir(p)) continue;
        s16 pcx = getPlayerHurtCX(p), pz = getPlayerJumpZ(p);
        s16 dy  = (s16)(getPlayerY(p) - b->gy);
        bool hit = FALSE;
        if (b->beamKind == 1) {                      // horizontal: a la altura del pecho
            if (b->beamF < 2) continue;
            s16 len = BXF_BEAMH_LEN[b->beamF];
            s16 x0  = (s16)(b->x + b->dir * BXF_BEAMH_DX), x1 = (s16)(x0 + b->dir * len);
            s16 lo = (x0 < x1) ? x0 : x1, hi = (x0 < x1) ? x1 : x0;
            s16 zc  = (s16)(b->gy - (hairY(b) + BXF_BEAMH_DY + BXF_BH_H / 2));
            hit = (dy >= -16 && dy <= 16 && pcx >= lo - 6 && pcx <= hi + 6 && xabs((s16)(pz + 24 - zc)) < 26);
        } else {                                      // diagonal: la mano que llega al piso
            if (b->beamF < 3) continue;
            s16 tipX = (s16)(b->x + b->dir * (BXF_BEAMD_DX + BXF_BEAMD_TX[b->beamF]));
            s16 tipY = (s16)(hairY(b) + BXF_BEAMD_DY + BXF_BEAMD_TY[b->beamF]);   // Y de mundo
            s16 tz   = (s16)(b->gy - tipY);                                        // altura de la mano
            hit = (dy >= -18 && dy <= 18 && xabs((s16)(pcx - tipX)) < 30 && pz < tz + 40);
        }
        if (!hit) continue;
        b->hitMask |= (u8)(1 << k);
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        playerHitProjectile(p, (s16)(b->x), BXF_BEAM_DMG);
    }
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// (23/11) "That's the final insult!": la voz (baxter_insult_vo) y su globo (final_insult_bubble, 96x32, de
// tools/gen_globos.py) salen cuando Baxter-mosca entra volando a la pantalla. Voz en CH2 con prioridad 15 (como el
// resto de las voces de los jefes; sus golpes usan CH3). El globo sigue al pelo (la punta apunta a la cabeza), con
// VRAM chequeada (si no hay lugar la voz suena igual) y se va cuando termina la voz.
// ---------------------------------------------------------------------------
#define BXF_VO_RATE     6650
#define BXF_BUB_W       96
#define BXF_BUB_H       32
#define BXF_BUB_TIP_X   71      // la punta del globo, desde su borde izquierdo
#define BXF_BUB_GAP     6       // entre la punta y el pelo
#define BXF_BUB_TAIL_F  20      // cuadros de globo despues de que termina la voz
#define BXF_VO_ENTER_X  30      // la voz arranca cuando el pelo ya esta a este margen del borde derecho

static void bubbleRelease(BaxterFly* b) {
    if (b->bub) { SPR_releaseSprite(b->bub); b->bub = NULL; }
}

static void insultTick(BaxterFly* b, s16 camX) {
    if (!b->voDone) {
        // despues del grito de entrada (bossVoStart): si no, esta voz lo pisaria y el tema arrancaria sobre ella
        if (b->state == BXF_ENTER && !bossVoActive() && !bossVoPizzaBusy() && b->x <= (s16)(camX + BXF_SCR_W - BXF_VO_ENTER_X)) {
            b->voDone = TRUE;
            b->bubT = 0;
            XGM2_playPCMEx(baxter_insult_vo, sizeof(baxter_insult_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        }
        return;
    }
    const u16 voF = (u16)(((u32) sizeof(baxter_insult_vo) * (IS_PAL_SYSTEM ? 50 : 60)) / BXF_VO_RATE);
    if (b->state == BXF_GONE || b->bubT >= (u16)(voF + BXF_BUB_TAIL_F)) { bubbleRelease(b); return; }
    b->bubT++;
    if (!b->bub && SPR_getLargestFreeVRAMBlock() >= final_insult_bubble.maxNumTile) {
        b->bub = SPR_addSprite(&final_insult_bubble, 0, 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (b->bub) SPR_setDepth(b->bub, SPR_MIN_DEPTH);
    }
    if (b->bub) {
        s16 sx = (s16)(b->x - camX - BXF_BUB_TIP_X);
        s16 sy = (s16)(hairY(b) - stageCamY - BXF_BUB_GAP - BXF_BUB_H);
        if (sx < 2) sx = 2;
        if (sx > BXF_SCR_W - BXF_BUB_W - 2) sx = BXF_SCR_W - BXF_BUB_W - 2;
        if (sy < 2) sy = 2;
        SPR_setPosition(b->bub, sx, sy);
    }
}

void bxfInit(BaxterFly* b) {
    memset(b, 0, sizeof(BaxterFly));
    b->state = BXF_INACTIVE;
    b->dir = -1;
    b->target = -1;
    b->anim = b->frame = 0xFF;
    b->maxHp = diffBossHp(BXF_HP);
    b->hp = b->maxHp;
    diffBossTrack(&b->hp);
}

void bxfSpawn(BaxterFly* b, s16 camX, s16 laneMin, s16 laneMax) {
    // paleta propia en PAL2 (Mega Mode: ya no hay soldiers; PAL3 sigue con April)
    PAL_setPalette(PAL2, baxter_fly.palette->data, DMA);
    bossFlashBurn(baxter_fly.palette->data, bxfPalBurn);
    bossFlashReset(&bxfFlash);
    b->spr = SPR_addSprite(&baxter_fly, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (b->spr) SPR_setAutoAnimation(b->spr, FALSE);
    b->laneMin = laneMin; b->laneMax = laneMax;
    b->arenaL = (s16)(camX + 44); b->arenaR = (s16)(camX + BXF_SCR_W - 44);
    b->x   = (s16)(camX + BXF_SCR_W + 40);
    b->gy  = (s16)(laneMax - 24);
    b->z   = 80;
    b->dir = -1;
    b->tx  = (s16)(camX + BXF_SCR_W - 80); b->tz = 84; b->tgy = b->gy;
    b->anim = b->frame = 0xFF;
    setState(b, BXF_ENTER);
    place(b, camX);
}

bool bxfIsDying(const BaxterFly* b) { return b->state == BXF_DEAD || b->state == BXF_GONE; }
bool bxfIsGone(const BaxterFly* b)  { return b->state == BXF_GONE; }

void bxfRelease(BaxterFly* b) {
    bubbleRelease(b);
    bulletsFreeAll(b);
    beamRelease(b);
    for (u8 q = 0; q < 2; q++) if (b->shSpr[q]) { SPR_releaseSprite(b->shSpr[q]); b->shSpr[q] = NULL; }
    if (b->spr) { SPR_releaseSprite(b->spr); b->spr = NULL; }
    b->state = BXF_INACTIVE;
}

static bool canBeHit(const BaxterFly* b) {
    switch (b->state) {
        case BXF_FLY: case BXF_APPROACH: case BXF_BURST: case BXF_DIVE: case BXF_BEAM_AIR:
        case BXF_LAND: case BXF_WALK: case BXF_BEAM_GND: case BXF_HURT:
            return b->invuln == 0;
        default: return FALSE;
    }
}

// Golpes de las tortugas. TRUE si lo mato.
static bool takeHits(BaxterFly* b, Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++)
        if (!isPlayerJumpKicking(pls[k])) b->kickLock &= (u8)~(1 << k);
    if (!canBeHit(b)) return FALSE;
    s16 hy = hairY(b);
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        bool kick = isPlayerJumpKicking(p);
        if (kick && (b->kickLock & (1 << k))) continue;
        s16 dl = (s16)(getPlayerY(p) - b->gy);
        if (dl > BXF_HIT_LANE || dl < -BXF_HIT_LANE) continue;
        if (!playerAttackHitsFlying(p, b->x, (s16)(hy - BXF_HIT_TOP), (s16)(hy + BXF_HIT_BOT), BXF_HALF_W)) continue;
        XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);   // el de Bebop/Rocksteady
        s16 dmg = isPlayerSpecialAttack(p) ? 4 : (isPlayerJumpKicking(p) ? 2 : 1);
        b->hp = (s16)(b->hp - CHEAT_DMG(dmg));   // (30/11) codigo de prueba
        if (kick) b->kickLock |= (u8)(1 << k);
        b->invuln = (b->z <= BXF_GROUND_Z) ? BXF_INVULN_GND : BXF_INVULN;
        beamRelease(b);
        if (b->hp <= 0) {
            b->hp = 0;
            addPlayerScore(p, 5);
            bossMusicDeath();
            XGM2_playPCMEx(boss_scream_rocksteady_vo, sizeof(boss_scream_rocksteady_vo),
                           SOUND_PCM_CH2, 15, TRUE, FALSE);
            b->vz = 0;
            setState(b, BXF_FALL);
            return TRUE;
        }
        // derribo cada tercio de vida
        u8 tier = (u8)(((s32)(b->maxHp - b->hp) * 3) / b->maxHp);   // 0,1,2
        if (tier > b->tier) { b->tier = tier; b->vz = 0; setState(b, BXF_FALL); }
        else { b->dir = (getPlayerHurtCX(p) >= b->x) ? 1 : -1; startHurt(b); }
        return FALSE;
    }
    return FALSE;
}

void bxfUpdate(BaxterFly* b, Player** pls, u8 nPl, s16 camX) {
    if (b->state == BXF_INACTIVE) return;
    insultTick(b, camX);
    if (b->state == BXF_GONE) return;
    b->camX = camX;
    b->arenaL = (s16)(camX + 44); b->arenaR = (s16)(camX + BXF_SCR_W - 44);
    if (b->invuln) { b->invuln--; b->blink = (u8)((b->invuln & 2) ? 2 : 0); } else b->blink = 0;
    b->timer++;
    Player* t = targetPlayer(b, pls, nPl);

    takeHits(b, pls, nPl);

    switch (b->state) {
    case BXF_ENTER: {
        setAnim(b, BXF_ANIM_FLY, FLYF(b));
        if (moveToward(b, 3, 1, 1)) goFly(b, camX);
        break;
    }
    case BXF_FLY: {
        setAnim(b, BXF_ANIM_FLY, FLYF(b));
        if (b->tx != b->x) b->dir = (b->tx > b->x) ? 1 : -1;
        bool arrived = moveToward(b, BXF_SPEED_X, 1, BXF_SPEED_G);
        // (20/11) al terminar el cruce de lado a lado SIEMPRE ataca (rafaga, mano al piso, picada o aterriza);
        // antes elegia otro punto y el ataque salia por un temporizador, a mitad de camino o nunca.
        if (arrived) chooseAttack(b, t, camX);
        break;
    }
    case BXF_APPROACH: {
        // va al punto del ataque (rapido) y, al llegar, arranca
        faceTarget(b, t);
        if (b->phase == 1) beamAirAim(b, t);
        else if (b->phase == 0) {
            b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * BXF_AIM_DX), b->arenaL, b->arenaR);
            b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
            b->tz  = (s16)(zCeil(b, b->tgy) < 84 ? zCeil(b, b->tgy) : 84);
            if (b->tz < 30) b->tz = 30;
        } else {
            b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * (b->phase == 2 ? 70 : 100)), b->arenaL, b->arenaR);
            b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        }
        if (b->phase == 1) setAnim(b, BXF_ANIM_BEAMA, (u8)((b->timer >> 3) & 1));
        else               setAnim(b, BXF_ANIM_FLY, FLYF(b));   // en el aire: alas, no la caminata
        // (02/12) rodeo: mientras dura, apunta a un punto senuelo (no ataca hasta terminarlo)
        if (b->detour && (b->phase == 0 || b->phase == 1)) {
            b->detour--;
            b->tx  = xclamp((s16)(b->tx + b->detDx), b->arenaL, b->arenaR);
            b->tgy = xclamp((s16)(b->tgy + b->detDg), b->laneMin, b->laneMax);
            b->tz  = xclamp((s16)(b->tz + b->detDz), 20, (zCeil(b, b->tgy) > 20) ? zCeil(b, b->tgy) : 20);
        }
        bool arrived = aimStepOk(b) ? moveToward(b, 3, 3, 2) : FALSE;
        if (b->detour) arrived = FALSE;
        if (arrived || b->timer > 260) {
            u8 ph = b->phase;
            if (ph == 0)      { setState(b, BXF_BURST);    b->step = 10; }
            else if (ph == 1) { setState(b, BXF_BEAM_AIR); }
            else if (ph == 2) { setState(b, BXF_DIVE); }
            else              { setState(b, BXF_LAND); }
        }
        break;
    }
    case BXF_BURST: {
        faceTarget(b, t);
        if (b->flashT) b->flashT--;
        setAnim(b, BXF_ANIM_FIRE, (u8)(2 * ((b->timer >> 2) % 3) + (b->flashT ? 0 : 1)));
        if ((b->timer % 7) == 3 && b->step) { fireBullet(b, TRUE, TRUE); b->step--; }
        if (b->step == 0 && b->timer > 90) { goFly(b, camX); b->atkT = (u16)(80 + random() % 60); }
        break;
    }
    case BXF_DIVE: {                 // baja a tiro y tira rasantes
        faceTarget(b, t);
        setAnim(b, BXF_ANIM_SHOOTG, (u8)((b->timer >> 3) & 1));
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->gy  = stepTo(b->gy, b->tgy, 1);
        // (20/11) rafaga continua: 9 balas horizontales, una cada 6 cuadros (antes 3, una cada 20); sonido cada 2
        if (b->timer >= 18 && b->timer <= 66 && ((b->timer - 18) % 6) == 0)
            fireBullet(b, FALSE, (bool)((((b->timer - 18) / 6) & 1) == 0));
        if (b->timer > 86) goFly(b, camX);
        break;
    }
    case BXF_BEAM_AIR: {             // carga, mano diagonal, se retira
        beamAirAim(b, t);
        if (b->timer < 24) {                      // cargando: mantiene el punto
            b->tx = (s16)(b->x); b->tgy = b->gy;
            setAnim(b, BXF_ANIM_BEAMA, (u8)((b->timer >> 3) & 1));
        } else {
            if (b->timer == 24) sfxBebopGun(14);
            u16 bt = (u16)(b->timer - 24);
            u8 f = (bt < 21) ? (u8)(bt / 3) : ((bt < 21 + 30) ? 6 : (u8)(6 - ((bt - 51) >> 1)));
            if (bt >= 51 + 14) { beamRelease(b); goFly(b, camX); b->atkT = (u16)(90 + random() % 60); break; }
            if (f > 6) f = 0;
            b->beamF = f;
            beamShow(b, 2, f, camX);
            beamHits(b, pls, nPl);
            setAnim(b, BXF_ANIM_BEAMA, (u8)((b->timer >> 3) & 1));
        }
        break;
    }
    case BXF_LAND: {
        faceTarget(b, t);
        setAnim(b, BXF_ANIM_DIVE, 0);
        b->z = stepTo(b->z, 0, 3);
        if (b->z == 0) { setState(b, BXF_WALK); b->step = 0; b->atkT = (u16)(150 + random() % 80); }
        break;
    }
    case BXF_WALK: {
        faceTarget(b, t);
        s16 dx = (s16)(getPlayerHurtCX(t) - b->x);
        s16 dyl = (s16)(getPlayerY(t) - b->gy);
        // camina hacia ella (a ~90 px) y se alinea en lane
        if (xabs(dx) > 90) b->x = (s16)(b->x + b->dir);
        else if (xabs(dx) < 60) b->x = (s16)(b->x - b->dir);
        b->x = xclamp(b->x, b->arenaL, b->arenaR);
        if (dyl > 0) b->gy++; else if (dyl < 0) b->gy--;
        b->gy = xclamp(b->gy, b->laneMin, b->laneMax);
        if (b->step) {                              // rafaga rasante en curso
            setAnim(b, BXF_ANIM_SHOOTG, (u8)((b->timer >> 2) & 1));
            if ((b->timer % 5) == 0) { fireBullet(b, FALSE, (bool)(((b->timer / 5) & 1) == 0)); b->step--; }
        } else {
            setAnim(b, BXF_ANIM_WALK, (u8)((b->timer >> 3) % BXF_N_WALK));
        }
        if (b->atkT) b->atkT--;
        if (!b->step && b->timer > 40 && xabs(dyl) < 12 && xabs(dx) < 150 && (b->timer % 50) == 0) {
            if ((random() & 3) < 2) { setState(b, BXF_BEAM_GND); break; }
            b->step = 8;           // (20/11) rafaga de 8 (antes 4, una cada 8 cuadros: ahora cada 5)
        }
        if (b->atkT == 0) { b->tz = 70; b->tx = b->x; b->tgy = b->gy; setState(b, BXF_GETUP); b->phase = 1; }   // despega
        break;
    }
    case BXF_BEAM_GND: {
        faceTarget(b, t);
        if (b->timer < 24) {
            setAnim(b, BXF_ANIM_BEAMG, (u8)(b->timer / 8));
        } else {
            if (b->timer == 24) sfxBebopGun(14);        // (20/11) el mismo sonido que la mano en el aire
            u16 bt = (u16)(b->timer - 24);
            u8 f = (bt < 21) ? (u8)(bt / 3) : ((bt < 21 + 30) ? 6 : (u8)(6 - ((bt - 51) >> 1)));
            if (bt >= 51 + 14) { beamRelease(b); setState(b, BXF_WALK); b->atkT = (u16)(100 + random() % 60); break; }
            if (f > 6) f = 0;
            b->beamF = f;
            setAnim(b, BXF_ANIM_BEAMG, 2);
            beamShow(b, 1, f, camX);
            beamHits(b, pls, nPl);
        }
        break;
    }
    case BXF_HURT: {
        setAnim(b, BXF_ANIM_HURT, (u8)((b->timer >> 3) % BXF_N_HURT));
        b->x = xclamp((s16)(b->x - b->dir * 2), b->arenaL, b->arenaR);
        if (b->timer >= 18) {
            if (b->z > BXF_GROUND_Z) goFly(b, camX);
            else { setState(b, BXF_GETUP); b->phase = 2; }      // (20/11) en tierra: despega rapido (antes seguia caminando)
        }
        break;
    }
    case BXF_FALL: {                 // derribado: cae al piso (los 3 cuadros de caida y despues tirado)
        beamRelease(b);
        b->vz = (s16)(b->vz + 1); if (b->vz > 12) b->vz = 12;
        b->z = (s16)(b->z - (b->vz >> 2) - 1);
        b->x = xclamp((s16)(b->x - b->dir * 2), b->arenaL, b->arenaR);
        setAnim(b, BXF_ANIM_FALL, (u8)(b->z > 24 ? ((b->timer >> 2) % 3) : 3));
        if (b->z <= 0) {
            b->z = 0;
            if (b->hp <= 0) {
                setState(b, BXF_DEAD);
                b->anim = b->frame = 0xFF;
                setAnim(b, BXF_ANIM_DOWN, 0);
            } else {
                setState(b, BXF_DOWN);
                setAnim(b, BXF_ANIM_DOWN, 0);
            }
        }
        break;
    }
    case BXF_DOWN: {                 // tirado (invulnerable)
        setAnim(b, BXF_ANIM_DOWN, 0);
        if (b->timer >= 70) { setState(b, BXF_GETUP); b->phase = 0; }
        break;
    }
    case BXF_GETUP: {                // se para y despega
        setAnim(b, BXF_ANIM_DIVE, (u8)((b->timer >> 3) & 1));
        b->tz = (s16)(BXF_FLY_Z_LO);
        if (b->tz > zCeil(b, b->gy)) b->tz = zCeil(b, b->gy);
        b->z = stepTo(b->z, b->tz, (b->phase == 2) ? BXF_TAKEOFF_FAST : 2);
        if (b->z == b->tz) { goFly(b, camX); b->atkT = (u16)(60 + random() % 40); }
        break;
    }
    case BXF_DEAD: {
        // tirado: queda quieto un momento y despues parpadea (cada vez mas rapido) hasta desaparecer
        setAnim(b, BXF_ANIM_DOWN, 0);
        if (b->timer < 24)       b->blink = 0;
        else                     b->blink = (u8)((b->timer & ((b->timer > 90) ? 2 : 4)) ? 2 : 0);
        if (b->timer >= BXF_DEAD_T) {
            if (b->spr) { SPR_releaseSprite(b->spr); b->spr = NULL; }
            for (u8 q = 0; q < 2; q++) if (b->shSpr[q]) { SPR_releaseSprite(b->shSpr[q]); b->shSpr[q] = NULL; }
            setState(b, BXF_GONE);
        }
        break;
    }
    default: break;
    }

    // parpadeo de vida baja (al morir, hp 0: vuelve a la paleta normal)
    if (bossFlashStep(&bxfFlash, b->hp, b->maxHp))
        PAL_setPalette(PAL2, bxfFlash.on ? bxfPalBurn : baxter_fly.palette->data, DMA_QUEUE);

    bulletsUpdate(b, pls, nPl, camX);
    if (b->state != BXF_GONE && b->state != BXF_INACTIVE) {
        place(b, camX);
        if (b->beamKind) beamShow(b, b->beamKind, b->beamF, camX);   // sigue al cuerpo
    }
}
