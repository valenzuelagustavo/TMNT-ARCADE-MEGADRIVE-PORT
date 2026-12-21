#include "traag.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "boss_vo.h"
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "audio.h"    // boss_hit, hit_turtles, mouser_hit_sfx
#include "enemy.h"    // sprDefragLock
#include "baxter_res.h"  // baxter_boom (la explosion del misil)
#include "sfx_mix.h"

// ===========================================================================
// TRAAG + MISILES -- ver traag.h (08/11: IA y cuadros del arcade)
// ===========================================================================

static s16 gabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 gclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

static s16 tStep(u8* acc, u16 q) {
    u16 t = (u16)(*acc + q);
    *acc = (u8)(t & 0xFF);
    return (s16)(t >> 8);
}

static u16 rnd(u16 n) { return (u16)(random() % n); }

// ---------------------------------------------------------------------------
// Tablas del arcade (ROM: 012338, 01234C, 01255E, 012486, 012628, 011EF2)
// ---------------------------------------------------------------------------
// Chance (de 64) de tirar el culatazo con una tortuga cerca, por jugadores en
// juego (1..4) y culatazos seguidos (0..3); la segunda, debil.
static const u8 REACH[4][4]  = { { 0x10, 0x10, 0x08, 0x08 }, { 0x1E, 0x1E, 0x10, 0x08 },
                                 { 0x28, 0x28, 0x20, 0x10 }, { 0x30, 0x30, 0x20, 0x10 } };
static const u8 REACH2[4][4] = { { 0x24, 0x18, 0x10, 0x08 }, { 0x30, 0x28, 0x20, 0x08 },
                                 { 0x34, 0x30, 0x2C, 0x10 }, { 0x38, 0x34, 0x30, 0x10 } };
// Variante del culatazo (0 = a05, 1 = a08, 2 = a09, 3 = a10, 4 = a11), igual indice.
static const u8 BLOWV[4][4]  = { { 4, 1, 2, 3 }, { 4, 0, 2, 3 }, { 0, 0, 1, 3 }, { 0, 0, 0, 3 } };
// Proxima movida segun la anterior (fila): pesos de 16 para
// [camina, sigue, parado, burla]. Filas: 0 entra, 1 camino, 2 siguio,
// 3 parado, 4 burla, 5 disparo / culatazo, 6 golpeado.
static const u8 NEXTM[7][4]  = { { 0x00, 0x00, 0x10, 0x00 }, { 0x04, 0x0A, 0x04, 0x00 },
                                 { 0x06, 0x06, 0x04, 0x00 }, { 0x08, 0x00, 0x03, 0x05 },
                                 { 0x0A, 0x00, 0x06, 0x00 }, { 0x0C, 0x00, 0x04, 0x00 },
                                 { 0x0A, 0x00, 0x06, 0x00 } };
static const u8 MOVE_T[8]    = { 24, 32, 40, 48, 56, 64, 96, 128 };
// 16 direcciones del arcade (primer cuadrante): X y lane.
static const s16 DIR_X[5]    = { 256, 237, 181,  98,   0 };
static const s16 DIR_Y[5]    = {   0, 294, 543, 711, 768 };

// Animaciones (cuadro, frames): tiempos del arcade
static const TraagStep SQ_STAND[1]  = { { 0, 1 } };
static const TraagStep SQ_WALK[6]   = { { 0, 6 }, { 1, 6 }, { 2, 6 }, { 3, 6 }, { 4, 6 }, { 5, 6 } };
static const TraagStep SQ_TAUNT[4]  = { { 0, 4 }, { 1, 18 }, { 2, 14 }, { 1, 40 } };
static const TraagStep SQ_FIRE[9]   = { { 0, 4 }, { 1, 4 }, { 2, 4 }, { 3, 4 }, { 4, 4 },
                                        { 5, 4 }, { 6, 4 }, { 7, 4 }, { 8, 48 } };
static const TraagStep SQ_BLOW[5][5] = {
    { { 0,  3 }, { 1, 3 }, { 2, 4 }, { 3, 6 }, { 3, 16 } },    // a05
    { { 0,  4 }, { 1, 4 }, { 2, 4 }, { 3, 6 }, { 3, 16 } },    // a08
    { { 0, 20 }, { 1, 4 }, { 2, 4 }, { 3, 6 }, { 3, 16 } },    // a09
    { { 0, 24 }, { 1, 4 }, { 2, 4 }, { 3, 7 }, { 3, 16 } },    // a10
    { { 0,  2 }, { 1, 2 }, { 2, 4 }, { 3, 6 }, { 3, 16 } },    // a11
};
// Cajas del culatazo por paso 1..3: adelante (desde los pies, mirando hacia
// donde mira), altura del centro, medio ancho, media altura.
static const s8 BLOW_BOX[3][4] = { { 45, 84, 23, 8 }, { 43, 61, 22, 22 }, { -6, 37, 29, 15 } };

