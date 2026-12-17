#include "slash_boss.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "cpu_ally.h"
#include "difficulty.h"
#include "boss_flash.h"
#include "audio.h"           // boss_hit, hit_turtles, mouser_hit_sfx
#include "enemy.h"           // sprVramFits
#include "stage_level.h"     // stageCamY, stageWalkTopAt
#include "sfx_mix.h"
#include "boss_vo.h"         // bossMusicDeath
#include "scenes.h"          // playMusicVol
#include "level3_1_far.h"    // slash_boss, slash_grenade, sewer_explosao

// ===========================================================================
// SLASH -- ver slash_boss.h
// ===========================================================================
// x = centro del cuerpo (mundo), gy = carril (pies), z = altura de los pies sobre el carril. Las celdas son de 104x104,
// miran a la DERECHA (se espeja con dir < 0) y cada fila tiene los pies en una fila distinta de la celda (SL_FEET).
// ===========================================================================
#define SL_SCR_W        320
#define SL_CX            52

#define SL_ANIM_EMERGE    0
#define SL_ANIM_IDLE      1
#define SL_ANIM_SWORD     2
#define SL_ANIM_ARM       3
#define SL_ANIM_BALL      4
#define SL_ANIM_WALK      5
#define SL_ANIM_BLOCK     6
#define SL_ANIM_HURT      7

static const u8 SL_FEET[8]   = { 100, 96, 96, 90, 74, 87, 88, 88 };
static const u8 idlePat[4]   = { 0, 1, 2, 1 };

// ---- cuerpo ----
#define SL_HALF_W       24      // hurtbox: media anchura
#define SL_BODY_H       80
#define SL_HIT_TOL      16      // carril: |y tortuga - gy|
#define SL_INVULN       12      // cuadros sin recibir golpes despues de uno
#define SL_COMBO_T      80      // 2 golpes seguidos dentro de esto: huye rodando (no se lo traba)
#define SL_HURT_T       16
#define SL_BLOCK_T      26
#define SL_BLOCK_CD    130      // entre un bloqueo y el siguiente se lo puede golpear de verdad
#define SL_BLOCK_PCT    45
#define SL_ARENA_PAD    44      // margen de la pantalla donde se mueve
// ---- entrada ----
#define SL_SWIM_SPEED    2
#define SL_EMERGE_T     14
#define SL_LEAP_T       46      // el salto del agua a la plataforma
#define SL_LEAP_H       70
// ---- caminar: 4 cuadros de 10 tics; avanza 3 de cada 5 cuadros (~0,6 px) para que no patine ----
#define SL_WALK_TICK    10
#define SL_STOP_DX      54
// ---- espada ----
#define SL_SWORD_WIND   18      // cuadro 0 (aviso)
#define SL_SWORD_HIT0   18      // cuadro 1: tajo
#define SL_SWORD_HIT1   24      // cuadro 2
#define SL_SWORD_END    40
#define SL_SWORD_REACH  76
#define SL_SWORD_BACK   10
#define SL_SWORD_DMG     2
// ---- brazo ----
#define SL_ARM_WIND     12
#define SL_ARM_HIT0     12
#define SL_ARM_HIT1     18
#define SL_ARM_END      30
#define SL_ARM_REACH    58
#define SL_ARM_BACK     20
#define SL_ARM_DMG       1
// ---- bola rodante ----
#define SL_ROLL_WIND_T  48      // (05/12) antes 22: gira un buen rato EN EL LUGAR (mas rapido a la mitad) antes de salir
#define SL_ROLL_SPEED    5
#define SL_ROLL_DMG      2
#define SL_ROLL_HIT_DX  30
#define SL_ROLL_HIT_DY  16
#define SL_ROLL_W_SEGS   4      // (05/12) rodada en W: 4 tramos diagonales (baja, sube, baja, sube) hasta el otro borde
#define SL_ROLL_W_MINDIST  72   // (06/12) antes 120: la plataforma mide 156 y la W casi nunca entraba; con 72 cada tramo mide >= 18 px
#define SL_ROLL_W_PRIO     75   // (06/12) % de veces que, si le toca la W y entra, la elige en vez de otro ataque (fuera del alcance de la espada)
#define SL_ROLL_W_MINH  24      // y si el carril es mas bajo que esto tampoco hay W
// ---- bola desde arriba ----
#define SL_DIVE_UP_T    22
#define SL_DIVE_UP_V     7
#define SL_DIVE_WAIT_T  64
#define SL_DIVE_FREEZE  16      // el final de la espera la sombra ya no sigue
#define SL_DIVE_FALL_V  10
#define SL_DIVE_TOP     170
#define SL_DIVE_DMG      2
#define SL_DIVE_HIT_DX  38
#define SL_DIVE_HIT_DY  18
#define SL_DIVE_SHAKE_T 18      // temblor de camara al caer (cuadros)
#define SL_DIVE_SHAKE_AMP 4     // px (stageShake normal: 3)
#define SL_LAND_T       22      // queda tirado en el piso: se lo puede golpear
// ---- granada ----
#define SL_GREN_CD     110
#define SL_GREN_WIND    20      // brazo en alto con la granada en la mano
#define SL_GREN_END     36
#define SL_GREN_T       44      // vuelo
#define SL_GREN_H       64      // altura del arco
#define SL_GREN_HAND_DX 31
#define SL_GREN_HAND_Z  60
#define SL_GREN_DMG      2
#define SL_GREN_RADIUS  30
#define SL_GREN_RDY     18
// ---- muerte ----
#define SL_DYING_T      72
#define SL_DYING_JUMP   40
#define SL_SINK_TICK     9
// ---- explosiones del agua ----
#define SL_EXPL_N        3
#define SL_EXPL_FRAMES   7
#define SL_EXPL_TICKS    4

typedef struct { Sprite* spr; s16 x, gy; u8 frame, tick, delay, on; } SlExpl;

