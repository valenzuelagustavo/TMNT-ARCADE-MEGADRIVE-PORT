#include "mouser_boss.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "difficulty.h"
#include "boss_flash.h"
#include "audio.h"           // baxter_hit_sfx, hit_turtles, boss_scream_rocksteady_vo
#include "enemy.h"           // sprVramFits
#include "stage_level.h"     // stageCamY, stageWalkTopAt
#include "sfx_mix.h"
#include "boss_vo.h"
#include "chars.h"           // jump_shadow
#include "baxter.h"          // baxterRatSpawnLeap, baxterRatBusyCount
#include "baxter_boom.h"     // baxBoomStartDef
#include "level3_1.h"        // sewer_mouser, sewer_mouser_boom (los Mousers)
#include "level3_1_far.h"      // (30/11) sprites mudados a FAR
#include "level5_1_far.h"    // mouser_boss, mouser_fire, mouser_boom (rescomp)

// ===========================================================================
// JEFE MOUSER -- ver mouser_boss.h
// ===========================================================================
// Coordenadas: x = centro del cuerpo (mundo), gy = lane (pies), z = altura de los pies sobre la lane.
// La hoja (celdas de 104x104, mira a la IZQUIERDA) tiene los pies en la fila MB_FLOOR de la celda y el
// centro del cuerpo en la columna MB_CX; mirando a la derecha se espeja (la celda es casi simetrica).
// ===========================================================================
#define MB_SCR_W       320
#define MB_CW          104
#define MB_CX           52
#define MB_FLOOR       100

#define MB_ANIM_WALK     0
#define MB_ANIM_FIRE     1
#define MB_ANIM_MOUTH    2
#define MB_ANIM_HURT     3
#define MB_ANIM_LEAP     4
#define MB_ANIM_DOWN     5

#define MB_HALF_W       26      // hurtbox: media anchura
#define MB_BODY_H       86      // ... alto sobre los pies
#define MB_HIT_TOL      16      // lane: |y tortuga - gy|
#define MB_INVULN       14      // cuadros sin recibir golpes despues de uno
#define MB_COMBO_T      80      // (22/11b) 2 golpes seguidos dentro de esto: en vez de quedar golpeado SALTA (no se lo traba)
#define MB_HURT_T       14
#define MB_WALK_Q        1      // px por cuadro
#define MB_STOP_DX      64      // camina hacia la tortuga hasta quedar a esto
#define MB_ENTER_SPEED   2
#define MB_MOUTH_DX     34      // de la boca al centro del cuerpo
#define MB_MOUTH_Z      56      // altura de la boca
#define MB_FIRE_SPEED    6      // bola de fuego: px por cuadro (rapida)
#define MB_FIRE_DMG      2
#define MB_FIRE_T0      12      // cuadro 0 de la fila (abre la boca)
#define MB_FIRE_T1      20      // cuadro 1 (chispa); a los 20 sale la bola y empieza el cuadro 2
#define MB_FIRE_T2      46      // vuelve a cerrar
#define MB_FIRE_END     58
#define MB_SPAWN_OPEN   16      // boca abierta antes del primer Mouser
#define MB_SPAWN_GAP     8      // cuadros entre un Mouser y el siguiente
#define MB_SPAWN_CLOSE  24      // despues del ultimo
#define MB_LEAP_T       34
#define MB_LEAP_H       46      // altura maxima del salto
#define MB_LEAP_MAXDX  150
#define MB_LEAP_DMG      2
#define MB_LEAP_HIT_DX  34
#define MB_LEAP_HIT_DY  18
#define MB_DEAD_STRIDE  22      // cuadros entre una explosion y la siguiente
#define MB_DEAD_BOOMS    5
#define MB_DEAD_HIDE    96      // el cuerpo desaparece detras de la ultima explosion
#define MB_DEAD_END    124
#define MB_ARENA_PAD    36

static BossFlash mbFlash;
static u16 mbPalBurn[16];

static s16 xabs(s16 v) { return (v < 0) ? (s16)-v : v; }
static s16 xclamp(s16 v, s16 a, s16 c) { return (v < a) ? a : ((v > c) ? c : v); }

static s16 laneMinV, laneMaxV;   // las dos instancias comparten el rango de lanes

static const s16 boomOff[MB_DEAD_BOOMS][2] = { {0, -30}, {-26, -8}, {24, -26}, {-8, -48}, {16, -4} };
static const u8 walkPat[4] = { 0, 1, 2, 1 };