// ---------------------------------------------------------------------------
// MISILES (08/11: vuelven a ser como antes): salen del cano, suben un poco y
// caen en arco hacia adelante; al tocar el piso revientan y la explosion
// voltea a la tortuga que este cerca.
// ---------------------------------------------------------------------------
static struct {
    bool    active;
    Sprite* sprite;
    s16     x;             // centro (mundo)
    s16     lane;          // lane de Traag al disparar
    s8      dir;
    s16     zq, vz;        // altura y velocidad vertical, Q8
    u8      accX;
} miss[MAX_TRAAG_MISSILES];

// (21/10) La explosion es la de la muerte de Baxter: 128x128 en cuatro
// cuartos de 64x64 (baxter_boom, fila = cuarto), con su PROPIA paleta en PAL2
// (en el Technodrome PAL2 es la de los soldiers, y la pelea con Traag arranca
// sin soldiers vivos; traagSpawn la carga). Se arma con los dos de la
// izquierda y sus espejos, o si no entra con uno solo y sus tres espejos: los
// espejos apuntan a la VRAM de su dueno, asi que mientras haya explosiones no
// se desfragmenta (sprDefragLock).
#define BOOM_PARTS 4
static struct {
    bool    active;
    Sprite* part[BOOM_PARTS];
    u8      anim[BOOM_PARTS];
    s16     x, lane;
    s16     dz;            // (22/10) cuanto mas arriba del piso
    u8      frame, tick, t;
    u8      hitMask;       // jugadores ya alcanzados (0xFF: no lastima)
} booms[MAX_TRAAG_EXPLOSIONS];

static void missileInitAll(void) {
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) { miss[i].active = FALSE; miss[i].sprite = NULL; }
    for (u16 i = 0; i < MAX_TRAAG_EXPLOSIONS; i++) {
        booms[i].active = FALSE;
        for (u16 q = 0; q < BOOM_PARTS; q++) booms[i].part[q] = NULL;
    }
}

static Sprite* boomMaster(u16 anim) {
    Sprite* s = SPR_addSpriteEx(&baxter_boom, -128, -128,
                                TILE_ATTR(PAL2, FALSE, FALSE, FALSE),
                                SPR_FLAG_AUTO_VISIBILITY | SPR_FLAG_AUTO_VRAM_ALLOC |
                                SPR_FLAG_AUTO_TILE_UPLOAD |
                                SPR_FLAG_DISABLE_DELAYED_FRAME_UPDATE);
    if (s) {
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, (s16)anim, 0);
    }
    return s;
}

static Sprite* boomMirror(const Sprite* m, u16 anim, bool hflip, bool vflip) {
    if (!m) return NULL;
    u16 idx = m->attribut & TILE_INDEX_MASK;
    Sprite* s = SPR_addSpriteEx(&baxter_boom, -128, -128,
                                TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, idx),
                                SPR_FLAG_AUTO_VISIBILITY);
    if (s) {
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, (s16)anim, 0);
        SPR_setHFlip(s, hflip);
        SPR_setVFlip(s, vflip);
    }
    return s;
}

static void boomRelease(u16 i) {
    for (u16 q = 0; q < BOOM_PARTS; q++)
        if (booms[i].part[q]) { SPR_releaseSprite(booms[i].part[q]); booms[i].part[q] = NULL; }
    booms[i].active = FALSE;
    bool any = FALSE;
    for (u16 j = 0; j < MAX_TRAAG_EXPLOSIONS; j++) if (booms[j].active) any = TRUE;
    if (!any) sprDefragLock = 0;
}

static void boomCreate(u16 i) {
    Sprite** sp = booms[i].part;
    u8* an = booms[i].anim;
    sprDefragLock = 1;
    const u16 T = baxter_boom.maxNumTile;
    // Arranca en la mitad (no los 4 cuartos como Baxter): en el Technodrome
    // la cola de DMA ya va cargada con el mapa.
    if (SPR_getFreeVRAM() >= 2 * T) {
        sp[0] = boomMaster(0);
        sp[2] = boomMaster(2);
        if (sp[0] && sp[2]) {
            sp[1] = boomMirror(sp[0], 0, TRUE, FALSE);
            sp[3] = boomMirror(sp[2], 2, TRUE, FALSE);
            an[0] = an[1] = 0;
            an[2] = an[3] = 2;
            return;
        }
        for (u16 q = 0; q < BOOM_PARTS; q++)
            if (sp[q]) { SPR_releaseSprite(sp[q]); sp[q] = NULL; }
    }
    sp[0] = boomMaster(0);
    if (!sp[0]) return;                 // sin VRAM: solo el sonido y el dano
    sp[1] = boomMirror(sp[0], 0, TRUE,  FALSE);
    sp[2] = boomMirror(sp[0], 0, FALSE, TRUE);
    sp[3] = boomMirror(sp[0], 0, TRUE,  TRUE);
    for (u16 q = 0; q < BOOM_PARTS; q++) an[q] = 0;
}

