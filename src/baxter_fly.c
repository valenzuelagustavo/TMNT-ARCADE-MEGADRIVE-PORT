#include "baxter_fly.h"
#include "baxter_fly_art.h"
#include "difficulty.h"
#include "audio.h"        // baxter_hit_sfx, boss_hit
#include "enemy.h"        // sprDefragLock
#include "sfx_mix.h"
#include "boss_vo.h"
#include "chars.h"        // jump_shadow
#include "level4_1_far.h" // baxter_fly*, garage_boom_big (rescomp)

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
#define BXF_SPEED_X       2
#define BXF_SPEED_Z       2
#define BXF_SPEED_G       1
#define BXF_FLY_Z_LO     64
#define BXF_FLY_Z_HI     96
#define BXF_TOP_MARGIN   32     // el pelo no sube mas arriba de esto en pantalla
#define BXF_AIM_DX      110     // rafaga: distancia horizontal a la tortuga
#define BXF_BEAMD_Z      (BXF_BEAMD_DY + BXF_BEAMD_TIP_Y - BXF_FEET_OFF)   // altura a la que la mano llega al piso
#define BXF_BEAMD_REACH  (BXF_BEAMD_DX + BXF_BEAMD_TIP_X)                  // X del extremo, desde el pelo
#define BXF_BULLET_DMG    1
#define BXF_BEAM_DMG      2
#define BXF_WALK_SPEED_Q 300    // 1,17 px/f (Q8)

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
static void shadowPlace(BaxterFly* b, s16 camX, bool show) {
    for (u8 q = 0; q < 2; q++) {
        if (!show) { if (b->shSpr[q]) SPR_setVisibility(b->shSpr[q], HIDDEN); continue; }
        if (!b->shSpr[q]) {
            b->shSpr[q] = SPR_addSprite(&jump_shadow, -64, -64, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!b->shSpr[q]) continue;
            SPR_setAutoAnimation(b->shSpr[q], FALSE);
            SPR_setFrame(b->shSpr[q], 0);
        }
        SPR_setVisibility(b->shSpr[q], VISIBLE);
        s16 cx = (s16)(b->x - camX + (q ? 8 : -8));
        SPR_setPosition(b->shSpr[q], (s16)(cx - 16), (s16)(b->gy - stageCamY - 4));
        SPR_setDepth(b->shSpr[q], (s16)(-(b->gy) + 1));
    }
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
    shadowPlace(b, camX, b->z > 2 && b->state != BXF_DEAD);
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
static void fireBullet(BaxterFly* b, bool air) {
    s16 mx = (air) ? BXF_MUZZLE_DX : BXF_MUZZLE_GDX;
    s16 my = (air) ? BXF_MUZZLE_DY : BXF_MUZZLE_GDY;
    s16 wx = (s16)(b->x + b->dir * mx);
    s16 wy = (s16)(hairY(b) + my);               // Y de mundo de la boca
    s16 bz = (s16)(b->gy - wy);                  // ... como altura sobre la lane
    if (bz < 4) bz = 4;
    bulletSpawn(b, wx, bz, (s8)(b->dir * 4), (s8)(air ? -3 : 0));
    XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH2, 3, TRUE, FALSE);
}