// ---------------------------------------------------------------------------
// Sprites
// ---------------------------------------------------------------------------
static void setAnim(MouserBoss* b, u8 anim, u8 frame) {
    if (!b->spr) return;
    if (b->anim == anim && b->frame == frame) return;
    SPR_setAnimAndFrame(b->spr, anim, frame);
    b->anim = anim; b->frame = frame;
}

// (23/11) Sombra del salto: la MISMA elipse con dithering del piso (mouser_jump_shadow, generada por gen_mouser_boss.py con
// el mismo alto y ancho), que se achica con la altura (4 tamanos) como la de las tortugas. Antes se usaba el ovalo gris
// de las tortugas (2 sprites), que cambiaba de forma respecto de la del piso. Una sola, centrada en el cuerpo.
#define MB_SH_FRAMES   4
#define MB_SH_W        88
static void shadowPlace(MouserBoss* b, s16 camX, bool show) {
    Sprite** sp = &b->shSpr[0];
    if (!show) { if (*sp) SPR_setVisibility(*sp, HIDDEN); return; }
    if (!*sp) {
        *sp = SPR_addSprite(&mouser_jump_shadow, -96, -96, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!*sp) return;
        SPR_setAutoAnimation(*sp, FALSE);
        SPR_setFrame(*sp, 0);
    }
    SPR_setVisibility(*sp, VISIBLE);
    s16 k = (s16)((b->z * (MB_SH_FRAMES - 1)) / MB_LEAP_H);
    if (k < 0) k = 0;
    if (k > MB_SH_FRAMES - 1) k = MB_SH_FRAMES - 1;
    SPR_setFrame(*sp, k);
    SPR_setPosition(*sp, (s16)(b->x - camX - MB_SH_W / 2), (s16)(b->gy - stageCamY - 4));
    SPR_setDepth(*sp, (s16)(-(b->gy) + 1));
}

static void place(MouserBoss* b, s16 camX) {
    if (!b->spr) return;
    SPR_setHFlip(b->spr, b->dir > 0);
    SPR_setPosition(b->spr, (s16)(b->x - camX - MB_CX), (s16)(b->gy - b->z - stageCamY - MB_FLOOR));
    SPR_setDepth(b->spr, (s16)(-(b->gy)));
    SPR_setVisibility(b->spr, (b->blink & 2) ? HIDDEN : VISIBLE);
    shadowPlace(b, camX, b->z > 2 && b->state != MB_DEAD);
}

// ---------------------------------------------------------------------------
// Bolas de fuego
// ---------------------------------------------------------------------------
static void fireFree(MbFire* f) {
    if (f->spr) { SPR_releaseSprite(f->spr); f->spr = NULL; }
    f->active = 0;
}

static void fireSpawn(MouserBoss* b) {
    for (u8 i = 0; i < MB_FIREBALLS; i++) {
        MbFire* f = &b->fire[i];
        if (f->active) continue;
        if (!f->spr) {
            f->spr = SPR_addSprite(&mouser_fire, -64, -64, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!f->spr) return;
            SPR_setAutoAnimation(f->spr, FALSE);
        }
        f->active = 1; f->hit = 0; f->tick = 0;
        f->dir = b->dir;
        f->x = (s16)(b->x + b->dir * MB_MOUTH_DX);
        f->gy = b->gy;
        f->z = MB_MOUTH_Z;
        SPR_setFrame(f->spr, 0);
        SPR_setHFlip(f->spr, b->dir > 0);          // la hoja mira a la izquierda
        sfxBebopGun(12);
        return;
    }
}

static void firesUpdate(MouserBoss* b, Player** pls, u8 nPl, s16 camX) {
    for (u8 i = 0; i < MB_FIREBALLS; i++) {
        MbFire* f = &b->fire[i];
        if (!f->active) continue;
        f->x = (s16)(f->x + f->dir * MB_FIRE_SPEED);
        if (f->x < camX - 24 || f->x > camX + MB_SCR_W + 24) { fireFree(f); continue; }
        f->tick++;
        if (f->spr) SPR_setFrame(f->spr, (f->tick >> 1) & 1);
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !playerCanBeHitAir(p)) continue;
            s16 dy = (s16)(getPlayerY(p) - f->gy);
            if (dy < -14 || dy > 14) continue;
            if (xabs((s16)(getPlayerHurtCX(p) - f->x)) > 16) continue;
            if (xabs((s16)(f->z - (getPlayerJumpZ(p) + 24))) > 36) continue;
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerBurnHit(p, f->x, MB_FIRE_DMG);
            fireFree(f);
            break;
        }
        if (!f->active) continue;
        if (f->spr) {
            SPR_setPosition(f->spr, (s16)(f->x - camX - 16), (s16)(f->gy - f->z - stageCamY - 16));   // 32x32, centro del dibujo
            SPR_setDepth(f->spr, (s16)(-(f->gy) - 2));
        }
    }
}