static void boomAtEx(s16 x, s16 lane, s16 dz, bool harmless) {
    u16 i;
    for (i = 0; i < MAX_TRAAG_EXPLOSIONS; i++) if (!booms[i].active) break;
    if (i >= MAX_TRAAG_EXPLOSIONS) {
        // Las dos ocupadas: la mas vieja deja lugar.
        i = (booms[0].t >= booms[1].t) ? 0 : 1;
        boomRelease(i);
    }
    booms[i].active  = TRUE;
    booms[i].x       = x;
    booms[i].lane    = lane;
    booms[i].frame   = 0;
    booms[i].tick    = 0;
    booms[i].t       = 0;
    booms[i].dz      = dz;
    booms[i].hitMask = harmless ? 0xFF : 0;
    boomCreate(i);
    sfxBoom(13);
}

// (22/10) EXPLOSIONES de la muerte, como las de Granitor: en cadena sobre el
// cuerpo, una cada TRAAG_DBOOM_GAP frames, sin dano.
static const s8 tDeathOff[TRAAG_DBOOMS][2] = {
    { 0, 0 }, { -28, -26 }, { 26, 18 }, { 8, -46 }, { -18, 22 }, { 20, -20 }
};
static u8  tDeathN;        // cuantas faltan
static u16 tDeathWait;
static s16 tDeathX, tDeathY;

static void traagDeathBoomsStart(s16 x, s16 y) {
    tDeathN = TRAAG_DBOOMS;
    tDeathWait = 0;
    tDeathX = x;
    tDeathY = y;
}

static void traagDeathBoomsStep(void) {
    if (!tDeathN) return;
    if (tDeathWait) { tDeathWait--; return; }
    u8 k = (u8)(TRAAG_DBOOMS - tDeathN);
    boomAtEx((s16)(tDeathX + tDeathOff[k][0]), tDeathY,
             (s16)(TRAAG_DBOOM_DZ - 40 - tDeathOff[k][1]), TRUE);
    tDeathN--;
    tDeathWait = TRAAG_DBOOM_GAP;
}

static void missHide(u16 i) {
    miss[i].active = FALSE;
    if (miss[i].sprite) SPR_setVisibility(miss[i].sprite, HIDDEN);
}

static bool missAnyActive(void) {
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) if (miss[i].active) return TRUE;
    return FALSE;
}

static void missFire(s16 x, s16 lane, s8 dir) {
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) {
        if (miss[i].active) continue;
        if (!miss[i].sprite)
            miss[i].sprite = SPR_addSprite(&traag_missil, -80, -80,
                                           TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        miss[i].active  = TRUE;
        miss[i].x       = x;
        miss[i].lane    = lane;
        miss[i].dir     = dir;
        miss[i].zq      = (s16)(TRAAG_MIS_Z << 8);   // sale a la altura del cano
        miss[i].vz      = TRAAG_BOMB_VQ;
        miss[i].accX    = 0;
        if (miss[i].sprite) {
            SPR_setAutoAnimation(miss[i].sprite, TRUE);
            SPR_setAnim(miss[i].sprite, 0);
            SPR_setAnimationLoop(miss[i].sprite, TRUE);
            SPR_setHFlip(miss[i].sprite, dir < 0);   // el arte mira a la derecha
            SPR_setVisibility(miss[i].sprite, VISIBLE);
        }
        return;
    }
}

// Solape de alturas: la tortuga (pies a pz, TRAAG_TURTLE_H de alto) con una
// caja centrada en z de media altura hh.
static bool zOverlap(s16 pz, s16 z, s16 hh) {
    return pz <= z + hh && pz + TRAAG_TURTLE_H >= z - hh;
}

