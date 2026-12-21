#include "granitor.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "boss_vo.h"
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "audio.h"    // boss_hit_v2_sfx, boss_scream_bebop_vo, hit_turtles, foot_soldier_explode, flame_thrower_sfx
#include "boss_flash.h"
#include "stage_level.h"   // (18/10) stageShake
#include "enemy.h"         // sprDefragLock (las explosiones comparten tiles)
#include "sfx_mix.h"

// ===========================================================================
// GRANITOR + LLAMAS — ver granitor.h
// ===========================================================================

static s16 gabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 gclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

static s16 gStep(u8* acc, u16 q) {
    u16 t = (u16)(*acc + q);
    *acc = (u8)(t & 0xFF);
    return (s16)(t >> 8);
}

static s16 gToward(s16 v, s16 to, s16 step) {
    if (v < to) return (to - v < step) ? to : (s16)(v + step);
    if (v > to) return (v - to < step) ? to : (s16)(v - step);
    return v;
}

// El jugador EN JUEGO mas cercano; si no queda ninguno, el P1.
static Player* nearestPlayer(Player** pls, u8 nPl, s16 x) {
    Player* best = pls[0];
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = gabs((s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2 - x));
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

// ---------------------------------------------------------------------------
// LLAMAS: el chorro del lanzallamas. Una cada GRAN_FLAME_EVERY frames; cada
// una avanza recta, CRECE (anim 0, a mano) y se apaga a los GRAN_FLAME_LIFE.
// ---------------------------------------------------------------------------
#define FLAME_Z   55    // (18/10) altura de la punta del arma sobre los pies (fila 85 de la celda, pies en la 140)

static struct {
    bool    active;
    Sprite* sprite;
    s16     x;             // centro (mundo)
    s16     lane;          // lane de Granitor al disparar
    s8      dir;
    u8      acc;
    u8      t;
    u8      hitMask;       // jugadores ya quemados
} flames[MAX_GRANITOR_FLAMES];

static void flameInitAll(void) {
    for (u16 i = 0; i < MAX_GRANITOR_FLAMES; i++) {
        flames[i].active = FALSE;
        flames[i].sprite = NULL;
    }
}

// (09/11) Alguna llama le pego a una tortuga en esta rafaga (rock_soldier.shot_hit).
static bool granShotHit;

static void flameFire(s16 x, s16 lane, s8 dir) {
    for (u16 i = 0; i < MAX_GRANITOR_FLAMES; i++) {
        if (flames[i].active) continue;
        // Sin sprite (VRAM llena) la llama igual quema.
        if (!flames[i].sprite)
            flames[i].sprite = SPR_addSprite(&granitor_flame, -64, -64,
                                             TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        flames[i].active  = TRUE;
        flames[i].x       = x;
        flames[i].lane    = lane;
        flames[i].dir     = dir;
        flames[i].acc     = 0;
        flames[i].t       = 0;
        flames[i].hitMask = 0;
        if (flames[i].sprite) {
            SPR_setAutoAnimation(flames[i].sprite, FALSE);
            SPR_setAnimAndFrame(flames[i].sprite, 0, 0);
            SPR_setHFlip(flames[i].sprite, dir < 0);
            SPR_setVisibility(flames[i].sprite, VISIBLE);
        }
        return;
    }
}

// (11/11) Semiancho del ataque de la llama por edad (animacion 014FC2: 2,2,3,4,4,4,3 cuadros).
static s16 flameW(u8 age) {
    return age < 2 ? 1 : age < 4 ? 5 : age < 7 ? 9 : age < 11 ? 14 : age < 15 ? 16 : age < 19 ? 14 : 12;
}

void granitorFlameUpdate(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < MAX_GRANITOR_FLAMES; i++) {
        if (!flames[i].active) continue;
        if (++flames[i].t > GRAN_FLAME_LIFE) {
            flames[i].active = FALSE;
            if (flames[i].sprite) SPR_setVisibility(flames[i].sprite, HIDDEN);
            continue;
        }
        flames[i].x += flames[i].dir * gStep(&flames[i].acc, GRAN_FLAME_Q);

        // Quema a cada tortuga una vez por llama.
        for (u8 k = 0; k < nPl; k++) {
            u8 bit = (u8)(1 << k);
            if ((flames[i].hitMask & bit) || !playerCanBeHit(pls[k])) continue;
            // (11/11) Caja del arcade: ancho que crece 1..16 (+ el de la tortuga), 12 de lane, y
            // a una tortuga parada solo le llega con la llama grande (edades 7..18).
            u8 age = (u8)(flames[i].t - 1);
            if (age < GRAN_FLAME_AGE_MIN || age > GRAN_FLAME_AGE_MAX) continue;
            s16 px = getPlayerHurtCX(pls[k]);
            if (gabs((s16)(px - flames[i].x)) > (s16)(flameW(age) + PLAYER_BODY_HALF_W)) continue;
            s16 dy = (s16)(getPlayerY(pls[k]) - flames[i].lane);
            if (gabs(dy) > GRAN_FLAME_DY) continue;
            flames[i].hitMask |= bit;
            granShotHit = TRUE;                // (09/11) la rafaga termina antes (ver GRAN_FIRE)
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerBurnHit(pls[k], flames[i].x, GRAN_FLAME_DMG);   // (18/10) queda quemada (ANIM_BURN)
        }

        if (flames[i].sprite) {
            u8 f = (u8)((flames[i].t * 7) / (GRAN_FLAME_LIFE + 1));
            SPR_setFrame(flames[i].sprite, f);
            SPR_setPosition(flames[i].sprite, flames[i].x - camX - 16,
                            flames[i].lane - FLAME_Z - 16);
            SPR_setDepth(flames[i].sprite, (s16)(-(flames[i].lane) - 1));
        }
    }
}

void granitorFlameReleaseAll(void) {
    for (u16 i = 0; i < MAX_GRANITOR_FLAMES; i++) {
        if (flames[i].sprite) { SPR_releaseSprite(flames[i].sprite); flames[i].sprite = NULL; }
        flames[i].active = FALSE;
    }
}

// ---------------------------------------------------------------------------
// (18/10) EXPLOSIONES de la muerte (como las de Krang, krang.c): cada una son
// 4 cuartos de 64x64; los de la izquierda con su arte (anim 0 arriba, 1
// abajo) y los de la derecha espejados apuntando a sus tiles. Si no hay VRAM
// para dos cuartos, uno y 3 espejos; si ni eso, esa no se ve (suena igual).
// state: 0 libre, 1 esperando su turno, 2 explotando.
// ---------------------------------------------------------------------------
static struct {
    u8      state;
    u16     wait;
    Sprite* s[4];
    u8      owner[4];
    s16     cx, cy;       // centro (mundo)
    u8      frame, tick;
} gBooms[GRAN_BOOMS];

static const s8 gBoomOff[GRAN_BOOMS][2] = {
    { 0, 0 }, { -28, -26 }, { 26, 18 }, { 8, -46 }, { -18, 22 }
};

static void gBoomRelease(u16 i) {
    for (u16 q = 0; q < 4; q++)
        if (gBooms[i].s[q]) { SPR_releaseSprite(gBooms[i].s[q]); gBooms[i].s[q] = NULL; }
}

static void gBoomsInit(void) {
    for (u16 i = 0; i < GRAN_BOOMS; i++) {
        gBooms[i].state = 0;
        for (u16 q = 0; q < 4; q++) gBooms[i].s[q] = NULL;
    }
}

static Sprite* gBoomMaster(u16 anim) {
    Sprite* s = SPR_addSprite(&granitor_boom, -128, -128, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (s) SPR_setAnimAndFrame(s, (s16)anim, 0);
    return s;
}

static Sprite* gBoomMirror(const Sprite* m, u16 anim, bool hf, bool vf) {
    if (!m) return NULL;
    Sprite* s = SPR_addSpriteEx(&granitor_boom, -128, -128,
                                TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE,
                                               m->attribut & TILE_INDEX_MASK), 0);
    if (!s) return NULL;
    SPR_setAnimAndFrame(s, (s16)anim, 0);
    SPR_setHFlip(s, hf);
    SPR_setVFlip(s, vf);
    return s;
}

static void gBoomStart(u16 i) {
    const u16 T = granitor_boom.maxNumTile;
    Sprite** sp = gBooms[i].s;
    gBooms[i].state = 2;
    gBooms[i].frame = 0;
    gBooms[i].tick = 0;
    sfxBoom(15);
    stageShake(10);
    if (SPR_getLargestFreeVRAMBlock() < T) return;
    sp[0] = gBoomMaster(0);
    if (!sp[0]) return;
    if (SPR_getLargestFreeVRAMBlock() >= T) sp[2] = gBoomMaster(1);
    if (sp[2]) {
        sp[1] = gBoomMirror(sp[0], 0, TRUE, FALSE);
        sp[3] = gBoomMirror(sp[2], 1, TRUE, FALSE);
        gBooms[i].owner[1] = 0; gBooms[i].owner[2] = 2; gBooms[i].owner[3] = 2;
    } else {
        sp[1] = gBoomMirror(sp[0], 0, TRUE,  FALSE);
        sp[2] = gBoomMirror(sp[0], 0, FALSE, TRUE);
        sp[3] = gBoomMirror(sp[0], 0, TRUE,  TRUE);
        gBooms[i].owner[1] = gBooms[i].owner[2] = gBooms[i].owner[3] = 0;
    }
    gBooms[i].owner[0] = 0;
    for (u16 q = 0; q < 4; q++) if (sp[q]) {
        SPR_setAutoAnimation(sp[q], FALSE);
        SPR_setDepth(sp[q], (s16)(SPR_MIN_DEPTH + 1 + (GRAN_BOOMS - i)));
    }
}

static void gBoomsChain(s16 x, s16 y) {
    sprDefragLock = 1;            // los espejos apuntan a la VRAM de su dueno
    for (u16 i = 0; i < GRAN_BOOMS; i++) {
        gBoomRelease(i);
        gBooms[i].state = 1;
        gBooms[i].wait = (u16)(GRAN_DEATH_SCREAM_DELAY + i * GRAN_BOOM_GAP);
        gBooms[i].cx = (s16)(x + gBoomOff[i][0]);
        gBooms[i].cy = (s16)(y - GRAN_BOOM_DZ + gBoomOff[i][1]);
    }
}

static void gBoomsUpdate(s16 camX) {
    bool live = FALSE, any = FALSE;
    for (u16 i = 0; i < GRAN_BOOMS; i++) {
        if (!gBooms[i].state) continue;
        any = TRUE;
        if (gBooms[i].state == 1) {
            if (gBooms[i].wait) { gBooms[i].wait--; live = TRUE; continue; }
            gBoomStart(i);
        } else if (++gBooms[i].tick >= GRAN_BOOM_TICKS) {
            gBooms[i].tick = 0;
            if (++gBooms[i].frame >= GRAN_BOOM_FRAMES) {
                gBoomRelease(i);
                gBooms[i].state = 0;
                continue;
            }
            for (u16 q = 0; q < 4; q++)
                if (gBooms[i].s[q]) SPR_setFrame(gBooms[i].s[q], gBooms[i].frame);
        }
        live = TRUE;
        Sprite** sp = gBooms[i].s;
        for (u16 q = 1; q < 4; q++) {
            Sprite* m = sp[gBooms[i].owner[q]];
            if (!sp[q] || !m || gBooms[i].owner[q] == q) continue;
            u16 idx = m->attribut & TILE_INDEX_MASK;
            if ((sp[q]->attribut & TILE_INDEX_MASK) != idx) SPR_setVRAMTileIndex(sp[q], idx);
        }
        s16 x0 = (s16)(gBooms[i].cx - GRAN_BOOM_HALF - camX);
        s16 y0 = (s16)(gBooms[i].cy - GRAN_BOOM_HALF);
        for (u16 q = 0; q < 4; q++)
            if (sp[q])
                SPR_setPosition(sp[q], (s16)(x0 + (q & 1) * GRAN_BOOM_HALF),
                                       (s16)(y0 + (q >> 1) * GRAN_BOOM_HALF));
    }
    if (any && !live) sprDefragLock = 0;
}

static void gBoomsReleaseAll(void) {
    bool had = FALSE;
    for (u16 i = 0; i < GRAN_BOOMS; i++) {
        if (gBooms[i].state) had = TRUE;
        gBoomRelease(i);
        gBooms[i].state = 0;
    }
    if (had) sprDefragLock = 0;
}

// ---------------------------------------------------------------------------
// GRANITOR
// ---------------------------------------------------------------------------
static u16 granPal[16], granPalBurn[16];

void granitorInit(Granitor* g) {
    memset(g, 0, sizeof(Granitor));
    g->sprite = NULL;
    g->state = GRAN_INACTIVE;
    g->dir = -1;
    g->hp = g->hpMax = diffBossHitsArcade(GRAN_HP, GRAN_HITS_PER_PLAYER);
    g->anim = 0xFF;
    g->laneTop = 142; g->laneBot = 196;
    g->topAt = NULL;
    flameInitAll();
    gBoomsInit();
}

void granitorSpawn(Granitor* g, s16 arenaLeft, s16 arenaRight, s16 laneTop, s16 laneBot,
                   GranitorTopAtFn topAt) {
    for (u16 i = 0; i < 16; i++) granPal[i] = granitor_boss.palette->data[i];
    bossFlashBurn(granPal, granPalBurn);
    PAL_setPalette(PAL3, granPal, DMA);
    bossFlashReset(&g->flashLow);
    if (!g->sprite)
        g->sprite = SPR_addSpriteSafe(&granitor_boss, -160, -160,
                                      TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    g->state = GRAN_ENTER;
    g->hp = diffBossHitsArcade(GRAN_HP, GRAN_HITS_PER_PLAYER);
    g->hpMax = g->hp;
    // (18/10) Cae desde arriba frente a la puerta del ascensor, en la mitad
    // de atras de la franja.
    g->xq = (s16)((arenaLeft + GRAN_DROP_DX) * 4);
    g->yq = (s16)((laneTop + (laneBot - laneTop) / 3) * 4);
    g->zq = GRAN_DROP_Z << 8;
    g->vz = 0;
    g->z = GRAN_DROP_Z;
    g->landed = 0;
    g->streak = 0;
    g->streakT = 0;
    g->closeCd = 0;
    g->blows = 0; g->vx = g->vy = 0; g->moveT = 0; g->walkOn = 0; g->fireT = 0;   // (09/11)
    g->fireRec = 0; g->blowKind = 0; g->punchHit = 0;                              // (11/11)
    g->dir = -1;
    g->anim = 0xFF;
    g->flash = 0;
    g->invuln = 0;
    g->timer = 0;
    g->arenaLeft = arenaLeft;
    g->arenaRight = arenaRight;
    g->laneTop = laneTop;
    g->laneBot = laneBot;
    g->topAt = topAt;
    if (g->sprite) {
        SPR_setVisibility(g->sprite, VISIBLE);
        SPR_setAutoAnimation(g->sprite, FALSE);   // pose del salto mientras cae
        SPR_setAnimAndFrame(g->sprite, GRAN_ANIM_IDLE2, 0);
        g->anim = GRAN_ANIM_IDLE2;
    }
}

bool granitorIsGone(const Granitor* g)  { return g->state == GRAN_GONE; }
bool granitorIsDying(const Granitor* g) { return g->state == GRAN_DEATH || g->state == GRAN_GONE; }

bool granitorCanBeHit(const Granitor* g) {
    // (09/11) Como en el arcade: siempre, salvo entrando, en el salto (y el temblor del
    // aterrizaje) y muriendo. Antes: solo quieto o caminando.
    return (g->state == GRAN_IDLE || g->state == GRAN_WALK || g->state == GRAN_FIRE ||
            g->state == GRAN_PUNCH || g->state == GRAN_HURT) && g->sprite;
}

static void granSetAnim(Granitor* g, u8 a, bool loop) {
    if (g->anim == a) return;
    g->anim = a;
    SPR_setAutoAnimation(g->sprite, TRUE);
    SPR_setAnimAndFrame(g->sprite, a, 0);
    SPR_setAnimationLoop(g->sprite, loop);
}

static void granManual(Granitor* g, u8 a, u8 f) {
    g->anim = a;
    SPR_setAutoAnimation(g->sprite, FALSE);
    SPR_setAnimAndFrame(g->sprite, a, f);
}

// Tope de la lane en esta X: el de la arena y el de la pared del nivel.
static s16 granLaneTop(const Granitor* g, s16 x) {
    s16 t = g->laneTop;
    if (g->topAt) {
        s16 w = g->topAt(x);
        if (w > t) t = w;
    }
    return (t > g->laneBot) ? g->laneBot : t;
}

static void granEnter(Granitor* g, GranitorState s) {
    g->state = s;
    g->timer = 0;
}

static void granToIdle(Granitor* g)  { granEnter(g, GRAN_IDLE); }
static void granToWalk(Granitor* g)  { granEnter(g, GRAN_WALK); g->accX = g->accY = 0; }

static void granKill(Granitor* g) {
    g->hp = 0;
    bossMusicDeath();                  // (13/11) se corta el tema del jefe
    granEnter(g, GRAN_DEATH);
    g->dPhase = 0;
    g->blinks = 0;
    g->z = 0;
    PAL_setPalette(PAL3, granPal, DMA);
    granManual(g, GRAN_ANIM_DAMAGE, GRAN_DMG_FLASH);
    XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
    // (27/11) El grito de muerte (el mismo de Bebop) suena ANTES de las explosiones: por CH2 prio 15
    // (las explosiones, CH2 prio 12, no lo cortan: caen a CH3), y la cadena de explosiones arranca
    // GRAN_DEATH_SCREAM_DELAY frames despues.
    XGM2_playPCMEx(boss_scream_bebop_vo, sizeof(boss_scream_bebop_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
    gBoomsChain((s16)(g->xq >> 2), (s16)(g->yq >> 2));   // (18/10)
}

// (11/11) Culatazo del arcade: 3 versiones (anims 5/9/10) segun tortugas en juego y golpes dados
// (rock_soldier_site_moves 011D1A: 0 = A rapido, 1 = B, 2 = C lento). Cada una: preparacion, brazo
// arriba (caja alta, no toca a una tortuga parada), golpe de frente y remate que pega alrededor,
// y 24 frames quieto con el arma abajo.
static const u8 granBlowKind[5][4] = { { 0, 0, 0, 0 }, { 0, 1, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 0, 2 } };
static const u8 granBlowWind[3] = { 2, 5, 6 };
static const u8 granBlowP1[3]   = { 2, 4, 3 };
static const u8 granBlowP2[3]   = { 4, 5, 5 };
static const u8 granBlowP3[3]   = { 6, 8, 9 };
#define GRAN_BLOW_HOLD     24
#define GRAN_BLOW_FRONT_X  42      // centro de la caja del golpe de frente (adelante)
#define GRAN_BLOW_FRONT_W  (21 + PLAYER_BODY_HALF_W)
#define GRAN_BLOW_AROUND_X (-5)    // centro del remate (apenas ATRAS del centro)
#define GRAN_BLOW_AROUND_W (24 + PLAYER_BODY_HALF_W)

static u8 granTurtlesIn(Player** pls, u8 nPl) {
    u8 n = 0;
    for (u8 k = 0; k < nPl; k++) if (!isPlayerGameOver(pls[k])) n++;
    if (n < 1) n = 1;
    if (n > 4) n = 4;
    return n;
}

// (18/10) Culatazo hacia 'dir' (contraataque o tortuga pegada). (11/11) 'kind' = A/B/C.
static void granStartPunch(Granitor* g, s8 dir, u8 kind) {
    g->dir = dir;
    g->blowKind = kind;
    g->punchHit = 0;
    granEnter(g, GRAN_PUNCH);
    granManual(g, GRAN_ANIM_PUNCH, 0);
}

// (09/11) granCloseDir (el culatazo de cercania con espera fija) lo reemplaza granTryBlow.

bool granitorPlayerHits(Granitor* g, Player** pls, u8 nPl, s8* killer) {
    if (!granitorCanBeHit(g) || g->invuln) return FALSE;
    s16 gx = (s16)(g->xq >> 2);
    s16 gy = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        s16 top = isPlayerJumping(pls[k]) ? GRAN_BODY_TOP_AIR : GRAN_BODY_TOP;
        if (!playerAttackHitsBossBand(pls[k], (s16)(gx + g->dir * GRAN_BODY_DX), gy, GRAN_BODY_HALF_W,
                                      (s16)(-top), (s16)(-GRAN_BODY_BOT),
                                      GRAN_HIT_DY_UP, GRAN_HIT_DY_DOWN)) continue;
        s16 dmg = 1;      // (14/11) arcade: cada golpe resta 1, sea cual sea
        // (22/10) Gustavo: el mismo sonido que los robots del latigo (Roadkill
        // Rodney, robot.c) cuando les pegas. Antes: hit_foot_sfx (rock soldier).
        // (27/11) Ahora boss_hit_v2, el golpe de todos los jefes (tanto con golpes aereos como del suelo:
        // los dos pasan por aca).
        XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        g->hp -= CHEAT_DMG(dmg);   // (30/11) codigo de prueba
        g->flash = 8;
        g->invuln = GRAN_HURT_TICKS + GRAN_HIT_DELAY;    // (14/11) 28 de golpe + 8 de hit_delay
        if (g->hp <= 0) {
            granKill(g);
            if (killer) *killer = (s8)k;
            return TRUE;
        }
        g->blows = 0;      // (11/11) arcade (rock_soldier_struck): un golpe recibido reinicia la cuenta
        // (14/11) Sin anti-trabado (rachas): en el arcade un golpe siempre lo aturde y se interrumpe lo que hacia.
        granEnter(g, GRAN_HURT);
        granManual(g, GRAN_ANIM_DAMAGE, GRAN_DMG_FLASH);
        return FALSE;
    }
    return FALSE;
}

static void granitorRender(Granitor* g) {
    s16 x = (s16)(g->xq >> 2);
    s16 y = (s16)(g->yq >> 2);
    SPR_setHFlip(g->sprite, (g->dir < 0));
    SPR_setPosition(g->sprite, x - g->camX - GRAN_FRAME_W / 2, y - g->z - GRAN_FOOT_OFFSET);
    SPR_setDepth(g->sprite, (s16)(-y));
    SPR_setVisibility(g->sprite, (g->flash & 1) ? HIDDEN : VISIBLE);
}

// ---------------------------------------------------------------------------
// (09/11) IA DEL ARCADE (rock_soldier_site_*, ROM 01154E-011F94). Tablas leidas de la ROM:
//   proxima jugada: un 0-15 contra los pesos de la fila de la jugada anterior (011C42), de
//     "saltar" hacia "caminar": caminar / seguir caminando / quedarse / saltar.
//   duracion: 24 32 40 48 56 64 96 128 (011DF2): caminar al azar entre las 8, quedarse entre
//     las 4 primeras; el salto, 40 (sube a 4 px/f, cae 0,5 px/f2, el resto tiembla el piso).
//   caminata: apunta a su tortuga cada 16 frames en 16 direcciones (011EB2: 0x200) y se mueve
//     un frame si y otro no = 1 px/f (aca x 0,94, el fondo del port).
//   fin de cada jugada: con una tortuga ADELANTE a 0x8C o menos y a 0x0B de lane, RAFAGA de
//     32/48/64/80 frames (011DEE), un tiro cada 4; pasados 32 corta si alguno pego. (El del
//     arcade tira con un arma; aca el arte es un lanzallamas: los tiros son las llamas.)
//   culatazo: tortuga a 0x3C en X y 0x0C de lane, cada frame con chance /64 de 01175A por
//     tortugas en juego, golpes ya dados y si esta adelante o atras.
// ---------------------------------------------------------------------------
static const u8 granChances[7][4] = {
    { 10, 0, 6, 0 }, { 4, 10, 4, 0 }, { 6, 6, 4, 0 }, { 8, 0, 3, 5 },
    { 10, 0, 6, 0 }, { 12, 0, 4, 0 }, { 10, 0, 6, 0 },
};
static const u8 granMoveTimes[8] = { 24, 32, 40, 48, 56, 64, 96, 128 };
static const u8 granBursts[4]    = { 32, 48, 64, 80 };
static const u8 granReach[40] = {
    32, 16, 32, 16, 32, 16, 32, 16, 36, 16, 24, 12,  8,  8,  8,  8, 48, 24, 40, 20,
    24, 16,  8,  8, 52, 28, 48, 20, 40, 16, 32, 12, 56, 32, 52, 24, 48, 24, 40, 16,
};
// 16 direcciones (0 = derecha, sentido de la lane que crece), Q8 por frame: 0x200 cada 2
// frames x 0,94 = 240.
static const s16 granDirX[16] = { 240, 222, 170,  92,   0,  -92, -170, -222, -240, -222, -170,  -92,    0,   92,  170,  222 };
static const s16 granDirY[16] = {   0,  92, 170, 222, 240,  222,  170,   92,    0,  -92, -170, -222, -240, -222, -170,  -92 };
#define GRAN_AHEAD_DX     140          // 0x8C
#define GRAN_AHEAD_DY      11          // 0x0B
#define GRAN_CLOSE_DX      60          // 0x3C
#define GRAN_FIRE_MIN      32
#define GRAN_FIRE_EVERY     4
#define GRAN_FIRE_SFX_EVERY 3          // (27/11) suena el chorro cada 3 llamas (12 frames): 3 veces por rafaga
#define GRAN_JUMP_T        40          // 0x28: salto + temblor
#define GRAN_JUMP_V      1024          // 4 px/f (Q8)
#define GRAN_JUMP_G       128          // 0,5 px/f2
#define GRAN_ENTER_SHAKE   40

static s16 gStepS(u8* acc, s16 v) {
    if (v >= 0) return gStep(acc, (u16)v);
    return (s16)-gStep(acc, (u16)-v);
}

static void granAim(Granitor* g, s16 dX, s16 dY) {
    s32 best = -0x7FFFFFFF; u8 bi = 0;
    for (u8 i = 0; i < 16; i++) {
        s32 d = (s32)dX * granDirX[i] + (s32)dY * granDirY[i];
        if (d > best) { best = d; bi = i; }
    }
    g->vx = granDirX[bi]; g->vy = granDirY[bi];
}

static void granStartJump(Granitor* g) {
    granEnter(g, GRAN_JUMP);
    g->moveT = GRAN_JUMP_T;
    g->vz = GRAN_JUMP_V;
    g->zq = 0;
    g->landed = 0;
    granManual(g, GRAN_ANIM_IDLE2, 0);
}

// La proxima jugada segun la anterior (fila de granChances).
static void granNextMove(Granitor* g, u8 row, s16 dX, s16 dY) {
    u8 roll = (u8)(random() & 15);
    s8 c = 3;
    for (;;) {
        u8 ch = granChances[row][(u8)c];
        if (roll < ch) break;
        roll = (u8)(roll - ch);
        if (--c < 0) { c = 2; break; }
    }
    switch (c) {
    case 0:                                        // camina hacia su tortuga
        granToWalk(g); g->walkOn = 0;
        granAim(g, dX, dY);
        g->moveT = granMoveTimes[random() & 7];
        break;
    case 1:                                        // sigue caminando
        granToWalk(g); g->walkOn = 1;
        if (!g->vx && !g->vy) granAim(g, dX, dY);
        g->moveT = granMoveTimes[random() & 7];
        break;
    case 3:
        granStartJump(g);
        break;
    default:                                       // se queda
        granToIdle(g);
        g->moveT = granMoveTimes[random() & 3];
        break;
    }
}

// Termino una jugada (1 caminar, 2 seguir, 3 quedarse, 4 saltar): rafaga si hay una
// tortuga adelante a tiro, si no la proxima.
static void granMoveDone(Granitor* g, Player** pls, u8 nPl, u8 last, s16 dX, s16 dY) {
    s16 x = (s16)(g->xq >> 2), y = (s16)(g->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k]) || !playerCanBeHit(pls[k])) continue;
        s16 fx = (s16)((getPlayerHurtCX(pls[k]) - x) * g->dir);
        s16 fy = (s16)(getPlayerY(pls[k]) - y);
        if (fx < 0 || fx >= GRAN_AHEAD_DX || gabs(fy) >= GRAN_AHEAD_DY) continue;   // (11/11) estricto (ROM: < 0x8C, < 0x0B)
        granEnter(g, GRAN_FIRE);
        granManual(g, GRAN_ANIM_FIRE, 0);
        g->fireT = granBursts[random() & 3];
        g->fireRec = 0;
        granShotHit = FALSE;
        return;
    }
    granNextMove(g, last, dX, dY);
}