static void firesFreeAll(MouserBoss* b) {
    for (u8 i = 0; i < MB_FIREBALLS; i++) fireFree(&b->fire[i]);
}

// ---------------------------------------------------------------------------
// IA
// ---------------------------------------------------------------------------
static void setState(MouserBoss* b, MbState s) {
    b->state = s; b->timer = 0; b->phase = 0; b->step = 0; b->hitMask = 0;
}

// jefe 0: la tortuga mas cercana; jefe 1: la segunda mas cercana (si hay), asi no van los dos a la misma
static Player* pickTarget(MouserBoss* b, Player** pls, u8 nPl) {
    s8 best = -1, second = -1; s16 bd = 0x7FFF, sd = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = xabs((s16)(getPlayerHurtCX(pls[k]) - b->x));
        if (d < bd) { second = best; sd = bd; best = (s8)k; bd = d; }
        else if (d < sd) { second = (s8)k; sd = d; }
    }
    s8 pick = (b->id && second >= 0) ? second : best;
    b->target = pick;
    return (pick >= 0) ? pls[(u8)pick] : pls[0];
}

static void faceTarget(MouserBoss* b, Player* t) {
    s16 dx = (s16)(getPlayerHurtCX(t) - b->x);
    if (dx > 6) b->dir = 1; else if (dx < -6) b->dir = -1;
}

static void startWalk(MouserBoss* b, u16 cooldown) {
    setState(b, MB_WALK);
    b->atkT = diffCooldown(cooldown);
}

// (23/11) Con dos jefes, solo UNO a la vez puede soltar Mousers, y solo si no queda ninguno vivo (ni explotando): el otro
// espera a que se hayan matado todos. spawner = el jefe que esta en MB_SPAWN (o lo acaba de elegir).
static const MouserBoss* spawner = NULL;
static bool mousersLocked(const MouserBoss* b) {
    if (baxterRatBusyCount() > 0) return TRUE;
    return (spawner && spawner != b && spawner->state == MB_SPAWN);
}

static void chooseAttack(MouserBoss* b, Player* t) {
    s16 dx = xabs((s16)(getPlayerHurtCX(t) - b->x));
    u8 r = (u8)(random() % 100), atk;      // 0 fuego, 1 mousers, 2 salto
    if (dx > 120) atk = (r < 45) ? 0 : ((r < 70) ? 1 : 2);
    else          atk = (r < 25) ? 0 : ((r < 50) ? 1 : 2);
    if (atk == b->lastAtk) atk = (u8)((atk + 1) % 3);
    if (atk == 1 && mousersLocked(b)) atk = (u8)((b->lastAtk == 0) ? 2 : 0);   // ya hay Mousers (o los esta soltando el otro): otra cosa
    if (atk == 1) spawner = b;
    b->lastAtk = atk;
    faceTarget(b, t);
    if (atk == 0)      setState(b, MB_FIRE);
    else if (atk == 1) setState(b, MB_SPAWN);
    else               setState(b, MB_LEAP);
}

static bool canBeHit(const MouserBoss* b) {
    switch (b->state) {
        case MB_WALK: case MB_FIRE: case MB_SPAWN: case MB_HURT: return b->invuln == 0;
        default: return FALSE;
    }
}