void traagMissileUpdate(Player** pls, u8 nPl, s16 camX, s16 camY) {
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) {
        if (!miss[i].active) continue;
        miss[i].x  += miss[i].dir * tStep(&miss[i].accX, TRAAG_BOMB_XQ);
        miss[i].zq += miss[i].vz;
        miss[i].vz -= TRAAG_BOMB_GRAV_Q;
        if (miss[i].zq <= 0) {                   // toco el piso: revienta
            boomAtEx(miss[i].x, miss[i].lane, 0, FALSE);
            missHide(i);
            continue;
        }
        if (miss[i].x < camX - 40 || miss[i].x > camX + 360) { missHide(i); continue; }
        if (miss[i].sprite) {
            SPR_setPosition(miss[i].sprite, miss[i].x - camX - 40,
                            miss[i].lane - (miss[i].zq >> 8) - camY - 8);
            SPR_setDepth(miss[i].sprite, (s16)(-(miss[i].lane) - 1));
        }
    }
    for (u16 i = 0; i < MAX_TRAAG_EXPLOSIONS; i++) {
        if (!booms[i].active) continue;
        if (booms[i].t < 255) booms[i].t++;
        if (++booms[i].tick >= TRAAG_BOOM_TICKS) {
            booms[i].tick = 0;
            if (++booms[i].frame >= TRAAG_BOOM_FRAMES) { boomRelease(i); continue; }
            for (u16 q = 0; q < BOOM_PARTS; q++)
                if (booms[i].part[q])
                    SPR_setAnimAndFrame(booms[i].part[q], booms[i].anim[q], booms[i].frame);
        }
        if (booms[i].t <= TRAAG_EXPL_HIT_T && booms[i].hitMask != 0xFF) {
            for (u8 k = 0; k < nPl; k++) {
                u8 bit = (u8)(1 << k);
                if ((booms[i].hitMask & bit) || !playerCanBeHit(pls[k])) continue;
                s16 px = getPlayerHurtCX(pls[k]);
                if (gabs((s16)(px - booms[i].x)) >= TRAAG_EXPL_HALF_W) continue;
                if (gabs((s16)(getPlayerY(pls[k]) - booms[i].lane)) > TRAAG_EXPL_TOL_Y) continue;
                booms[i].hitMask |= bit;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitBarsKnockdown(pls[k], booms[i].x, TRAAG_EXPL_DMG);
            }
        }
        // Centro del lienzo de 128x128 a media altura sobre el piso.
        s16 bx = (s16)(booms[i].x - camX - TRAAG_BOOM_HALF);
        s16 by = (s16)(booms[i].lane - 40 - booms[i].dz - camY - TRAAG_BOOM_HALF);
        for (u16 q = 0; q < BOOM_PARTS; q++) {
            if (!booms[i].part[q]) continue;
            SPR_setPosition(booms[i].part[q], (s16)(bx + (q & 1) * TRAAG_BOOM_HALF),
                            (s16)(by + (q >> 1) * TRAAG_BOOM_HALF));
            SPR_setDepth(booms[i].part[q], (s16)(-(booms[i].lane) - 2));
        }
    }
}

void traagMissileReleaseAll(void) {
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) {
        if (miss[i].sprite) { SPR_releaseSprite(miss[i].sprite); miss[i].sprite = NULL; }
        miss[i].active = FALSE;
    }
    for (u16 i = 0; i < MAX_TRAAG_EXPLOSIONS; i++) boomRelease(i);
}

// ---------------------------------------------------------------------------
// TRAAG
// ---------------------------------------------------------------------------
static u16 traagPal[16], traagPalBurn[16], traagPalHeap[16];

void traagInit(Traag* g) {
    memset(g, 0, sizeof(Traag));
    g->sprite = NULL;
    g->state = TRAAG_INACTIVE;
    g->dir = -1;
    g->hpMax = diffBossHitsArcade(TRAAG_HP, TRAAG_HITS_PER_PLAYER);
    g->hp = g->hpMax;
    g->laneTop = 142; g->laneBot = 196;
    g->topAt = NULL;
    missileInitAll();
    tDeathN = 0;
}

// --- animacion a mano ------------------------------------------------------
static void seqStart(Traag* g, u8 row, const TraagStep* s, u8 n, bool loop) {
    g->row = row;
    g->seq = s;
    g->seqN = n;
    g->step = 0;
    g->stepT = s[0].t ? s[0].t : 1;
    g->seqLoop = loop;
    g->seqDone = FALSE;
    if (g->sprite) SPR_setAnimAndFrame(g->sprite, row, s[0].f);
}

// Un frame. Devuelve TRUE si cambio de paso.
static bool seqTick(Traag* g) {
    if (g->seqDone || !g->seq) return FALSE;
    if (g->stepT > 1) { g->stepT--; return FALSE; }
    if (++g->step >= g->seqN) {
        if (!g->seqLoop) { g->step = (u8)(g->seqN - 1); g->seqDone = TRUE; return FALSE; }
        g->step = 0;
    }
    g->stepT = g->seq[g->step].t ? g->seq[g->step].t : 1;
    if (g->sprite) SPR_setAnimAndFrame(g->sprite, g->row, g->seq[g->step].f);
    return TRUE;
}

static void seqStill(Traag* g, u8 row, u8 f) {
    g->row = row;
    g->seq = NULL;
    g->seqDone = TRUE;
    if (g->sprite) SPR_setAnimAndFrame(g->sprite, row, f);
}