// Culatazo con chance (arcade) a la tortuga pegada: 0x3C en X, 0x0C de lane.
static bool granTryBlow(Granitor* g, Player** pls, u8 nPl) {
    if (g->closeCd) return FALSE;
    s16 x = (s16)(g->xq >> 2), y = (s16)(g->yq >> 2);
    u8 tip = granTurtlesIn(pls, nPl);
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k]) || !playerCanBeHit(pls[k])) continue;
        s16 dx = (s16)(getPlayerHurtCX(pls[k]) - x);
        s16 dy = (s16)(getPlayerY(pls[k]) - y);
        // (11/11) Estricto como la ROM (dx < 0x3C, dy < 0x0C).
        if (gabs(dx) >= GRAN_CLOSE_DX || gabs(dy) >= GRAN_CLOSE_DY) continue;
        // (14/11) ROM (rock_soldier_site_think): +1 al indice cuando MIRA a la tortuga (antes estaba invertido:
        // sumaba 1 cuando la tenia a la espalda). Pegada de frente: 25% por cuadro; a la espalda: 50%.
        u8 facing = (((dx >= 0) ? 1 : -1) == g->dir) ? 1 : 0;
        u8 idx = (u8)(tip * 4 + g->blows * 2 + facing);
        if (idx >= sizeof(granReach)) idx = sizeof(granReach) - 1;
        if ((u8)(random() & 63) >= granReach[idx]) return FALSE;
        u8 kind = granBlowKind[tip][g->blows];     // (11/11) antes de contar este golpe, como la ROM
        if (++g->blows >= 4) g->blows = 3;
        g->closeCd = GRAN_CLOSE_CD;
        granStartPunch(g, (dx >= 0) ? 1 : -1, kind);
        return TRUE;
    }
    return FALSE;
}