// ---------------------------------------------------------------------------
// Explosion (la grande, garage_boom_big: 4 cuartos de 64x64 x 8 cuadros)
// ---------------------------------------------------------------------------
#define BXF_BOOM_TICKS   5
#define BXF_BOOM_FRAMES  8
static Sprite* boomMaster(u16 anim) {
    Sprite* s = SPR_addSpriteEx(&garage_boom_big, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE),
                                SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |
                                SPR_FLAG_AUTO_TILE_UPLOAD | SPR_FLAG_DISABLE_DELAYED_FRAME_UPDATE);
    if (s) { SPR_setAutoAnimation(s, FALSE); SPR_setAnimAndFrame(s, (s16)anim, 0); }
    return s;
}
static Sprite* boomMirror(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(&garage_boom_big, -128, -128,
                                TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, m->attribut & TILE_INDEX_MASK),
                                SPR_FLAG_AUTO_VISIBILITY);
    if (s) { SPR_setAutoAnimation(s, FALSE); SPR_setAnimAndFrame(s, (s16)anim, 0); SPR_setHFlip(s, hf); SPR_setVFlip(s, vf); }
    return s;
}
static void boomRelease(BaxterFly* b) {
    for (u8 q = 0; q < 4; q++) if (b->boom[q]) { SPR_releaseSprite(b->boom[q]); b->boom[q] = NULL; }
    if (b->boomLock) { if (sprDefragLock) sprDefragLock--; b->boomLock = 0; }
}
static void boomCreate(BaxterFly* b) {
    Sprite** sp = b->boom;
    const u16 T = garage_boom_big.maxNumTile;
    b->boomLock = 1; sprDefragLock++;
    if (SPR_getFreeVRAM() >= 4 * T) {
        for (u8 q = 0; q < 4; q++) { b->boomAnim[q] = q; sp[q] = boomMaster(q); }
        if (sp[0] && sp[1] && sp[2] && sp[3]) return;
        for (u8 q = 0; q < 4; q++) if (sp[q]) { SPR_releaseSprite(sp[q]); sp[q] = NULL; }
    }
    if (SPR_getFreeVRAM() >= 2 * T) {
        sp[0] = boomMaster(0); sp[2] = boomMaster(2);
        if (sp[0] && sp[2]) {
            sp[1] = boomMirror(sp[0], 0, TRUE, FALSE);
            sp[3] = boomMirror(sp[2], 2, TRUE, FALSE);
            b->boomAnim[0] = b->boomAnim[1] = 0; b->boomAnim[2] = b->boomAnim[3] = 2;
            return;
        }
        for (u8 q = 0; q < 4; q++) if (sp[q]) { SPR_releaseSprite(sp[q]); sp[q] = NULL; }
    }
    sp[0] = boomMaster(0);
    if (!sp[0]) return;
    sp[1] = boomMirror(sp[0], 0, TRUE,  FALSE);
    sp[2] = boomMirror(sp[0], 0, FALSE, TRUE);
    sp[3] = boomMirror(sp[0], 0, TRUE,  TRUE);
    for (u8 q = 0; q < 4; q++) b->boomAnim[q] = 0;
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

static void chooseAttack(BaxterFly* b, Player* t, s16 camX) {
    u8 r = (u8)(random() % 100);
    faceTarget(b, t);
    if (r < 36) {                       // rafaga: a BXF_AIM_DX de la tortuga
        b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * BXF_AIM_DX), b->arenaL, b->arenaR);
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->tz  = (s16)(zCeil(b, b->tgy) < 84 ? zCeil(b, b->tgy) : 84);
        if (b->tz < 30) b->tz = 30;
        setState(b, BXF_APPROACH); b->phase = 0;           // phase 0 -> rafaga
    } else if (r < 62) {                // mano en el aire
        beamAirAim(b, t);
        setState(b, BXF_APPROACH); b->phase = 1;           // phase 1 -> mano aerea
    } else if (r < 80) {                // picada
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
    bulletsFreeAll(b);
    beamRelease(b);
    boomRelease(b);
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
    if (!canBeHit(b)) return FALSE;
    s16 hy = hairY(b);
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        s16 dl = (s16)(getPlayerY(p) - b->gy);
        if (dl > BXF_HIT_LANE || dl < -BXF_HIT_LANE) continue;
        if (!playerAttackHitsFlying(p, b->x, (s16)(hy - BXF_HIT_TOP), (s16)(hy + BXF_HIT_BOT), BXF_HALF_W)) continue;
        XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        s16 dmg = isPlayerSpecialAttack(p) ? 4 : (isPlayerJumpKicking(p) ? 2 : 1);
        b->hp = (s16)(b->hp - dmg);
        b->invuln = BXF_INVULN;
        beamRelease(b);
        if (b->hp <= 0) {
            b->hp = 0;
            addPlayerScore(p, 5);
            bossMusicDeath();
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
    if (b->state == BXF_INACTIVE || b->state == BXF_GONE) return;
    b->camX = camX;
    b->arenaL = (s16)(camX + 44); b->arenaR = (s16)(camX + BXF_SCR_W - 44);
    if (b->invuln) { b->invuln--; b->blink = (u8)((b->invuln & 2) ? 2 : 0); } else b->blink = 0;
    b->timer++;
    Player* t = targetPlayer(b, pls, nPl);

    takeHits(b, pls, nPl);

    switch (b->state) {
    case BXF_ENTER: {
        setAnim(b, BXF_ANIM_FLY, (u8)((b->timer >> 2) % BXF_N_FLY));
        if (moveToward(b, 3, 1, 1)) goFly(b, camX);
        break;
    }
    case BXF_FLY: {
        setAnim(b, BXF_ANIM_FLY, (u8)((b->timer >> 2) % BXF_N_FLY));
        if (b->tx != b->x) b->dir = (b->tx > b->x) ? 1 : -1;
        bool arrived = moveToward(b, BXF_SPEED_X, 1, BXF_SPEED_G);
        if (b->atkT) b->atkT--;
        // el vuelo de lado a lado no se queda quieto: al llegar se elige otro punto
        if (arrived) {
            b->tx  = (s16)(b->arenaL + (s16)(random() % (b->arenaR - b->arenaL)));
            b->tz  = (s16)(BXF_FLY_Z_LO + (s16)(random() % (BXF_FLY_Z_HI - BXF_FLY_Z_LO)));
            if (b->tz > zCeil(b, b->tgy)) b->tz = zCeil(b, b->tgy);
            if (b->tz < 20) b->tz = 20;
        }
        if (b->atkT == 0) chooseAttack(b, t, camX);
        break;
    }
    case BXF_APPROACH: {
        // va al punto del ataque (rapido) y, al llegar, arranca
        faceTarget(b, t);
        if (b->phase == 1) beamAirAim(b, t);
        else if (b->phase == 0) {
            b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * BXF_AIM_DX), b->arenaL, b->arenaR);
            b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        } else {
            b->tx  = xclamp((s16)(getPlayerHurtCX(t) - b->dir * (b->phase == 2 ? 70 : 100)), b->arenaL, b->arenaR);
            b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        }
        setAnim(b, (b->phase == 1) ? BXF_ANIM_BEAMA : ((b->phase >= 2) ? BXF_ANIM_DIVE : BXF_ANIM_FIRE),
                (b->phase == 0) ? 0 : (u8)((b->timer >> 3) & 1));
        bool arrived = moveToward(b, 3, 3, 2);
        if (arrived || b->timer > 150) {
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
        setAnim(b, BXF_ANIM_FIRE, (u8)(1 + ((b->timer >> 2) % (BXF_N_FIRE - 1))));
        if ((b->timer % 7) == 3 && b->step) { fireBullet(b, TRUE); b->step--; }
        if (b->step == 0 && b->timer > 90) { goFly(b, camX); b->atkT = (u16)(80 + random() % 60); }
        break;
    }
    case BXF_DIVE: {                 // baja a tiro y tira rasantes
        faceTarget(b, t);
        setAnim(b, BXF_ANIM_SHOOTG, (u8)((b->timer >> 3) & 1));
        b->tgy = xclamp(getPlayerY(t), b->laneMin, b->laneMax);
        b->gy  = stepTo(b->gy, b->tgy, 1);
        if (b->timer == 20 || b->timer == 40 || b->timer == 60) fireBullet(b, FALSE);
        if (b->timer > 80) goFly(b, camX);
        break;
    }
    case BXF_BEAM_AIR: {             // carga, mano diagonal, se retira
        beamAirAim(b, t);
        if (b->timer < 24) {                      // cargando: mantiene el punto
            b->tx = (s16)(b->x); b->tgy = b->gy;
            setAnim(b, BXF_ANIM_BEAMA, (u8)((b->timer >> 3) & 1));
        } else {
            if (b->timer == 24) { XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH2, 3, TRUE, FALSE); }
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
            if ((b->timer % 8) == 0) { fireBullet(b, FALSE); b->step--; }
        } else {
            setAnim(b, BXF_ANIM_WALK, (u8)((b->timer >> 3) % BXF_N_WALK));
        }
        if (b->atkT) b->atkT--;
        if (!b->step && b->timer > 40 && xabs(dyl) < 12 && xabs(dx) < 150 && (b->timer % 50) == 0) {
            if ((random() & 3) < 2) { setState(b, BXF_BEAM_GND); break; }
            b->step = 4;
        }
        if (b->atkT == 0) { b->tz = 70; b->tx = b->x; b->tgy = b->gy; setState(b, BXF_GETUP); b->phase = 1; }   // despega
        break;
    }
    case BXF_BEAM_GND: {
        faceTarget(b, t);
        if (b->timer < 24) {
            setAnim(b, BXF_ANIM_BEAMG, (u8)(b->timer / 8));
        } else {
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
            if (b->z > 8) goFly(b, camX); else { setState(b, BXF_WALK); b->atkT = 120; }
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
        b->z = stepTo(b->z, b->tz, 2);
        if (b->z == b->tz) { goFly(b, camX); b->atkT = (u16)(60 + random() % 40); }
        break;
    }
    case BXF_DEAD: {
        // tirado parpadeando y despues la explosion
        if (b->timer < 50) {
            b->blink = (u8)((b->timer & 4) ? 2 : 0);
        } else if (b->timer == 50) {
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
            boomCreate(b);
            b->boomT = 0;
            sfxBoom(15);
            for (u8 q = 0; q < 2; q++) if (b->shSpr[q]) SPR_setVisibility(b->shSpr[q], HIDDEN);
        } else {
            u16 f = (u16)(b->boomT / BXF_BOOM_TICKS);
            if (f >= BXF_BOOM_FRAMES) { boomRelease(b); setState(b, BXF_GONE); break; }
            for (u8 q = 0; q < 4; q++) {
                if (!b->boom[q]) continue;
                SPR_setAnimAndFrame(b->boom[q], b->boomAnim[q], (s16)f);
                SPR_setPosition(b->boom[q], (s16)(b->x - 64 - camX + (q & 1) * 64),
                                (s16)(b->gy - 36 - 64 - stageCamY + (q >> 1) * 64));
                SPR_setDepth(b->boom[q], (s16)(-(b->gy) - 4));
            }
            b->boomT++;
        }
        break;
    }
    default: break;
    }

    bulletsUpdate(b, pls, nPl, camX);
    if (b->state != BXF_GONE && b->state != BXF_INACTIVE) {
        if (!(b->state == BXF_DEAD && b->timer >= 50)) place(b, camX);
        if (b->beamKind) beamShow(b, b->beamKind, b->beamF, camX);   // sigue al cuerpo
    }
}