void traagSpawn(Traag* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                TraagTopAtFn topAt) {
    // (10/11) La paleta de un recurso FAR puede quedar pasados los 3 MB (ventana de banco): FAR_SAFE.
    const u16* palSrc = (const u16*)FAR_SAFE(traag_boss.palette->data, 32);
    for (u16 i = 0; i < 16; i++) traagPal[i] = palSrc[i];
    bossFlashBurn(traagPal, traagPalBurn);
    // (30/11) Paleta del montoncito (restos de Traag): menos brillante y menos "dorada" (feedback de testers):
    // 30 % hacia el gris y 80 % de luz.
    traagPalHeap[0] = traagPal[0];
    for (u16 i = 1; i < 16; i++) {
        u16 c = traagPal[i];
        u16 r = (c >> 8) & 0xF, gg = (c >> 4) & 0xF, b = c & 0xF;
        u16 avg = (u16)((r + gg + b) / 3);
        r  = (u16)(((r  * 7 + avg * 3) / 10) * 4 / 5);
        gg = (u16)(((gg * 7 + avg * 3) / 10) * 4 / 5);
        b  = (u16)(((b  * 7 + avg * 3) / 10) * 4 / 5);
        traagPalHeap[i] = (u16)((r << 8) | (gg << 4) | b);
    }
    PAL_setPalette(PAL3, traagPal, DMA);
    // (21/10) PAL2 (la de los soldiers, que ya no quedan): la explosion de
    // Baxter con sus colores.
    PAL_setPalette(PAL2, baxter_boom.palette->data, DMA);
    bossFlashReset(&g->flashLow);
    if (!g->sprite)
        g->sprite = SPR_addSpriteSafe(&traag_boss, -160, -160,
                                      TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (g->sprite) {
        SPR_setAutoAnimation(g->sprite, FALSE);
        SPR_setVisibility(g->sprite, VISIBLE);
    }
    g->state = TRAAG_ENTER;
    g->hpMax = diffBossHitsArcade(TRAAG_HP, TRAAG_HITS_PER_PLAYER);
    g->hp = g->hpMax;
    g->xq = (s16)((arenaRight + 56) * 4);
    g->yq = (s16)(((laneTop + laneBot) / 2) * 4);
    g->dir = -1;
    g->invuln = 0;
    g->timer = 0;
    g->blows = 0;
    g->enterHold = 0;
    g->accX = g->accY = 0;
    g->arenaLeft = arenaLeft;
    g->arenaRight = arenaRight;
    g->laneTop = laneTop;
    g->laneBot = laneBot;
    g->topAt = topAt;
    seqStart(g, TRAAG_ANIM_WALK, SQ_WALK, 6, TRUE);
}

void traagSpawnDoor(Traag* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                    TraagTopAtFn topAt, s16 x, s16 footY, u16 hold) {
    traagSpawn(g, arenaLeft, arenaRight, laneTop, laneBot, topAt);
    g->xq = (s16)(x * 4);
    g->yq = (s16)(footY * 4);
    g->enterHold = hold;
    if (hold) seqStill(g, TRAAG_ANIM_CROUCH, 0);   // arcade: aparece agachado
}

bool traagIsGone(const Traag* g)  { return g->state == TRAAG_GONE; }
bool traagIsDying(const Traag* g) { return g->state == TRAAG_DEATH || g->state == TRAAG_GONE; }

bool traagCanBeHit(const Traag* g) {
    // Arcade: se le pega en todas sus movidas, disparando y en el culatazo (en CUALQUIER cuadro: el bit
    // "golpeable" solo se baja al recibir un golpe); no golpeado ni en el hit_delay.
    // (14/11) Antes el culatazo solo se interrumpia en el paso 0 y con rachas no se interrumpia.
    if (!g->sprite || g->invuln) return FALSE;
    return g->state == TRAAG_BLOW || g->state == TRAAG_STAND || g->state == TRAAG_WALK || g->state == TRAAG_WALK_ON ||
           g->state == TRAAG_TAUNT || g->state == TRAAG_FIRE;
}

// Tope de la lane en esta X: el de la arena y el de la pared del nivel.
static s16 traagLaneTop(const Traag* g, s16 x) {
    s16 t = g->laneTop;
    if (g->topAt) {
        s16 w = g->topAt(x);
        if (w > t) t = w;
    }
    return (t > g->laneBot) ? g->laneBot : t;
}

static u8 playersInPlay(Player** pls, u8 nPl) {
    u8 n = 0;
    for (u8 k = 0; k < nPl; k++) if (!isPlayerGameOver(pls[k])) n++;
    return n;
}

static s16 plX(Player* p) { return (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2); }

// --- movidas -----------------------------------------------------------------
static void traagAim(Traag* g, Player** pls) {
    Player* t = pls[g->tgt];
    s16 dX = (s16)(plX(t) - (g->xq >> 2));
    s16 dY = (s16)(getPlayerY(t) - (g->yq >> 2));
    s32 ax = gabs(dX), ay = gabs(dY);
    // Arcade (boss_direction_to_target): 16 direcciones por la razon lane / X.
    u8 a;
    if      (ay * 1000 < ax * 199)  a = 0;
    else if (ay * 1000 < ax * 668)  a = 1;
    else if (ay * 1000 < ax * 1497) a = 2;
    else if (ay * 1000 < ax * 5027) a = 3;
    else                            a = 4;
    g->vx = (s16)(((dX < 0) ? -DIR_X[a] : DIR_X[a]) / 2);
    g->vy = (s16)(((dY < 0) ? -DIR_Y[a] : DIR_Y[a]) / 4);
    if (g->vx > 0) g->dir = 1;
    else if (g->vx < 0) g->dir = -1;
}

static bool traagPickTarget(Traag* g, Player** pls, u8 nPl) {
    u8 c[4], n = 0;
    for (u8 k = 0; k < nPl && k < 4; k++)
        if (!isPlayerGameOver(pls[k])) c[n++] = k;
    if (!n) return FALSE;
    g->tgt = c[rnd(n)];
    traagAim(g, pls);
    return TRUE;
}

static void traagTauntStart(Traag* g) {
    g->state = TRAAG_TAUNT;
    g->fired = FALSE;                   // (11/12) aca marca "ya cargo el arma" (el misil lo reinicia en traagMoveDone)
    seqStart(g, TRAAG_ANIM_TAUNT, SQ_TAUNT, 4, FALSE);
}

static void traagWalkStart(Traag* g, Player** pls, u8 nPl) {
    if (!traagPickTarget(g, pls, nPl)) { traagTauntStart(g); return; }
    g->moveT = MOVE_T[rnd(8)];
    g->state = TRAAG_WALK;
    g->timer = 0;
    seqStart(g, TRAAG_ANIM_WALK, SQ_WALK, 6, TRUE);
}

static void traagWalkOnStart(Traag* g, Player** pls) {
    g->moveT = MOVE_T[rnd(8)];
    g->state = TRAAG_WALK_ON;
    g->timer = 0;
    if (isPlayerGameOver(pls[g->tgt])) { g->vx = g->vy = 0; }
    if (g->row != TRAAG_ANIM_WALK) seqStart(g, TRAAG_ANIM_WALK, SQ_WALK, 6, TRUE);
}

static void traagStandStart(Traag* g) {
    g->moveT = MOVE_T[rnd(4)];
    g->state = TRAAG_STAND;
    seqStart(g, TRAAG_ANIM_STAND, SQ_STAND, 1, FALSE);
}

static void traagNextMove(Traag* g, Player** pls, u8 nPl, u8 last) {
    s16 roll = (s16)rnd(16);
    s8 c;
    for (c = 3; c >= 0; c--) {
        roll -= NEXTM[last][(u8)c];
        if (roll < 0) break;
    }
    switch (c) {
    case 0:  traagWalkStart(g, pls, nPl); break;
    case 1:  traagWalkOnStart(g, pls); break;
    case 3:  traagTauntStart(g); break;
    default: traagStandStart(g); break;
    }
}

// Una tortuga ADELANTE, en su lane y a TRAAG_AHEAD_DX o mas.
static bool traagTurtleAhead(const Traag* g, Player** pls, u8 nPl) {
    s16 x = (s16)(g->xq >> 2), y = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        if (gabs((s16)(getPlayerY(pls[k]) - y)) > TRAAG_AHEAD_DY) continue;
        if ((s16)((plX(pls[k]) - x) * g->dir) >= TRAAG_AHEAD_DX) return TRUE;
    }
    return FALSE;
}