static struct {
    SlState state;
    Sprite* spr;
    Sprite* shSpr[2];
    s16  x, gy, z;
    s8   dir;
    s16  hp, maxHp;
    s16  tx, tgy, x0, gy0;
    u16  timer, atkT, gCd, blockCd;
    u8   phase, hitMask, kickLock, invuln, hitT, blink, lastAtk, wRot;
    u8   invNoBlink;       // (07/12) la invulnerabilidad corta del BLOQUEO no hace parpadear el sprite (solo la de un golpe)
    u8   rollNext, rollW;          // (05/12) rodada: la proxima es en W / esta rodada es en W
    s16  rollX0, rollSeg, rollTop, rollH;
    u8   anim, frame;
    s16  laneMin, laneMax, waterLane, waterTop, midX, platLane, platL, platR, startX;
    bool silhouette;
    // granada
    struct { Sprite* spr; u8 on; s8 tgt; s16 x, gy, z, sx, sgy, sz, tx, tgy; u8 e, tick; } g;
    SlExpl ex[SL_EXPL_N];
} S;

// (15/12) "You're history, slimeballs!": al caer en la plataforma Slash dice la frase (voz en CH2, prio 15, como las frases de
// Bebop) con su globo (96x32, PAL1, la cola en x = 71) encima de la cabeza; el globo lo sigue mientras dura la voz.
#define SL_VO_RATE      6650    // Hz del WAV (XGM2 con halfRate)
#define SL_BUB_W        96
#define SL_BUB_H        32
#define SL_BUB_TAILX    71
#define SL_BUB_HEAD     62      // de los pies a la coronilla (el dibujo mide ~60; SL_BODY_H es la hurtbox)
#define SL_BUB_TAIL_IN   2      // la cola entra tanto en la cabeza
#define SL_BUB_MIN_Y    34      // debajo del HUD
#define SL_BUB_TAIL_T    6      // cuadros que sigue el globo despues de la voz
static Sprite* slBub;
static u16     slBubT, slBubLen;

static BossFlash slFlash;
static u16 slPalBurn[16];
static u16 slPalDark[16];
static bool slMusicDone;

static s16 xabs(s16 v) { return (v < 0) ? (s16)-v : v; }
static s16 xclamp(s16 v, s16 a, s16 c) { return (v < a) ? a : ((v > c) ? c : v); }

// ---------------------------------------------------------------------------
// Paleta: la silueta oscura de la entrada (nada bajo el agua) y la quemada del parpadeo
// ---------------------------------------------------------------------------
static void palBuild(void) {
    const u16* src = slash_boss.palette->data;
    slPalDark[0] = src[0];
    for (u8 i = 1; i < 16; i++) {
        u16 c = src[i];
        u16 r = (u16)((c & 0x00E) >> 2) << 1;
        u16 g = (u16)(((c >> 4) & 0xE) >> 2) << 1;
        u16 b = (u16)(((c >> 8) & 0xE) >> 2) << 1;
        b = (u16)(b + 2); if (b > 14) b = 14;
        slPalDark[i] = (u16)((b << 8) | (g << 4) | r);
    }
    bossFlashBurn(src, slPalBurn);
    bossFlashReset(&slFlash);
}

static void silhouette(bool on) {
    if (S.silhouette == on) return;
    S.silhouette = on;
    PAL_setPalette(PAL3, on ? slPalDark : slash_boss.palette->data, DMA);
}

// ---------------------------------------------------------------------------
// Sprites
// ---------------------------------------------------------------------------
static void setAnim(u8 anim, u8 frame) {
    if (!S.spr) return;
    if (S.anim == anim && S.frame == frame) return;
    SPR_setAnimAndFrame(S.spr, anim, frame);
    S.anim = anim; S.frame = frame;
}

// (04/12) UNA sola sombra: elipse negra con dithering total (slash_shadow, PAL3 indice 1), 4 tamanos que se achican con
// la altura. Antes eran dos ovalos grises de jump_shadow que se veian como una sombra doble.
#define SL_SH_W   64
#define SL_SH_H   16
static void shadowPlace(s16 camX, bool show, s8 fixedK) {
    if (!show) { if (S.shSpr[0]) SPR_setVisibility(S.shSpr[0], HIDDEN); return; }
    if (!S.shSpr[0]) {
        S.shSpr[0] = SPR_addSprite(&slash_shadow, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!S.shSpr[0]) return;
        SPR_setAutoAnimation(S.shSpr[0], FALSE);
    }
    s16 k = (fixedK >= 0) ? fixedK : (s16)((S.z * 3) / SL_DIVE_TOP);
    if (k < 0) k = 0;
    if (k > 3) k = 3;
    SPR_setFrame(S.shSpr[0], k);
    SPR_setVisibility(S.shSpr[0], VISIBLE);
    SPR_setPosition(S.shSpr[0], (s16)(S.x - camX - SL_SH_W / 2), (s16)(S.gy - stageCamY - SL_SH_H / 2));
    SPR_setDepth(S.shSpr[0], (s16)(-(S.gy) + 1));
}

static void shadowFree(void) {
    if (S.shSpr[0]) { SPR_releaseSprite(S.shSpr[0]); S.shSpr[0] = NULL; }
}

static void place(s16 camX, bool shadow, s8 shK) {
    if (S.spr) {
        SPR_setHFlip(S.spr, S.dir < 0);                       // la hoja mira a la derecha
        SPR_setPosition(S.spr, (s16)(S.x - camX - SL_CX), (s16)(S.gy - S.z - stageCamY - SL_FEET[S.anim & 7]));
        SPR_setDepth(S.spr, (s16)(-(S.gy)));
        bool hide = (S.blink & 2) || (S.state == SL_DIVE_WAIT) || (S.state == SL_DIVE_UP && S.z > 130);
        SPR_setVisibility(S.spr, hide ? HIDDEN : VISIBLE);
    }
    shadowPlace(camX, shadow, shK);
}