// Golpes de las tortugas. TRUE si lo mato.
static bool takeHits(MouserBoss* b, Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++)
        if (!isPlayerJumpKicking(pls[k])) b->kickLock &= (u8)~(1 << k);
    if (!canBeHit(b)) return FALSE;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        bool kick = isPlayerJumpKicking(p);
        if (kick && (b->kickLock & (1 << k))) continue;
        if (!playerAttackHitsBoss(p, b->x, b->gy, MB_HALF_W, MB_BODY_H, MB_HIT_TOL, MB_HIT_TOL)) continue;
        // el mismo sonido que al golpear a Baxter en su nave
        XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        s16 dmg = isPlayerSpecialAttack(p) ? 4 : (isPlayerJumpKicking(p) ? 2 : 1);
        b->hp = (s16)(b->hp - CHEAT_DMG(dmg));   // (30/11) codigo de prueba
        if (kick) b->kickLock |= (u8)(1 << k);
        b->invuln = MB_INVULN;
        if (b->hp <= 0) {
            b->hp = 0;
            addPlayerScore(p, 5);
            bossMusicDeath();
            XGM2_playPCMEx(boss_scream_rocksteady_vo, sizeof(boss_scream_rocksteady_vo),
                           SOUND_PCM_CH2, 15, TRUE, FALSE);
            firesFreeAll(b);
            b->z = 0;
            setState(b, MB_DEAD);
            return TRUE;
        }
        // (22/11b) el 1er golpe lo deja golpeado; el 2do dentro de MB_COMBO_T lo hace saltar (como su ataque), asi no se
        // lo puede trabar golpeandolo sin parar.
        bool streak = (b->hitT > 0);
        b->hitT = MB_COMBO_T;
        if (streak) {
            b->hitT = 0;
            b->lastAtk = 2;
            setState(b, MB_LEAP);
        } else {
            b->dir = (getPlayerHurtCX(p) >= b->x) ? 1 : -1;
            setState(b, MB_HURT);
        }
        return FALSE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------
void mbInit(MouserBoss* b, u8 id) {
    memset(b, 0, sizeof(MouserBoss));
    b->state = MB_INACTIVE;
    b->id = id;
    b->dir = -1;
    b->target = -1;
    b->anim = b->frame = 0xFF;
    b->lastAtk = 3;
    spawner = NULL;                       // (23/11)
    b->maxHp = diffBossHp(MB_HP);
    b->hp = b->maxHp;
    diffBossTrack(&b->hp);
}

bool mbVramFits(void) {
    return sprVramFits((u16)(mouser_boss.maxNumTile + MB_VRAM_RESERVE)) &&
           SPR_getFreeVRAM() >= (u16)(mouser_boss.maxNumTile + MB_VRAM_RESERVE);
}

void mbPaletteLoad(void) {
    PAL_setPalette(PAL2, mouser_boss.palette->data, DMA);
    PAL_setPalette(PAL3, sewer_mouser.palette->data, DMA);      // los Mousers que salen de la boca
    bossFlashBurn(mouser_boss.palette->data, mbPalBurn);
    bossFlashReset(&mbFlash);
}

void mbFlashUpdate(const MouserBoss* b, u8 n) {
    const MouserBoss* low = NULL;
    for (u8 i = 0; i < n; i++) {
        if (b[i].state == MB_INACTIVE || b[i].state == MB_GONE || b[i].state == MB_DEAD) continue;
        if (!low || (s32)b[i].hp * low->maxHp < (s32)low->hp * b[i].maxHp) low = &b[i];
    }
    if (!low) return;
    if (bossFlashStep(&mbFlash, low->hp, low->maxHp))
        PAL_setPalette(PAL2, mbFlash.on ? mbPalBurn : mouser_boss.palette->data, DMA_QUEUE);
}