// Termino una movida: a veces el misil, si no la proxima.
static void traagMoveDone(Traag* g, Player** pls, u8 nPl, u8 last) {
    if (!missAnyActive() && traagTurtleAhead(g, pls, nPl) && rnd(16) < TRAAG_FIRE_IN_16) {
        g->state = TRAAG_FIRE;
        g->fired = FALSE;
        seqStart(g, TRAAG_ANIM_FIRE, SQ_FIRE, 9, FALSE);
        return;
    }
    traagNextMove(g, pls, nPl, last);
}

// Una tortuga cerca (a los lados) -> su indice, o -1.
static s8 traagCloseTurtle(const Traag* g, Player** pls, u8 nPl) {
    s16 x = (s16)(g->xq >> 2), y = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        if (gabs((s16)(getPlayerY(pls[k]) - y)) > TRAAG_CLOSE_DY) continue;
        if (gabs((s16)(plX(pls[k]) - x)) >= TRAAG_CLOSE_DX) continue;
        return (s8)k;
    }
    return -1;
}

// Arcade (rock_soldier_technodrome_think): con una tortuga cerca, cada frame
// una chance de culatazo. TRUE si lo tiro.
static bool traagThink(Traag* g, Player** pls, u8 nPl) {
    s8 k = traagCloseTurtle(g, pls, nPl);
    if (k < 0) return FALSE;
    u8 pi = playersInPlay(pls, nPl);
    pi = (pi < 1) ? 0 : (u8)((pi > 4 ? 4 : pi) - 1);
    bool weak = g->hp < 20;            // (14/11) arcade: hits_left < 0x14 (antes: menos de la mitad)
    u8 chance = weak ? REACH2[pi][g->blows] : REACH[pi][g->blows];
    if (rnd(64) >= chance) return FALSE;
    g->dir = (plX(pls[(u8)k]) >= (g->xq >> 2)) ? 1 : -1;
    g->blowV = BLOWV[pi][g->blows];
    if (++g->blows > 3) g->blows = 3;
    g->hitMask = 0;
    g->state = TRAAG_BLOW;
    seqStart(g, TRAAG_ANIM_BLOW, SQ_BLOW[g->blowV], 5, FALSE);
    return TRUE;
}