static void slBubFree(void) {
    if (slBub) { SPR_releaseSprite(slBub); slBub = NULL; }
    slBubLen = 0;
}

// Arranca la frase: la voz suena siempre; el globo solo si hay VRAM (48 tiles).
static void slSayStart(void) {
    XGM2_playPCMEx(youre_history_slimeballs_vo, sizeof(youre_history_slimeballs_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
    slBubFree();
    slBubT = 0;
    slBubLen = (u16)((sizeof(youre_history_slimeballs_vo) * (IS_PAL_SYSTEM ? 50 : 60)) / SL_VO_RATE + 1 + SL_BUB_TAIL_T);
    if (sprVramFits(LRES(youre_history_bubble)->maxNumTile)) {
        slBub = SPR_addSprite(LRES(youre_history_bubble), 0, 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        if (slBub) SPR_setDepth(slBub, SPR_MIN_DEPTH);
    }
}

static void slBubUpdate(s16 camX) {
    if (!slBub) return;
    if (++slBubT >= slBubLen || S.state == SL_DYING || S.state == SL_SINK) { slBubFree(); return; }   // muriendo: se va
    s16 bx = (s16)(S.x - camX - SL_BUB_TAILX);
    s16 by = (s16)(S.gy - S.z - stageCamY - SL_BUB_HEAD - SL_BUB_H + SL_BUB_TAIL_IN);
    if (bx < 0) bx = 0;
    if (bx > SL_SCR_W - SL_BUB_W) bx = (s16)(SL_SCR_W - SL_BUB_W);
    if (by < SL_BUB_MIN_Y) by = SL_BUB_MIN_Y;
    SPR_setPosition(slBub, bx, by);
}

// ---------------------------------------------------------------------------
// Explosiones en el agua (sewer_explosao, PAL2: la del nivel)
// ---------------------------------------------------------------------------
static void explFreeAll(void) {
    for (u8 i = 0; i < SL_EXPL_N; i++) {
        if (S.ex[i].spr) { SPR_releaseSprite(S.ex[i].spr); S.ex[i].spr = NULL; }
        S.ex[i].on = 0;
    }
}

static void explAdd(s16 x, s16 gy, u8 delay) {
    for (u8 i = 0; i < SL_EXPL_N; i++) {
        if (S.ex[i].on) continue;
        S.ex[i].on = 1; S.ex[i].x = x; S.ex[i].gy = gy;
        S.ex[i].frame = 0; S.ex[i].tick = 0; S.ex[i].delay = delay;
        return;
    }
}

static void explUpdate(s16 camX) {
    for (u8 i = 0; i < SL_EXPL_N; i++) {
        SlExpl* e = &S.ex[i];
        if (!e->on) continue;
        if (e->delay) { e->delay--; continue; }
        if (!e->spr) {
            if (!sprVramFits(sewer_explosao.maxNumTile)) { e->on = 0; continue; }
            e->spr = SPR_addSprite(&sewer_explosao, -32, -32, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
            if (!e->spr) { e->on = 0; continue; }
            SPR_setAutoAnimation(e->spr, FALSE);
            SPR_setAnimAndFrame(e->spr, 0, 0);
            e->frame = 0; e->tick = 0;
            if (i) sfxBoom(11);
        } else if (++e->tick >= SL_EXPL_TICKS) {
            e->tick = 0;
            if (++e->frame >= SL_EXPL_FRAMES) {
                SPR_releaseSprite(e->spr); e->spr = NULL; e->on = 0;
                continue;
            }
            SPR_setFrame(e->spr, e->frame);
        }
        SPR_setPosition(e->spr, (s16)(e->x - camX - 16), (s16)(e->gy - 20 - 16 - stageCamY));
        SPR_setDepth(e->spr, (s16)(-(e->gy) - 2));
    }
}

// ---------------------------------------------------------------------------
// Granada: sigue a la tortuga del agua hasta el final del vuelo (no se esquiva)
// ---------------------------------------------------------------------------
static bool inWater(const Player* p) {
    return !isPlayerGameOver(p) && getPlayerY(p) >= S.waterTop;
}

static void grenFree(void) {
    if (S.g.spr) { SPR_releaseSprite(S.g.spr); S.g.spr = NULL; }
    S.g.on = 0;
}

static void grenHandPos(s16* hx, s16* hz) {
    *hx = (s16)(S.x + S.dir * SL_GREN_HAND_DX);
    *hz = SL_GREN_HAND_Z;
}

static void grenDraw(s16 camX, s16 x, s16 gy, s16 z, u8 frame) {
    if (!S.g.spr) return;
    SPR_setFrame(S.g.spr, frame & 3);
    SPR_setPosition(S.g.spr, (s16)(x - camX - 8), (s16)(gy - z - stageCamY - 8));
    SPR_setDepth(S.g.spr, (s16)(-(gy) - 3));
}

static void grenShow(s16 camX) {                      // en la mano mientras levanta el brazo
    if (!S.g.spr) {
        if (!sprVramFits(slash_grenade.maxNumTile)) return;
        S.g.spr = SPR_addSprite(&slash_grenade, -32, -32, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!S.g.spr) return;
        SPR_setAutoAnimation(S.g.spr, FALSE);
    }
    s16 hx, hz; grenHandPos(&hx, &hz);
    grenDraw(camX, hx, S.gy, hz, 0);
}

static void grenLaunch(Player** pls, u8 nPl) {
    s8 pick = -1;
    for (u8 j = 1; j <= nPl; j++) {                    // rota entre las tortugas que estan en el agua
        u8 k = (u8)((S.wRot + j) % nPl);
        if (inWater(pls[k])) { pick = (s8)k; break; }
    }
    if (pick < 0) { grenFree(); return; }              // ya no hay nadie en el agua: guarda la granada
    S.wRot = (u8)pick;
    s16 hx, hz; grenHandPos(&hx, &hz);
    S.g.on = 1; S.g.tgt = pick; S.g.e = 0; S.g.tick = 0;
    S.g.sx = hx; S.g.sgy = S.gy; S.g.sz = hz;
    S.g.tx = getPlayerHurtCX(pls[(u8)pick]);
    S.g.tgy = getPlayerY(pls[(u8)pick]);
    S.g.x = hx; S.g.gy = S.gy; S.g.z = hz;
    sfxBebopGun(12);
}

static void grenBlast(Player** pls, u8 nPl) {
    sfxBoom(15);
    explAdd(S.g.x, S.g.gy, 0);
    explAdd((s16)(S.g.x - 20), (s16)(S.g.gy + 6), 5);
    explAdd((s16)(S.g.x + 20), (s16)(S.g.gy - 4), 10);
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (isPlayerGameOver(p)) continue;
        if (xabs((s16)(getPlayerHurtCX(p) - S.g.x)) > SL_GREN_RADIUS) continue;
        if (xabs((s16)(getPlayerY(p) - S.g.gy)) > 18) continue;
        if (getPlayerY(p) < S.waterTop) continue;       // ya subio a la plataforma: la explosion es del agua
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        playerHitBarsKnockdownAir(p, S.g.x, SL_GREN_DMG);   // tambien al que salta: no se esquiva
    }
}

static void grenUpdate(Player** pls, u8 nPl, s16 camX) {
    if (!S.g.on) return;
    Player* t = pls[(u8)S.g.tgt];
    if (inWater(t)) {                                   // sigue a su tortuga mientras siga en el agua
        S.g.tx = getPlayerHurtCX(t);
        S.g.tgy = getPlayerY(t);
    }
    if (S.g.e < SL_GREN_T) S.g.e++;
    s16 e = S.g.e;
    S.g.x  = (s16)(S.g.sx  + (s16)(((s32)(S.g.tx  - S.g.sx)  * e) / SL_GREN_T));
    S.g.gy = (s16)(S.g.sgy + (s16)(((s32)(S.g.tgy - S.g.sgy) * e) / SL_GREN_T));
    S.g.z  = (s16)(S.g.sz  - (s16)(((s32)S.g.sz * e) / SL_GREN_T) +
                   (s16)(((s32)4 * SL_GREN_H * e * (SL_GREN_T - e)) / ((s32)SL_GREN_T * SL_GREN_T)));
    S.g.tick++;
    grenDraw(camX, S.g.x, S.g.gy, S.g.z, (u8)(S.g.tick >> 2));
    if (S.g.e >= SL_GREN_T) {
        grenBlast(pls, nPl);
        grenFree();
    }
}

// ---------------------------------------------------------------------------
// IA
// ---------------------------------------------------------------------------
static void setState(SlState s) {
    S.state = s; S.timer = 0; S.phase = 0; S.hitMask = 0;
}

// la tortuga viva mas cercana que esta en la plataforma (NULL si todas estan en el agua)
static Player* platformTarget(Player** pls, u8 nPl) {
    Player* best = NULL; s16 bd = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (isPlayerGameOver(p) || inWater(p)) continue;
        s16 d = xabs((s16)(getPlayerHurtCX(p) - S.x));
        if (d < bd) { bd = d; best = p; }
    }
    return best;
}

static bool anyInWater(Player** pls, u8 nPl) {
    for (u8 k = 0; k < nPl; k++) if (inWater(pls[k])) return TRUE;
    return FALSE;
}

static void faceTo(Player* t) {
    s16 dx = (s16)(getPlayerHurtCX(t) - S.x);
    if (dx > 6) S.dir = 1; else if (dx < -6) S.dir = -1;
}

static s16 laneMinAt(s16 x) {
    s16 top = stageWalkTopAt(x);
    return (top > S.laneMin) ? top : S.laneMin;
}

static void startWalk(u16 cooldown) {
    setState(SL_WALK);
    S.atkT = diffCooldown(cooldown);
}

static void startThrow(Player** pls, u8 nPl) {
    s8 any = -1;
    for (u8 k = 0; k < nPl; k++) if (inWater(pls[k])) { any = (s8)k; break; }
    if (any >= 0) faceTo(pls[(u8)any]);
    setState(SL_THROW);
    S.gCd = diffCooldown(SL_GREN_CD);
}

// los bordes de la plataforma por donde se mueve (los mismos que usa slUpdate)
static void arenaBounds(s16 camX, s16* l, s16* r) {
    *l = (s16)(camX + SL_ARENA_PAD); *r = (s16)(camX + SL_SCR_W - SL_ARENA_PAD);
    if (*l < S.platL) *l = S.platL;
    if (*r > S.platR) *r = S.platR;
}

// (06/12) hay lugar para la W yendo hacia dir desde la X actual?
static bool wFits(s8 dir, s16 camX) {
    s16 aL, aR;
    arenaBounds(camX, &aL, &aR);
    s16 dist = (dir > 0) ? (s16)(aR - S.x) : (s16)(S.x - aL);
    return dist >= SL_ROLL_W_MINDIST && (s16)(S.laneMax - laneMinAt(S.x)) >= SL_ROLL_W_MINH;
}

static void startRoll(Player* t, bool away, s16 camX) {
    setState(SL_ROLL_WIND);
    S.rollW = 0;
    if (away) {                                          // huye hacia el lado mas lejano de la plataforma
        S.dir = (S.x < S.midX) ? 1 : -1;
        S.phase = 1;                                     // sin aviso
    } else if (t) {
        faceTo(t);
        S.tgy = getPlayerY(t);
        // (05/12) alterna recta / W. La W arranca arriba del carril: mientras gira en el lugar sube a ese borde.
        if (S.rollNext) {
            if (wFits(S.dir, camX)) {
                S.rollW = 1; S.rollNext = 0; S.tgy = laneMinAt(S.x);
            }
        } else {
            S.rollNext = 1;
        }
    }
}

static void chooseAttack(Player* t, s16 camX) {
    s16 dx = xabs((s16)(getPlayerHurtCX(t) - S.x));
    s16 dy = xabs((s16)(getPlayerY(t) - S.gy));
    u8 r = (u8)(random() % 100), atk;       // 0 espada, 1 brazo, 2 rodando, 3 desde arriba
    if (dx <= SL_SWORD_REACH - 10 && dy <= 14) atk = (dx < 54 && r < 45) ? 1 : 0;
    else if (dx > 140)                         atk = (r < 55) ? 2 : 3;
    else                                       atk = (r < 40) ? 2 : ((r < 70) ? 3 : 4);
    // (06/12) si le toca la rodada en W y hay lugar, que la haga seguido (si no, en esta plataforma tan corta casi nunca salia)
    if (S.rollNext && atk != 2 && dx > 60 && wFits((getPlayerHurtCX(t) >= S.x) ? 1 : -1, camX) && (u8)(random() % 100) < SL_ROLL_W_PRIO)
        atk = 2;
    if (atk == S.lastAtk && atk <= 3 && !(atk == 2 && S.rollNext)) atk = (u8)((atk + 1) % 4);
    S.lastAtk = atk;
    faceTo(t);
    switch (atk) {
        case 0: setState(SL_SWORD); break;
        case 1: setState(SL_ARM); break;
        case 2: startRoll(t, FALSE, camX); break;
        case 3: setState(SL_DIVE_UP); S.z = 0; break;
        default: S.atkT = 12; break;                    // todavia lejos: sigue acercandose un poco
    }
}

// golpe hacia adelante: dentro de [-back, reach] en X y |dy| <= tol en el carril
static bool frontHit(const Player* p, s16 reach, s16 back, s16 tol) {
    s16 fx = (s16)((s16)(getPlayerHurtCX(p) - S.x) * S.dir);
    if (fx < -back || fx > reach) return FALSE;
    return xabs((s16)(getPlayerY(p) - S.gy)) <= tol;
}

static void meleeHits(Player** pls, u8 nPl, s16 reach, s16 back, u8 bars, bool knock) {
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (S.hitMask & (1 << k)) continue;
        if (isPlayerGameOver(p) || !playerCanBeHit(p)) continue;
        if (!frontHit(p, reach, back, 14)) continue;
        S.hitMask |= (u8)(1 << k);
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        if (knock) playerHitBarsKnockdown(p, S.x, bars);
        else       playerHitBars(p, S.x, bars);
    }
}

static bool canBeHit(void) {
    switch (S.state) {
        case SL_WALK: case SL_SWORD: case SL_ARM: case SL_THROW: case SL_LAND:
        case SL_HURT: case SL_BLOCK:
            return S.invuln == 0;
        default: return FALSE;
    }
}

// Golpes de las tortugas. TRUE si lo mato.
static bool takeHits(Player** pls, u8 nPl, s16 camX) {
    for (u8 k = 0; k < nPl; k++)
        if (!isPlayerJumpKicking(pls[k])) S.kickLock &= (u8)~(1 << k);
    if (!canBeHit()) return FALSE;
    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        bool kick = isPlayerJumpKicking(p);
        if (kick && (S.kickLock & (1 << k))) continue;
        if (!playerAttackHitsBoss(p, S.x, S.gy, SL_HALF_W, SL_BODY_H, SL_HIT_TOL, SL_HIT_TOL)) continue;
        if (kick) S.kickLock |= (u8)(1 << k);
        // BLOQUEO: se cubre y no recibe dano
        if (S.state == SL_BLOCK || (S.blockCd == 0 && (random() % 100) < SL_BLOCK_PCT && S.state != SL_HURT)) {
            XGM2_playPCMEx(mouser_hit_sfx, sizeof(mouser_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            S.invuln = 6;
            S.invNoBlink = 1;                   // (07/12) bloquear no hace parpadear: eso es solo cuando recibe un golpe
            if (S.state != SL_BLOCK) {
                S.dir = (getPlayerHurtCX(p) >= S.x) ? 1 : -1;
                grenFree();
                setState(SL_BLOCK);
            }
            return FALSE;
        }
        XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (04/12) el "Ow" de Bebop/Rocksteady
        s16 dmg = isPlayerSpecialAttack(p) ? 4 : (kick ? 2 : 1);
        S.hp = (s16)(S.hp - CHEAT_DMG(dmg));
        S.invuln = SL_INVULN;
        S.invNoBlink = 0;
        if (S.hp <= 0) {
            S.hp = 0;
            addPlayerScore(p, 5);
            bossMusicDeath();
            grenFree();
            S.z = 0;
            S.dir = (getPlayerHurtCX(p) >= S.x) ? -1 : 1;
            setState(SL_DYING);
            return TRUE;
        }
        bool streak = (S.hitT > 0);
        S.hitT = SL_COMBO_T;
        grenFree();
        if (streak) {                                   // 2 golpes seguidos: escapa rodando
            S.hitT = 0;
            S.lastAtk = 2;
            startRoll(NULL, TRUE, camX);
        } else {
            S.dir = (getPlayerHurtCX(p) >= S.x) ? 1 : -1;
            setState(SL_HURT);
        }
        return FALSE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------
void slInit(void) {
    memset(&S, 0, sizeof(S));
    S.state = SL_INACTIVE;
    S.dir = -1;
    S.anim = S.frame = 0xFF;
    S.lastAtk = 9;
    S.maxHp = diffBossHp(SL_HP);
    slBub = NULL; slBubLen = 0;                         // (15/12) el motor de sprites se reinicia entre niveles
    S.hp = S.maxHp;
    diffBossTrack(&S.hp);
    slMusicDone = FALSE;
}

bool slVramFits(void) {
    return sprVramFits((u16)(slash_boss.maxNumTile + SL_VRAM_RESERVE)) &&
           SPR_getFreeVRAM() >= (u16)(slash_boss.maxNumTile + SL_VRAM_RESERVE);
}

void slSpawn(s16 camX, s16 laneMin, s16 laneMax, s16 platL, s16 platR, s16 waterLane, s16 waterTop,
             const u8* music, u16 musicVol) {
    S.laneMin = laneMin; S.laneMax = laneMax;
    S.platL = platL; S.platR = platR;
    S.waterLane = waterLane; S.waterTop = waterTop;
    S.midX = (s16)((platL + platR) / 2);
    S.platLane = (s16)((laneMin + laneMax) / 2);
    palBuild();
    S.silhouette = FALSE;
    silhouette(TRUE);                                   // entra como una sombra
    S.spr = SPR_addSprite(&slash_boss, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (S.spr) SPR_setAutoAnimation(S.spr, FALSE);
    S.anim = S.frame = 0xFF;
    S.gy = waterLane; S.z = 0;
    S.startX = (s16)(camX + SL_SCR_W + 40);
    S.x = S.startX;
    S.tx = S.midX;
    S.dir = -1;
    S.gCd = 80;
    setState(SL_SWIM);
    setAnim(SL_ANIM_EMERGE, 0);
    place(camX, FALSE, -1);
    if (music && !slMusicDone) {
        slMusicDone = TRUE;
        XGM2_setLoopNumber(-1);
        playMusicVol(music, musicVol);
    }
}

bool slIsDying(void) { return S.state == SL_DYING || S.state == SL_SINK || S.state == SL_GONE; }
bool slIsGone(void)  { return S.state == SL_GONE; }

void slRelease(void) {
    slBubFree();
    grenFree();
    explFreeAll();
    shadowFree();
    if (S.spr) { SPR_releaseSprite(S.spr); S.spr = NULL; }
    S.state = SL_INACTIVE;
}

void slUpdate(Player** pls, u8 nPl, s16 camX) {
    if (S.state == SL_INACTIVE || S.state == SL_GONE) { slBubFree(); explUpdate(camX); return; }
    if (S.invuln) { S.invuln--; S.blink = (u8)((!S.invNoBlink && (S.invuln & 2)) ? 2 : 0); } else { S.blink = 0; S.invNoBlink = 0; }
    if (S.hitT) S.hitT--;
    if (S.gCd) S.gCd--;
    if (S.blockCd) S.blockCd--;
    switch (S.state) {
        case SL_WALK: case SL_SWORD: case SL_ARM: case SL_THROW: case SL_HURT: case SL_LAND: case SL_BLOCK:
            cpuAllyTarget(S.x, S.gy, 0); break;
        default: break;
    }
    S.timer++;
    if (!S.spr && S.state != SL_SINK && sprVramFits(slash_boss.maxNumTile)) {
        S.spr = SPR_addSprite(&slash_boss, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (S.spr) { SPR_setAutoAnimation(S.spr, FALSE); S.anim = S.frame = 0xFF; }
    }
    // la plataforma, no la pantalla: a la derecha termina en la diagonal
    s16 arenaL = (s16)(camX + SL_ARENA_PAD), arenaR = (s16)(camX + SL_SCR_W - SL_ARENA_PAD);
    if (arenaL < S.platL) arenaL = S.platL;
    if (arenaR > S.platR) arenaR = S.platR;

    if (S.state != SL_DYING && S.state != SL_SINK) takeHits(pls, nPl, camX);
    grenUpdate(pls, nPl, camX);
    explUpdate(camX);

    bool shadow = FALSE;
    s8 shK = -1;                 // tamano fijo de la sombra aparte (-1: segun la altura)
    switch (S.state) {
    case SL_SWIM: {
        S.x = (s16)(S.x - SL_SWIM_SPEED);
        s16 total = (s16)(S.startX - S.tx);
        s16 done = (s16)(S.startX - S.x);
        if (total < 1) total = 1;
        u8 fr = (u8)xclamp((s16)((done * 4) / total), 0, 3);
        if (fr >= 2) silhouette(FALSE);                 // a mitad de camino se le empieza a ver el color
        setAnim(SL_ANIM_EMERGE, fr);
        if (S.x <= S.tx) { S.x = S.tx; silhouette(FALSE); setState(SL_EMERGE); }
        break;
    }
    case SL_EMERGE:
        setAnim(SL_ANIM_EMERGE, 3);
        if (S.timer >= SL_EMERGE_T) {
            S.x0 = S.x; S.gy0 = S.gy;
            S.tgy = S.platLane;
            setState(SL_LEAP_IN);
        }
        break;
    case SL_LEAP_IN: {
        setAnim(SL_ANIM_BALL, (u8)((S.timer >> 2) & 3));
        s16 e = (s16)S.timer; if (e > SL_LEAP_T) e = SL_LEAP_T;
        S.gy = (s16)(S.gy0 + (s16)(((s32)(S.tgy - S.gy0) * e) / SL_LEAP_T));
        S.z  = (s16)(((s32)4 * SL_LEAP_H * e * (SL_LEAP_T - e)) / ((s32)SL_LEAP_T * SL_LEAP_T));
        if (e >= SL_LEAP_T) {
            S.z = 0;
            S.dir = -1;
            sfxBoom(12);
            slSayStart();                               // (15/12) "You're history, slimeballs!"
            startWalk(45);
        }
        break;
    }
    case SL_WALK: {
        Player* t = platformTarget(pls, nPl);
        // granada: con alguien en el agua tira apenas puede (despues de un respiro)
        if (S.gCd == 0 && S.timer >= 12 && anyInWater(pls, nPl)) { startThrow(pls, nPl); break; }
        bool moved = FALSE;
        if (t) {
            faceTo(t);
            s16 dx = (s16)(getPlayerHurtCX(t) - S.x);
            s16 dy = (s16)(getPlayerY(t) - S.gy);
            bool step = ((S.timer % 5) < 3);
            if (step) {
                if (xabs(dx) > SL_STOP_DX) { S.x = (s16)(S.x + ((dx > 0) ? 1 : -1)); moved = TRUE; }
                if (dy > 4)       { S.gy++; moved = TRUE; }
                else if (dy < -4) { S.gy--; moved = TRUE; }
            } else if (xabs(dx) > SL_STOP_DX || xabs(dy) > 4) moved = TRUE;
        }
        S.x  = xclamp(S.x, arenaL, arenaR);
        S.gy = xclamp(S.gy, laneMinAt(S.x), S.laneMax);
        if (moved) setAnim(SL_ANIM_WALK, (u8)((S.timer / SL_WALK_TICK) & 3));
        else       setAnim(SL_ANIM_IDLE, idlePat[(S.timer >> 4) & 3]);
        if (S.atkT) S.atkT--;
        else if (t) chooseAttack(t, camX);
        break;
    }
    case SL_SWORD: {
        u16 tm = S.timer;
        u8 fr = (tm < SL_SWORD_HIT0) ? 0 : ((tm < SL_SWORD_HIT1) ? 1 : 2);
        setAnim(SL_ANIM_SWORD, fr);
        if (tm >= SL_SWORD_HIT0 && tm < SL_SWORD_HIT0 + 6) {      // avanza con el tajo
            S.x = xclamp((s16)(S.x + 2 * S.dir), arenaL, arenaR);
        }
        if (tm >= SL_SWORD_HIT0 && tm < SL_SWORD_HIT1 + 4)
            meleeHits(pls, nPl, SL_SWORD_REACH, SL_SWORD_BACK, SL_SWORD_DMG, TRUE);
        if (tm >= SL_SWORD_END) startWalk(40);
        break;
    }
    case SL_ARM: {
        u16 tm = S.timer;
        u8 fr = (tm < SL_ARM_HIT0) ? 0 : ((tm < SL_ARM_HIT1) ? 1 : 2);
        setAnim(SL_ANIM_ARM, fr);
        if (tm >= SL_ARM_HIT0 && tm < SL_ARM_HIT1 + 4)
            meleeHits(pls, nPl, SL_ARM_REACH, SL_ARM_BACK, SL_ARM_DMG, FALSE);
        if (tm >= SL_ARM_END) startWalk(34);
        break;
    }
    case SL_THROW: {
        u16 tm = S.timer;
        u8 fr = (tm < SL_GREN_WIND) ? 0 : ((tm < SL_GREN_WIND + 8) ? 1 : 2);
        setAnim(SL_ANIM_ARM, fr);
        if (tm < SL_GREN_WIND) grenShow(camX);
        if (tm == SL_GREN_WIND) grenLaunch(pls, nPl);
        if (tm >= SL_GREN_END) startWalk(30);
        break;
    }
    case SL_ROLL_WIND: {
        setAnim(SL_ANIM_BALL, (u8)((S.timer >> ((S.timer < 24) ? 2 : 1)) & 3));   // (05/12) acelera el giro
        shadow = TRUE; shK = 2;
        if (S.phase == 0) {                              // se alinea con el carril de la tortuga
            s16 dy = (s16)(S.tgy - S.gy);
            if (dy > 2) S.gy = (s16)(S.gy + 2); else if (dy < -2) S.gy = (s16)(S.gy - 2);
            S.gy = xclamp(S.gy, laneMinAt(S.x), S.laneMax);
        }
        if (S.timer >= ((S.phase == 0) ? SL_ROLL_WIND_T : 4)) {
            if (S.rollW) {                               // la W reparte lo que queda de plataforma en 4 tramos
                s16 dist = (S.dir > 0) ? (s16)(arenaR - S.x) : (s16)(S.x - arenaL);
                S.rollX0 = S.x;
                S.rollTop = laneMinAt(S.x);
                S.rollH = (s16)(S.laneMax - S.rollTop);
                S.rollSeg = (s16)(dist / SL_ROLL_W_SEGS);
                if (S.rollSeg < 8 || S.rollH < SL_ROLL_W_MINH) S.rollW = 0;   // no entra: recta
                else S.gy = S.rollTop;
            }
            setState(SL_ROLL);
        }
        break;
    }
    case SL_ROLL: {
        setAnim(SL_ANIM_BALL, (u8)((S.timer >> 1) & 3));
        shadow = TRUE; shK = 2;                          // rodando por el piso
        S.x = (s16)(S.x + S.dir * SL_ROLL_SPEED);
        if (S.rollW) {                                   // (05/12) W: baja, sube, baja, sube (rebota arriba y abajo del carril)
            s16 pr = xabs((s16)(S.x - S.rollX0));
            s16 sg = (s16)(pr / S.rollSeg);
            s16 f  = (s16)(pr - sg * S.rollSeg);
            if (sg >= SL_ROLL_W_SEGS) { sg = SL_ROLL_W_SEGS - 1; f = S.rollSeg; }
            s16 off = (s16)(((s32)S.rollH * f) / S.rollSeg);
            if (sg & 1) off = (s16)(S.rollH - off);
            S.gy = xclamp((s16)(S.rollTop + off), laneMinAt(S.x), S.laneMax);
        }
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (S.hitMask & (1 << k)) continue;
            if (isPlayerGameOver(p) || !playerCanBeHit(p)) continue;
            if (xabs((s16)(getPlayerHurtCX(p) - S.x)) > SL_ROLL_HIT_DX) continue;
            if (xabs((s16)(getPlayerY(p) - S.gy)) > SL_ROLL_HIT_DY) continue;
            S.hitMask |= (u8)(1 << k);
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerHitBarsFly(p, S.x, SL_ROLL_DMG);
        }
        bool end = (S.dir > 0) ? (S.x >= arenaR) : (S.x <= arenaL);
        if (end || S.timer > 90) {
            S.x = xclamp(S.x, arenaL, arenaR);
            S.dir = (s8)-S.dir;
            startWalk(50);
        }
        break;
    }
    case SL_DIVE_UP: {
        setAnim(SL_ANIM_BALL, (u8)((S.timer >> 1) & 3));
        S.z = (s16)(S.z + SL_DIVE_UP_V + (s16)(S.timer >> 2));
        if (S.z >= SL_DIVE_TOP || S.timer >= SL_DIVE_UP_T) {
            S.z = SL_DIVE_TOP;
            S.tx = S.x; S.tgy = S.gy;
            setState(SL_DIVE_WAIT);
        }
        shadow = TRUE;
        break;
    }
    case SL_DIVE_WAIT: {
        // fuera de pantalla: la sombra del piso marca donde va a caer y sigue a la tortuga hasta el final
        Player* t = platformTarget(pls, nPl);
        if (t && S.timer < SL_DIVE_WAIT_T - SL_DIVE_FREEZE) {
            s16 dx = (s16)(getPlayerHurtCX(t) - S.tx);
            s16 dy = (s16)(getPlayerY(t) - S.tgy);
            S.tx = (s16)(S.tx + xclamp(dx, -3, 3));
            S.tgy = (s16)(S.tgy + xclamp(dy, -2, 2));
            S.tx = xclamp(S.tx, arenaL, arenaR);
            S.tgy = xclamp(S.tgy, laneMinAt(S.tx), S.laneMax);
        }
        S.x = S.tx; S.gy = S.tgy;
        shadow = (S.timer >= SL_DIVE_WAIT_T - SL_DIVE_FREEZE) ? ((S.timer & 2) ? TRUE : FALSE) : TRUE;
        if (S.timer >= SL_DIVE_WAIT_T) { S.z = SL_DIVE_TOP; setState(SL_DIVE_DOWN); }
        break;
    }
    case SL_DIVE_DOWN: {
        setAnim(SL_ANIM_BALL, (u8)((S.timer >> 1) & 3));
        S.z = (s16)(S.z - SL_DIVE_FALL_V);
        shadow = TRUE;
        if (S.z <= 0) {
            S.z = 0;
            sfxBoom(15);
            stageShakeAmp(SL_DIVE_SHAKE_T, SL_DIVE_SHAKE_AMP);   // (04/12) retumba la camara al clavarse
            for (u8 k = 0; k < nPl; k++) {              // onda de choque: derriba a los que estan en el piso
                Player* p = pls[k];
                if (isPlayerGameOver(p) || !playerCanBeHit(p)) continue;
                if (xabs((s16)(getPlayerHurtCX(p) - S.x)) > SL_DIVE_HIT_DX) continue;
                if (xabs((s16)(getPlayerY(p) - S.gy)) > SL_DIVE_HIT_DY) continue;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitBarsKnockdown(p, S.x, SL_DIVE_DMG);
            }
            setState(SL_LAND);
        }
        break;
    }
    case SL_LAND:
        setAnim(SL_ANIM_BALL, 0);
        shadow = TRUE; shK = 2;
        if (S.timer >= SL_LAND_T) startWalk(30);
        break;
    case SL_BLOCK:
        setAnim(SL_ANIM_BLOCK, 0);
        if (S.timer >= SL_BLOCK_T) {
            S.blockCd = SL_BLOCK_CD;
            Player* t = platformTarget(pls, nPl);
            if (t && xabs((s16)(getPlayerHurtCX(t) - S.x)) < 70 && xabs((s16)(getPlayerY(t) - S.gy)) <= 14) {
                faceTo(t); setState(SL_ARM);            // contraataque
            } else startWalk(20);
        }
        break;
    case SL_HURT:
        setAnim(SL_ANIM_HURT, 0);
        if (S.timer < 6) S.x = xclamp((s16)(S.x - 2 * S.dir), arenaL, arenaR);
        if (S.timer >= SL_HURT_T) startWalk(22);
        break;
    case SL_DYING: {
        u16 tm = S.timer;
        if (tm < SL_DYING_T) {                          // queda golpeado y parpadea
            setAnim(SL_ANIM_HURT, 0);
            S.blink = (u8)((tm & 2) ? 2 : 0);
            if (tm == 1) { S.x0 = S.x; S.gy0 = S.gy; }
        } else {                                        // salta al agua hecho bola
            S.blink = 0;
            s16 e = (s16)(tm - SL_DYING_T);
            if (e > SL_DYING_JUMP) e = SL_DYING_JUMP;
            setAnim(SL_ANIM_BALL, (u8)((tm >> 2) & 3));
            S.gy = (s16)(S.gy0 + (s16)(((s32)(S.waterLane - S.gy0) * e) / SL_DYING_JUMP));
            S.z  = (s16)(((s32)4 * 50 * e * (SL_DYING_JUMP - e)) / ((s32)SL_DYING_JUMP * SL_DYING_JUMP));
            if (e >= SL_DYING_JUMP) { S.z = 0; sfxBoom(12); setState(SL_SINK); }
        }
        break;
    }
    case SL_SINK: {
        u8 i = (u8)(S.timer / SL_SINK_TICK);            // la entrada al reves: 3, 2, 1, 0
        if (i > 3) {
            if (S.spr) { SPR_releaseSprite(S.spr); S.spr = NULL; }
            shadowFree();
            S.state = SL_GONE;
            return;
        }
        u8 fr = (u8)(3 - i);
        if (fr < 2) silhouette(TRUE);
        setAnim(SL_ANIM_EMERGE, fr);
        break;
    }
    default: break;
    }

    // parpadeo con poca vida (PAL3 es toda de Slash)
    if (S.state != SL_SWIM && S.state != SL_SINK && !S.silhouette && S.state != SL_DYING) {
        if (bossFlashStep(&slFlash, S.hp, S.maxHp))
            PAL_setPalette(PAL3, slFlash.on ? slPalBurn : slash_boss.palette->data, DMA_QUEUE);
    }
    place(camX, shadow, shK);
    slBubUpdate(camX);
}