void granitorUpdate(Granitor* g, Player** pls, u8 nPl, s16 camX) {
    if (g->state == GRAN_GONE && g->sprite) {       // (30/11) el montoncito sigue a la camara
        g->camX = camX;
        granitorRender(g);
        return;
    }
    if (g->state == GRAN_INACTIVE || g->state == GRAN_GONE || !g->sprite) return;
    switch (g->state) { case GRAN_IDLE: case GRAN_WALK: case GRAN_FIRE: case GRAN_PUNCH: case GRAN_JUMP: case GRAN_HURT: cpuAllyTarget((s16)(g->xq >> 2), (s16)(g->yq >> 2), 0); break; default: break; }   // (03/12) co-op CPU

    g->camX = camX;
    s16 x  = (s16)(g->xq >> 2);
    s16 y  = (s16)(g->yq >> 2);
    Player* tgt = nearestPlayer(pls, nPl, x);
    s16 px = (s16)(getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2);
    s16 py = getPlayerY(tgt);
    s16 dX = (s16)(px - x);
    s16 dY = (s16)(py - y);
    bool gameOn = !isPlayerGameOver(tgt);

    g->timer++;
    if (g->flash)    g->flash--;
    if (g->invuln)   g->invuln--;
    if (g->closeCd && g->state != GRAN_PUNCH) g->closeCd--;
    gBoomsUpdate(camX);

    switch (g->state) {

    case GRAN_ENTER:
        // (18/10) Cae desde arriba frente a la puerta; al tocar el piso
        // tiembla la pantalla y se queda un momento agachado.
        g->dir = (dX >= 0) ? 1 : -1;
        if (!g->landed) {
            g->vz -= GRAN_GRAV_Q * 2;
            g->zq += g->vz;
            if (g->zq <= 0) {
                g->zq = 0;
                g->landed = 1;
                g->timer = 0;
                stageShake(GRAN_SHAKE_LAND);
                sfxBoom(15);
                granManual(g, GRAN_ANIM_IDLE1, 0);
            }
            g->z = (s16)(g->zq >> 8);
        } else if (g->timer >= GRAN_ENTER_SHAKE) {
            granNextMove(g, 0, dX, dY);            // (09/11) la primera jugada
        } else {
            stageShake(2);                         // (09/11) tiembla los 40 frames del aterrizaje
        }
        break;

    // (09/11) De aca en adelante, la IA del arcade (ver granNextMove / granMoveDone).
    case GRAN_IDLE:                                // se queda
        granSetAnim(g, GRAN_ANIM_IDLE1, TRUE);
        g->dir = (dX >= 0) ? 1 : -1;
        if (!gameOn) break;
        if (granTryBlow(g, pls, nPl)) break;
        if (g->moveT) g->moveT--;
        else granMoveDone(g, pls, nPl, 3, dX, dY);
        break;

    case GRAN_WALK: {
        granSetAnim(g, GRAN_ANIM_WALK, TRUE);
        if (!gameOn) break;
        if (granTryBlow(g, pls, nPl)) break;
        if ((g->timer & 15) == 0) granAim(g, dX, dY);      // apunta cada 16 frames
        if (g->vx) g->dir = (g->vx > 0) ? 1 : -1;
        s16 sx = gStepS(&g->accX, g->vx);
        s16 sy = gStepS(&g->accY, g->vy);
        if (gabs(dX) > GRAN_MIN_DIST || ((sx > 0) != (dX > 0))) g->xq += sx * 4;
        g->yq += sy * 4;
        if (g->moveT) g->moveT--;
        else granMoveDone(g, pls, nPl, g->walkOn ? 2 : 1, dX, dY);
        break;
    }

    case GRAN_FIRE:
        // Rafaga: un tiro (llama) cada 4 frames; pasados los 32 corta si alguno pego.
        // (11/11) Terminada la rafaga el arcade deja el arma abajo 16 frames (anim 4) antes de
        // la proxima jugada: una ventana para acercarse.
        if (g->fireRec) {
            if (--g->fireRec == 0) granNextMove(g, 5, dX, dY);
            break;
        }
        if ((g->timer % GRAN_FIRE_EVERY) == 1) {
            flameFire((s16)(x + g->dir * GRAN_FLAME_DX), y, g->dir);
            // (27/11) Suena flame_thrower (0,93 s) una y otra vez mientras dura la rafaga: cada nueva
            // pasada corta a la anterior (misma prioridad), asi que se oyen "una detras de otra".
            // CH2 prio 8 (las explosiones 12 y las voces 15 la pisan); si CH2 esta ocupado, CH3 prio 8.
            if (((g->timer / GRAN_FIRE_EVERY) % GRAN_FIRE_SFX_EVERY) == 0) {
                if (!XGM2_playPCMEx(flame_thrower_sfx, sizeof(flame_thrower_sfx), SOUND_PCM_CH2, 8, TRUE, FALSE))
                    XGM2_playPCMEx(flame_thrower_sfx, sizeof(flame_thrower_sfx), SOUND_PCM_CH3, 8, TRUE, FALSE);
            }
        }
        if (g->timer >= g->fireT || (g->timer >= GRAN_FIRE_MIN && granShotHit))
            g->fireRec = GRAN_FIRE_RECOVER;
        break;

    case GRAN_PUNCH: {
        // (11/11) Tiempos y cajas de la ROM (ver granBlow*): preparacion, brazo arriba, golpe de
        // frente (9..75 px adelante), remate (de 41 detras a 31 adelante) y 24 frames quieto.
        // El primer tramo que alcanza a una tortuga parada la golpea; una vez por culatazo.
        u8 kd = g->blowKind;
        u8 e1 = granBlowWind[kd];
        u8 e2 = (u8)(e1 + granBlowP1[kd]);
        u8 e3 = (u8)(e2 + granBlowP2[kd]);
        u8 e4 = (u8)(e3 + granBlowP3[kd]);
        u8 f = (g->timer <= e1) ? 0 : (g->timer <= e2) ? 1 : (g->timer <= e3) ? 2 : 3;
        SPR_setFrame(g->sprite, f);
        if (g->timer > e2 && g->timer <= e4) {
            bool front = (g->timer <= e3);
            s16 hx = (s16)(x + g->dir * (front ? GRAN_BLOW_FRONT_X : GRAN_BLOW_AROUND_X));
            s16 hw = front ? GRAN_BLOW_FRONT_W : GRAN_BLOW_AROUND_W;
            for (u8 k = 0; k < nPl; k++) {
                if ((g->punchHit >> k) & 1) continue;
                if (!playerCanBeHit(pls[k])) continue;
                s16 kx = getPlayerHurtCX(pls[k]);
                if (gabs((s16)(kx - hx)) > hw) continue;
                s16 ky = (s16)(getPlayerY(pls[k]) - y);
                if (gabs(ky) > GRAN_BLOW_DY) continue;
                g->punchHit |= (u8)(1 << k);
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                playerHitBarsKnockdown(pls[k], x, GRAN_PUNCH_DMG);
            }
        }
        if (g->timer >= e4 + GRAN_BLOW_HOLD) granNextMove(g, 5, dX, dY);
        break;
    }

    case GRAN_JUMP:
        // (09/11) Salto en el lugar (arcade): sube a 4 px/f, cae 0,5 px/f2; al caer suena y
        // tiembla el piso lo que queda de los 40 frames. No le saca vida a nadie (antes si:
        // una barra a toda tortuga parada). No se le puede pegar hasta que termina.
        if (g->moveT) g->moveT--;
        if (!g->landed) {
            g->zq += g->vz;
            g->vz -= GRAN_JUMP_G;
            if (g->zq <= 0) {
                g->zq = 0;
                g->landed = 1;
                sfxBoom(15);
                granManual(g, GRAN_ANIM_IDLE1, 0);
            }
            g->z = (s16)(g->zq >> 8);
        } else {
            stageShake(2);
            if (!g->moveT) granMoveDone(g, pls, nPl, 4, dX, dY);
        }
        break;

    case GRAN_HURT:
        if (g->timer >= GRAN_HURT_TICKS) {
            if (!granTryBlow(g, pls, nPl)) granNextMove(g, 6, dX, dY);   // (11/11) fila 6 (recuperarse), como la ROM
        }
        break;

    case GRAN_DEATH:
        g->flash = 0;
        if (g->dPhase == 0) {
            if (g->timer > 8) {
                g->timer = 0;
                g->blinks++;
                SPR_setFrame(g->sprite, (g->blinks & 1) ? GRAN_DMG_FLASH : GRAN_DMG_BREAK);
                if (g->blinks >= GRAN_DEATH_BLINK * 2) {
                    g->dPhase = 1;
                    SPR_setFrame(g->sprite, GRAN_DMG_BREAK);
                }
            }
        } else if (g->dPhase == 1) {
            if (g->timer > GRAN_DEATH_BREAK_T) {
                g->dPhase = 2;
                g->timer = 0;
                SPR_setFrame(g->sprite, GRAN_DMG_PILE);
                sfxBoom(15);
            }
        } else if (g->timer > GRAN_DEATH_PILE_T) {
            gBoomsReleaseAll();                  // (18/10)
            g->state = GRAN_GONE;
            // (30/11) Arcade: el montoncito de rocas se queda en el piso. El sprite (cuadro GRAN_DMG_PILE) sigue
            // dibujandose en GONE (ver el principio de granitorUpdate) y lo suelta granitorRelease.
            g->flash = 0;
            SPR_setVisibility(g->sprite, VISIBLE);
            granitorFlameReleaseAll();
            return;
        }
        break;

    default:
        break;
    }

    // Parpadeo de vida baja (PAL3 es solo suya y de sus llamas).
    if (g->state != GRAN_DEATH && bossFlashStep(&g->flashLow, g->hp, g->hpMax))
        PAL_setPalette(PAL3, g->flashLow.on ? granPalBurn : granPal, DMA_QUEUE);

    // Arena y lane (con la pared del nivel).
    x = gclamp((s16)(g->xq >> 2), g->arenaLeft, g->arenaRight);
    g->xq = (s16)(x * 4);
    y = gclamp((s16)(g->yq >> 2), granLaneTop(g, x), g->laneBot);
    g->yq = (s16)(y * 4);

    granitorRender(g);
}

void granitorRelease(Granitor* g) {
    if (g->sprite) { SPR_releaseSprite(g->sprite); g->sprite = NULL; }
    g->state = GRAN_INACTIVE;
    granitorFlameReleaseAll();
    gBoomsReleaseAll();
}