static void traagBlowHits(Traag* g, Player** pls, u8 nPl) {
    if (g->step < 1 || g->step > 3) return;
    const s8* b = BLOW_BOX[g->step - 1];
    s16 x = (s16)(g->xq >> 2), y = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        if ((g->hitMask & bit) || !playerCanBeHitAir(pls[k])) continue;
        if (gabs((s16)(getPlayerY(pls[k]) - y)) > TRAAG_BLOW_DY) continue;
        s16 fwd = (s16)((getPlayerHurtCX(pls[k]) - x) * g->dir);
        if (gabs((s16)(fwd - b[0])) > b[2] + TRAAG_TURTLE_HALF_W) continue;
        if (!zOverlap(getPlayerJumpZ(pls[k]), b[1], b[3])) continue;
        g->hitMask |= bit;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        playerHitBarsKnockdownAir(pls[k], x, TRAAG_BLOW_DMG);   // (18/11) tambien si salta (antes lo descartaba playerCanBeHit)
    }
}

static void traagKill(Traag* g) {
    g->hp = 0;
    bossMusicDeath();                  // (13/11) se corta el tema del jefe
    g->state = TRAAG_DEATH;
    g->timer = 0;
    PAL_setPalette(PAL3, traagPal, DMA);
    seqStill(g, TRAAG_ANIM_DEFEAT, 0);
    XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    // Los misiles que quedaban en el aire se van: la cadena usa sus lugares.
    for (u16 i = 0; i < MAX_TRAAG_MISSILES; i++) missHide(i);
    for (u16 i = 0; i < MAX_TRAAG_EXPLOSIONS; i++) boomRelease(i);
}

bool traagPlayerHits(Traag* g, Player** pls, u8 nPl, s8* killer) {
    if (!traagCanBeHit(g)) return FALSE;
    s16 gx = (s16)(g->xq >> 2);
    s16 gy = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        bool air = isPlayerJumpKicking(pls[k]);
        if (!playerAttackHitsBoss(pls[k], gx, gy, TRAAG_BODY_HALF_W,
                                  air ? TRAAG_AIR_BODY_H : TRAAG_BODY_H,
                                  air ? TRAAG_AIR_DY_UP : TRAAG_HIT_DY_UP,
                                  air ? TRAAG_AIR_DY_DOWN : TRAAG_HIT_DY_DOWN)) continue;
        s16 dmg = 1;      // (14/11) arcade: cada golpe resta 1, sea cual sea
        // (22/10) El mismo sonido que los robots del latigo (robot.c); (27/11) ahora boss_hit_v2 (el de todos los jefes).
        XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        g->hp -= CHEAT_DMG(dmg);   // (30/11) codigo de prueba
        if (g->hp <= 0) {
            traagKill(g);
            if (killer) *killer = (s8)k;
            return TRUE;
        }
        // Arcade (rock_soldier_struck): 28 frames golpeado, sin dano, y los
        // culatazos vuelven a contar desde 0.
        g->state = TRAAG_STRUCK;
        g->timer = 0;
        g->blows = 0;
        seqStill(g, TRAAG_ANIM_STRUCK, 0);
        return FALSE;
    }
    return FALSE;
}

static void traagRender(Traag* g) {
    s16 x = (s16)(g->xq >> 2);
    s16 y = (s16)(g->yq >> 2);
    SPR_setHFlip(g->sprite, (g->dir < 0));
    SPR_setPosition(g->sprite, x - g->camX - TRAAG_FOOT_X, y - g->camY - TRAAG_FOOT_OFFSET);
    SPR_setDepth(g->sprite, (s16)(-y));
}

// Camina con sus velocidades (no se mete encima de la tortuga en X).
static void traagMove(Traag* g, Player** pls) {
    s16 sx = tStep(&g->accX, (u16)gabs(g->vx));
    s16 sy = tStep(&g->accY, (u16)gabs(g->vy));
    s16 dX = (s16)(plX(pls[g->tgt]) - (g->xq >> 2));
    if (gabs(dX) > TRAAG_MIN_DIST || (dX >= 0) != (g->vx >= 0))
        g->xq += (g->vx < 0) ? -sx * 4 : sx * 4;
    g->yq += (g->vy < 0) ? -sy * 4 : sy * 4;
}