void mbSpawn(MouserBoss* b, s16 camX, s16 laneMin, s16 laneMax, s8 side, s16 lane) {
    laneMinV = laneMin; laneMaxV = laneMax;
    b->spr = SPR_addSprite(&mouser_boss, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (b->spr) SPR_setAutoAnimation(b->spr, FALSE);
    b->gy  = xclamp(lane, laneMin, laneMax);
    b->z   = 0;
    b->x   = (side > 0) ? (s16)(camX + MB_SCR_W + MB_CW / 2) : (s16)(camX - MB_CW / 2);
    b->tx  = (side > 0) ? (s16)(camX + MB_SCR_W - 70) : (s16)(camX + 70);
    b->dir = (s8)-side;
    b->anim = b->frame = 0xFF;
    setState(b, MB_ENTER);
    setAnim(b, MB_ANIM_WALK, 0);
    place(b, camX);
}

bool mbIsDying(const MouserBoss* b) { return b->state == MB_DEAD || b->state == MB_GONE; }
bool mbIsGone(const MouserBoss* b)  { return b->state == MB_GONE; }

void mbRelease(MouserBoss* b) {
    firesFreeAll(b);
    for (u8 q = 0; q < 2; q++) if (b->shSpr[q]) { SPR_releaseSprite(b->shSpr[q]); b->shSpr[q] = NULL; }
    if (b->spr) { SPR_releaseSprite(b->spr); b->spr = NULL; }
    b->state = MB_INACTIVE;
}

void mbUpdate(MouserBoss* b, Player** pls, u8 nPl, s16 camX) {
    if (b->state == MB_INACTIVE || b->state == MB_GONE) return;
    if (b->invuln) { b->invuln--; b->blink = (u8)((b->invuln & 2) ? 2 : 0); } else b->blink = 0;
    if (b->hitT) b->hitT--;
    switch (b->state) { case MB_WALK: case MB_FIRE: case MB_SPAWN: case MB_LEAP: case MB_HURT: cpuAllyTarget(b->x, b->gy, 0); break; default: break; }   // (03/12) co-op CPU
    b->timer++;
    if (!b->spr && b->state != MB_DEAD && sprVramFits(mouser_boss.maxNumTile)) {    // no habia VRAM al salir: reintenta
        b->spr = SPR_addSprite(&mouser_boss, -128, -128, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (b->spr) { SPR_setAutoAnimation(b->spr, FALSE); b->anim = b->frame = 0xFF; }
    }
    Player* t = pickTarget(b, pls, nPl);
    s16 arenaL = (s16)(camX + MB_ARENA_PAD), arenaR = (s16)(camX + MB_SCR_W - MB_ARENA_PAD);

    takeHits(b, pls, nPl);
    firesUpdate(b, pls, nPl, camX);

    switch (b->state) {
    case MB_ENTER: {
        setAnim(b, MB_ANIM_WALK, walkPat[(b->timer >> 3) & 3]);
        b->x = (s16)(b->x + ((b->tx > b->x) ? MB_ENTER_SPEED : -MB_ENTER_SPEED));
        if (xabs((s16)(b->tx - b->x)) <= MB_ENTER_SPEED) {
            b->x = b->tx;
            startWalk(b, 40);
        }
        break;
    }
    case MB_WALK: {
        faceTarget(b, t);
        s16 dx = (s16)(getPlayerHurtCX(t) - b->x);
        s16 dy = (s16)(getPlayerY(t) - b->gy);
        bool moved = FALSE;
        if (xabs(dx) > MB_STOP_DX) { b->x = (s16)(b->x + ((dx > 0) ? MB_WALK_Q : -MB_WALK_Q)); moved = TRUE; }
        // (23/11) 1 px por cuadro como en X (antes cada 2 cuadros): a la mitad de velocidad los pies patinaban en el lugar
        if (dy > 4)       { b->gy++; moved = TRUE; }
        else if (dy < -4) { b->gy--; moved = TRUE; }
        b->x  = xclamp(b->x, arenaL, arenaR);
        b->gy = xclamp(b->gy, laneMinV, laneMaxV);
        setAnim(b, MB_ANIM_WALK, moved ? walkPat[(b->timer >> 3) & 3] : 0);
        if (b->atkT) b->atkT--;
        else chooseAttack(b, t);
        break;
    }
    case MB_FIRE: {
        if (b->phase == 0) {                        // se alinea con la tortuga y la mira
            faceTarget(b, t);
            s16 dy = (s16)(getPlayerY(t) - b->gy);
            if (dy > 3) b->gy = (s16)(b->gy + 2); else if (dy < -3) b->gy = (s16)(b->gy - 2);
            b->gy = xclamp(b->gy, laneMinV, laneMaxV);
            setAnim(b, MB_ANIM_WALK, walkPat[(b->timer >> 3) & 3]);
            if (xabs(dy) <= 4 || b->timer > 40) { b->phase = 1; b->timer = 0; }
            break;
        }
        u16 tm = b->timer;
        u8 fr = (tm < MB_FIRE_T0) ? 0 : ((tm < MB_FIRE_T1) ? 1 : ((tm < MB_FIRE_T2) ? 2 : 0));
        setAnim(b, MB_ANIM_FIRE, fr);
        if (tm == MB_FIRE_T1) fireSpawn(b);
        if (tm >= MB_FIRE_END) startWalk(b, 55);
        break;
    }
    case MB_SPAWN: {
        faceTarget(b, t);
        u16 tm = b->timer;
        u16 tEnd = (u16)(MB_SPAWN_OPEN + MB_SPAWN_GAP * MB_MOUSERS);
        u8 fr = (tm < MB_SPAWN_OPEN - 4) ? 0 : ((tm < tEnd + 8) ? (u8)(1 + ((tm >> 3) & 1)) : 0);
        setAnim(b, MB_ANIM_MOUTH, fr);
        if (tm >= MB_SPAWN_OPEN && b->step < MB_MOUSERS && ((tm - MB_SPAWN_OPEN) % MB_SPAWN_GAP) == 0) {
            b->step++;
            s16 lane = xclamp((s16)(b->gy + (s16)(random() % 21) - 10), laneMinV, laneMaxV);
            baxterRatSpawnLeap(&sewer_mouser, &sewer_mouser_boom, (s16)(b->x + b->dir * MB_MOUTH_DX), lane,
                               MB_MOUTH_Z, b->dir, (u16)(560 + (random() % 5) * 64));
        }
        if (tm >= tEnd + MB_SPAWN_CLOSE) startWalk(b, 60);
        break;
    }
    case MB_LEAP: {
        setAnim(b, MB_ANIM_LEAP, 0);
        u16 tm = b->timer;
        if (tm == 1) {                              // despega hacia donde esta la tortuga
            faceTarget(b, t);
            b->x0 = b->x; b->gy0 = b->gy;
            s16 dx = xclamp((s16)(getPlayerHurtCX(t) - b->x), -MB_LEAP_MAXDX, MB_LEAP_MAXDX);
            b->tx  = xclamp((s16)(b->x + dx), arenaL, arenaR);
            b->tgy = xclamp(getPlayerY(t), laneMinV, laneMaxV);
        }
        if (tm >= 1) {
            s16 e = (s16)(tm - 1);
            if (e > MB_LEAP_T) e = MB_LEAP_T;
            b->x  = (s16)(b->x0 + (s16)(((s32)(b->tx - b->x0) * e) / MB_LEAP_T));
            b->gy = (s16)(b->gy0 + (s16)(((s32)(b->tgy - b->gy0) * e) / MB_LEAP_T));
            b->z  = (s16)(((s32)4 * MB_LEAP_H * e * (MB_LEAP_T - e)) / ((s32)MB_LEAP_T * MB_LEAP_T));
            if (e >= 6 && e <= MB_LEAP_T - 2) {     // en el aire pega
                for (u8 k = 0; k < nPl; k++) {
                    Player* p = pls[k];
                    if (b->hitMask & (1 << k)) continue;
                    if (isPlayerGameOver(p) || !playerCanBeHit(p)) continue;
                    if (xabs((s16)(getPlayerHurtCX(p) - b->x)) > MB_LEAP_HIT_DX) continue;
                    if (xabs((s16)(getPlayerY(p) - b->gy)) > MB_LEAP_HIT_DY) continue;
                    b->hitMask |= (u8)(1 << k);
                    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                    playerHitBarsFly(p, b->x, MB_LEAP_DMG);
                }
            }
            if (e >= MB_LEAP_T) { b->z = 0; startWalk(b, 30); }
        }
        break;
    }
    case MB_HURT: {
        setAnim(b, MB_ANIM_HURT, 0);
        if (b->timer >= MB_HURT_T) startWalk(b, 22);
        break;
    }
    case MB_DEAD: {
        setAnim(b, MB_ANIM_DOWN, 0);
        u16 tm = b->timer;
        u16 base = (u16)(b->id * 9);
        if (tm >= base && ((tm - base) % MB_DEAD_STRIDE) == 0) {
            u8 i = (u8)((tm - base) / MB_DEAD_STRIDE);
            if (i < MB_DEAD_BOOMS) {
                sfxBoom(15);
                baxBoomStartDef(&mouser_boom, (s16)(b->x + boomOff[i][0]), (s16)(b->gy + boomOff[i][1]),
                                PAL2, camX, stageCamY);
            }
        }
        if (tm >= MB_DEAD_HIDE) b->blink = 2;       // detras de la ultima explosion
        if (tm >= MB_DEAD_END) {
            if (b->spr) { SPR_releaseSprite(b->spr); b->spr = NULL; }
            for (u8 q = 0; q < 2; q++) if (b->shSpr[q]) { SPR_releaseSprite(b->shSpr[q]); b->shSpr[q] = NULL; }
            b->state = MB_GONE;
            return;
        }
        break;
    }
    default: break;
    }
    place(b, camX);
}