void traagUpdate(Traag* g, Player** pls, u8 nPl, s16 camX, s16 camY) {
    if (g->state == TRAAG_GONE && g->sprite) {       // (30/11) los restos siguen a la camara
        g->camX = camX;
        g->camY = camY;
        traagRender(g);
        return;
    }
    if (g->state == TRAAG_INACTIVE || g->state == TRAAG_GONE || !g->sprite) return;
    switch (g->state) { case TRAAG_STAND: case TRAAG_WALK: case TRAAG_WALK_ON: case TRAAG_TAUNT: case TRAAG_FIRE: case TRAAG_BLOW: case TRAAG_STRUCK: cpuAllyTarget((s16)(g->xq >> 2), (s16)(g->yq >> 2), 0); break; default: break; }   // (03/12) co-op CPU

    g->camX = camX;
    g->camY = camY;
    g->timer++;
    if (g->invuln) g->invuln--;
    bool anyone = playersInPlay(pls, nPl) > 0;

    switch (g->state) {

    case TRAAG_ENTER:
        g->dir = -1;
        if (g->enterHold) {                 // (29/10) agachado en la puerta
            g->enterHold--;
            if (!g->enterHold) seqStart(g, TRAAG_ANIM_WALK, SQ_WALK, 6, TRUE);
            break;
        }
        seqTick(g);
        g->xq -= tStep(&g->accX, TRAAG_ENTER_Q) * 4;
        if ((s16)(g->xq >> 2) <= g->arenaRight - TRAAG_ENTER_X) {
            g->xq = (s16)((g->arenaRight - TRAAG_ENTER_X) * 4);
            traagNextMove(g, pls, nPl, 0);     // arcade: la primera, parado
        }
        break;

    case TRAAG_WALK:
    case TRAAG_WALK_ON:
        seqTick(g);
        if (anyone && traagThink(g, pls, nPl)) break;
        if ((g->timer % TRAAG_AIM_EVERY) == 0) {
            if (isPlayerGameOver(pls[g->tgt])) { if (!traagPickTarget(g, pls, nPl)) g->vx = g->vy = 0; }
            else traagAim(g, pls);
        }
        traagMove(g, pls);
        if (g->moveT) { g->moveT--; break; }
        traagMoveDone(g, pls, nPl, (g->state == TRAAG_WALK) ? 1 : 2);
        break;

    case TRAAG_STAND:
        if (anyone && traagThink(g, pls, nPl)) break;
        if (g->moveT) { g->moveT--; break; }
        traagMoveDone(g, pls, nPl, 3);
        break;

    case TRAAG_TAUNT:
        seqTick(g);
        // (11/12) Reporte de testers: "el jefe del 6-1 carga el arma muchas veces y no suena". El gesto es el cuadro 1 de
        // TAUNT (levanta el arma): suena el cerrojo (clic-CLAC) al llegar a el.
        if (!g->fired && g->step >= 1) { g->fired = TRUE; sfxTraagTaunt(13); }
        if (g->seqDone) traagMoveDone(g, pls, nPl, 4);
        break;

    case TRAAG_FIRE:
        seqTick(g);
        if (!g->fired && g->step >= TRAAG_MIS_SPAWN_STEP) {
            g->fired = TRUE;
            missFire((s16)((g->xq >> 2) + g->dir * TRAAG_MIS_DX), (s16)(g->yq >> 2), g->dir);
        }
        if (g->seqDone) traagNextMove(g, pls, nPl, 5);
        break;

    case TRAAG_BLOW:
        traagBlowHits(g, pls, nPl);
        seqTick(g);
        if (g->seqDone) {
            traagNextMove(g, pls, nPl, 5);
        }
        break;

    case TRAAG_STRUCK:
        if (g->timer < TRAAG_STRUCK_T) break;
        g->invuln = TRAAG_HIT_DELAY;
        traagNextMove(g, pls, nPl, 6);
        break;

    case TRAAG_DEATH:
        if (g->timer == TRAAG_DEFEAT_WAIT)
            traagDeathBoomsStart((s16)(g->xq >> 2), (s16)(g->yq >> 2));
        if (g->timer >= TRAAG_DEFEAT_WAIT) traagDeathBoomsStep();
        if (g->timer == TRAAG_DEFEAT_HEAP) {
            seqStill(g, TRAAG_ANIM_DEFEAT, 1);     // el montoncito
            PAL_setPalette(PAL3, traagPalHeap, DMA_QUEUE);   // (30/11) menos brillante / dorado
            sfxBoom(15);
        }
        if (g->timer >= TRAAG_DEFEAT_END) {
            g->state = TRAAG_GONE;
            // (30/11) Arcade: los restos de Traag se quedan en el piso. El sprite sigue dibujandose en GONE
            // (principio de traagUpdate) y lo suelta traagRelease.
            traagMissileReleaseAll();
            return;
        }
        break;

    default:
        break;
    }

    // Parpadeo de vida baja (PAL3 es solo suya y de sus misiles).
    if (g->state != TRAAG_DEATH && bossFlashStep(&g->flashLow, g->hp, g->hpMax))
        PAL_setPalette(PAL3, g->flashLow.on ? traagPalBurn : traagPal, DMA_QUEUE);

    // Arena y lane (con la pared del nivel).
    s16 x = gclamp((s16)(g->xq >> 2), g->arenaLeft, g->arenaRight);
    if (g->state != TRAAG_ENTER) g->xq = (s16)(x * 4);
    s16 y = gclamp((s16)(g->yq >> 2), traagLaneTop(g, x), g->laneBot);
    g->yq = (s16)(y * 4);

    traagRender(g);
}

void traagRelease(Traag* g) {
    if (g->sprite) { SPR_releaseSprite(g->sprite); g->sprite = NULL; }
    g->state = TRAAG_INACTIVE;
    traagMissileReleaseAll();
}
