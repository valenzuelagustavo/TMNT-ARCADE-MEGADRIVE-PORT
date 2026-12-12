#include "shredder_boss.h"
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "difficulty.h"  // (20/10) vida segun jugadores
#include "audio.h"    // boss_hit, hit_turtles, shredder_laugh_sfx, shredder_death_vo, ...

// ===========================================================================
// SHREDDER (jefe final) — ver shredder_boss.h
// ===========================================================================

static s16 sabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 sclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

static s16 sStep(u8* acc, u16 q) {
    u16 t = (u16)(*acc + q);
    *acc = (u8)(t & 0xFF);
    return (s16)(t >> 8);
}

static s16 sToward(s16 v, s16 to, s16 step) {
    if (v < to) return (to - v < step) ? to : (s16)(v + step);
    if (v > to) return (v - to < step) ? to : (s16)(v - step);
    return v;
}

// La mas cercana, prefiriendo las que estan en juego (no KO) (13/10).
static s16 playerDist(Player* p, s16 x) {
    s16 d = sabs((s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2 - x));
    if (p->state == STATE_KO) d = (s16)(d + 1000);
    return d;
}

static Player* nearestPlayer(Player** pls, u8 nPl, s16 x) {
    Player* best = pls[0];
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 d = playerDist(pls[k], x);
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

// (21/10) La segunda mas cercana (si queda una sola en juego, esa).
static Player* secondPlayer(Player** pls, u8 nPl, s16 x) {
    Player* first = nearestPlayer(pls, nPl, x);
    Player* best = first;
    s16 bestD = 0x7FFF;
    for (u8 k = 0; k < nPl; k++) {
        if (pls[k] == first || isPlayerGameOver(pls[k])) continue;
        s16 d = playerDist(pls[k], x);
        if (d < bestD) { bestD = d; best = pls[k]; }
    }
    return best;
}

// (13/10) "En el piso" = DERRIBADA (se va a levantar): ahi la espera. Antes
// era "no se le puede pegar", y eso incluia el parpadeo al reaparecer despues
// de perder una vida: los dos Shredder se quedaban quietos esperando ~2 s.
static bool isDown(const Player* p) { return p->state == STATE_KNOCKED_DOWN; }
// Perdio una vida y todavia no reaparecio (tirada, esfumandose, invisible):
// no la ataca, solo se acomoda.
static bool isOut(const Player* p) { return isPlayerGameOver(p) || p->state == STATE_KO; }

// Ataques 1-4: ticks de cada frame, frame desde el que pega, alcance y si
// derriba.
static const u8 atkTicks[4][4] = { { 5, 5, 5, 9 }, { 4, 4, 2, 8 }, { 4, 4, 3, 10 }, { 4, 4, 3, 8 } };
static const u8 atkHitFrame[4] = { 2, 2, 2, 2 };
// (03/12) Alcance por CUADRO: punta de la espada medida en la hoja (px desde los
// pies) + 8 (la hurtbox de la tortuga mide 12 de semiancho: se pega si la punta
// la roza). Antes: un unico alcance por ataque {64, 46, 46, 50}, que en la
// estocada se quedaba a 15-23 px de la punta que se dibuja.
static const u8 atkReachF[4][4] = {
    {  0,  0, 81, 87 },    // 1 estocada   (punta 73 / 79)
    {  0,  0, 57, 43 },    // 2 tajo arriba (49 / 35)
    {  0,  0, 51, 36 },    // 3 tajo        (43 / 28)
    {  0,  0, 42, 49 },    // 4 barrida     (34 / 41)
};
static const u8 atkKnock[4]    = { 0, 1, 0, 1 };

// El rayo: ticks de cada frame (40 en total) y hasta donde llega.
static const u8 beamTicks[10]  = { 3, 2, 3, 2, 5, 5, 5, 5, 5, 5 };
static const u16 beamReach[10] = { 40, 71, 104, 139, 171, 200, 234, 265, 269, 268 };

#define SHRED_NO_RETURN 0xFFFF

// Un solo rayo a la vez entre el verdadero y la copia.
static ShredderBoss* rayOwner = NULL;

// (13/10) Flash de golpe: la paleta de Shredder (PAL2) en blanco 2 frames y
// aclarada 2 mas. La comparten el verdadero y la copia, asi que destellan
// los dos (es un instante).
static u8  hitFlash;
static u8  hitFlashOn;
static u16 palWhite[16], palLight[16];

static u16 lighten(u16 col) {
    u16 out = 0;
    for (u16 sh = 0; sh < 12; sh += 4) {
        u16 ch = (u16)((col >> sh) & 0xE);
        ch = (u16)(((ch + 0xE) >> 1) & 0xE);
        out |= (u16)(ch << sh);
    }
    return out;
}

static void hitFlashStart(void) { hitFlash = SHRED_HIT_FLASH; }

void shredderFxUpdate(void) {
    if (!hitFlash) {
        if (hitFlashOn) {
            PAL_setColors(32, shredder_boss.palette->data, 16, DMA_QUEUE);
            hitFlashOn = 0;
        }
        return;
    }
    const u16* pal = (hitFlash > SHRED_HIT_FLASH / 2) ? palWhite : palLight;
    PAL_setColors(32, pal, 16, DMA_QUEUE);
    hitFlashOn = 1;
    hitFlash--;
}

static u8 animOf(const ShredderBoss* s, u8 a) {
    if (!s->bare) return a;
    if (a <= SHRED_ANIM_ATK1 + 3) return (u8)(SHRED_ANIM_BARE + a);
    if (a == SHRED_ANIM_HURT) return SHRED_ANIM_B_HURT;
    return a;
}

static void setFrame(ShredderBoss* s, u8 anim, u8 frame) {
    SPR_setAnimAndFrame(s->sprite, animOf(s, anim), frame);
}

static void enter(ShredderBoss* s, ShredState st) {
    s->state = st;
    s->timer = 0;
    s->hitMask = 0;
}

void shredderInit(ShredderBoss* s) {
    memset(s, 0, sizeof(ShredderBoss));
    s->state = SHRED_INACTIVE;
    rayOwner = NULL;
    s->dir = -1;
    hitFlash = hitFlashOn = 0;
    const u16* src = shredder_boss.palette->data;
    for (u16 i = 0; i < 16; i++) {
        palWhite[i] = (i == 0) ? src[0] : 0xEEE;
        palLight[i] = (i == 0) ? src[0] : lighten(src[i]);
    }
}

static void hideExtras(ShredderBoss* s) {
    s->beamOn = 0;
    if (rayOwner == s) rayOwner = NULL;
    if (s->beamA) SPR_setVisibility(s->beamA, HIDDEN);
    if (s->beamB) SPR_setVisibility(s->beamB, HIDDEN);
    if (s->fx)    SPR_setVisibility(s->fx, HIDDEN);
}

static void appear(ShredderBoss* s, s16 x, s16 y) {
    s->xq = (s16)(x * 4);
    s->yq = (s16)(y * 4);
    s->hp = diffBossHp(s->clone ? SHRED_CLONE_HP : SHRED_HP);
    diffBossTrack(&s->hp);
    s->bare = FALSE;
    s->hits = 0;
    s->rayReady = 0;
    s->rayWait = diffCooldown(SHRED_RAY_WAIT);   // (03/12) primer rayo a los ~9 s
    s->knockHits = SHRED_KNOCK_HITS;
    s->knockT = 0;
    s->invuln = s->flash = 0;
    hideExtras(s);
    enter(s, SHRED_APPEAR);
    if (!s->sprite)
        s->sprite = SPR_addSpriteSafe(&shredder_boss, -160, -160, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (s->sprite) {
        SPR_setAutoAnimation(s->sprite, FALSE);
        setFrame(s, SHRED_ANIM_APPEAR, 0);
        SPR_setVisibility(s->sprite, VISIBLE);
    }
}

void shredderSpawn(ShredderBoss* s, s16 x, s16 y, s16 arenaL, s16 arenaR, s16 laneT, s16 laneB,
                   bool clone) {
    PAL_setPalette(PAL2, shredder_boss.palette->data, DMA);
    s->clone = clone;
    s->arenaL = arenaL; s->arenaR = arenaR;
    s->laneT = laneT;   s->laneB = laneB;
    s->dir = -1;
    s->backTimer = 0;
    // (03/12) El verdadero se materializa dentro del portal: puede nacer por arriba del tope de la lane
    // (SHRED_PORTAL_RISE) y despues baja (ver el final de shredderUpdate). La copia, siempre en la lane.
    appear(s, sclamp(x, arenaL, arenaR),
           sclamp(y, clone ? laneT : (s16)(laneT - SHRED_PORTAL_RISE), laneB));
    // La risa del verdadero la toca level9_1 (bossVoStart, antes del tema).
    if (clone)
        XGM2_playPCMEx(shredder_laugh_sfx, sizeof(shredder_laugh_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE);
}

// (13/10) El verdadero esta en algo que se puede cortar para separarse.
static bool canSplit(const ShredderBoss* o) {
    return o && o->sprite && !o->beamOn &&
           (o->state == SHRED_STANCE || o->state == SHRED_WALK || o->state == SHRED_WAIT);
}

bool shredderSpawnSplit(ShredderBoss* c, ShredderBoss* o,
                        s16 arenaL, s16 arenaR, s16 laneT, s16 laneB) {
    if (!canSplit(o)) return FALSE;
    c->clone = TRUE;
    c->arenaL = arenaL; c->arenaR = arenaR;
    c->laneT = laneT;   c->laneB = laneB;
    c->backTimer = 0;
    c->twin = o;
    o->twin = c;
    s16 x = (s16)(o->xq >> 2);
    s16 y = (s16)(o->yq >> 2);
    appear(c, x, y);                 // vida, casco, sprite (en el mismo lugar)
    c->dir = o->dir;
    // El verdadero se corre a la derecha y la copia a la izquierda.
    s16 oTo, cTo;
    if (c->second) {
        // (21/10) La 2da copia (4 jugadores) sale hacia la derecha.
        oTo = sclamp((s16)(x - SHRED_SPLIT_ORIG_DX), arenaL, arenaR);
        cTo = (s16)(oTo + SHRED_CLONE_DX);
        if (cTo > arenaR) { cTo = arenaR; oTo = sclamp((s16)(cTo - SHRED_CLONE_DX), arenaL, arenaR); }
    } else {
        oTo = sclamp((s16)(x + SHRED_SPLIT_ORIG_DX), arenaL, arenaR);
        cTo = (s16)(oTo - SHRED_CLONE_DX);
        if (cTo < arenaL) { cTo = arenaL; oTo = sclamp((s16)(cTo + SHRED_CLONE_DX), arenaL, arenaR); }
    }
    o->splitTo = oTo;
    c->splitTo = cTo;
    o->accX = c->accX = 0;
    enter(o, SHRED_SPLIT);
    enter(c, SHRED_SPLIT);
    if (c->sprite) setFrame(c, SHRED_ANIM_IDLE, 0);
    XGM2_playPCMEx(shredder_laugh_sfx, sizeof(shredder_laugh_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE);
    return TRUE;
}

bool shredderIsDying(const ShredderBoss* s) { return s->state == SHRED_DEATH || s->state == SHRED_GONE; }
bool shredderIsGone(const ShredderBoss* s)  { return s->state == SHRED_GONE; }
bool shredderIsReady(const ShredderBoss* s) {
    return s->state != SHRED_INACTIVE && s->state != SHRED_APPEAR;
}

static bool canBeHit(const ShredderBoss* s) {
    if (!s->sprite || s->invuln) return FALSE;
    // (03/12) Tambien alineandose y cargando el rayo. (12/12) Se lo puede golpear (recibe el dano) pero el golpe YA NO cancela
    // el rayo (ver shredderPlayerHits).
    return s->state == SHRED_WALK || s->state == SHRED_RAYLINE || s->state == SHRED_RAY ||
           (s->state == SHRED_ATTACK && s->atk < 3);
}

static void helmetOff(ShredderBoss* s, s16 x, s16 y) {
    s->bare = TRUE;
    if (!s->helmet)
        s->helmet = SPR_addSprite(&shredder_helmet, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    s->helmX = x;
    s->helmY = y;
    s->helmZ = 70 << 4;
    s->helmVz = 48;
    s->helmDir = (s8)-s->dir;
    s->helmT = 0;
    if (s->helmet) {
        SPR_setAutoAnimation(s->helmet, FALSE);     // (03/12) 4 cuadros girando, a mano
        SPR_setAnimAndFrame(s->helmet, 0, 0);
        SPR_setVisibility(s->helmet, VISIBLE);
    }
}

static void startDeath(ShredderBoss* s) {
    hideExtras(s);
    enter(s, SHRED_DEATH);
    if (!s->clone) {
        XGM2_stop();
        XGM2_playPCMEx(shredder_death_vo, sizeof(shredder_death_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
    }
}

bool shredderPlayerHits(ShredderBoss* s, Player** pls, u8 nPl, s8* killer) {
    if (!canBeHit(s)) return FALSE;
    s16 x = (s16)(s->xq >> 2);
    s16 y = (s16)(s->yq >> 2);
    for (u8 k = 0; k < nPl; k++) {
        if (!playerAttackHitsBoss(pls[k], (s16)(x + s->dir * SHRED_BODY_DX), y, SHRED_BODY_HALF_W,
                                  SHRED_BODY_H, SHRED_BODY_DY, SHRED_BODY_DY)) continue;
        s16 dmg = isPlayerSpecialAttack(pls[k]) ? SHRED_SPECIAL_DMG
                : (isPlayerJumpKicking(pls[k]) ? SHRED_JUMPKICK_DMG : 1);
        XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);   // (27/11) antes hit_turtles
        s->hp -= CHEAT_DMG(dmg);   // (30/11) codigo de prueba
        s->invuln = SHRED_INVULN;
        hitFlashStart();                 // (13/10) flash blanco cortito
        u8 hurtAnim = SHRED_ANIM_HURT;
        bool armorBreak = FALSE;
        if (!s->bare) {
            if (s->clone) {
                if (s->hp < diffBossHp(SHRED_HELMET_HP)) {
                    helmetOff(s, x, y);
                    hurtAnim = 0xFF;                 // este golpe: el de casco
                }
            } else if (s->hp < diffBossHp(SHRED_ARMOR_HP)) {
                armorBreak = TRUE;                   // (03/12) el verdadero suelta la armadura
            }
        }
        if (s->hp <= 0) {
            s->hp = 0;
            if (s->clone) {
                hideExtras(s);
                enter(s, SHRED_DOWN);
            } else {
                startDeath(s);
            }
            if (killer) *killer = (s8)k;
            return TRUE;
        }
        // (12/12) EL RAYO NO SE CANCELA: alineandose, cargando o disparando, el golpe le saca vida (y suena, flash e invulnerabilidad
        // corta) pero no lo interrumpe: sin retroceso, sin pose de golpeado, sin contraataque y sin romper la armadura / el casco
        // en este golpe (el que viene despues de terminar el rayo, con la vida ya por debajo del umbral, lo hace). Antes (03/12,
        // arcade) un golpe lo cancelaba y reintentaba enseguida (rayWait = 1).
        if (s->state == SHRED_RAY || s->state == SHRED_RAYLINE) return FALSE;
        hideExtras(s);
        if (armorBreak) {
            helmetOff(s, x, y);              // sale volando la pieza
            s->hits = 0;
            s->knockHits = SHRED_KNOCK_HITS;
            s->knockT = 0;
            enter(s, SHRED_LOSEBAR);
            return FALSE;
        }
        // (03/12) De frente o por la espalda: lo empuja lejos de quien lo golpeo.
        s16 hx = (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2);
        s8 away = (x >= hx) ? 1 : -1;
        bool knock = FALSE;
        if (--s->knockHits == 0) { s->knockHits = SHRED_KNOCK_HITS; knock = TRUE; }
        if (++s->hits >= SHRED_COUNTER_HITS) {
            // Golpe seguido: contraataca con la estocada.
            s->hits = 0;
            s->dir = (s8)-away;              // contraataca mirando a quien lo golpeo
            enter(s, SHRED_ATTACK);
            s->atk = 0;
        } else {
            enter(s, SHRED_HURT);
            s->atk = hurtAnim;               // que frame de golpeado usar
            s->knockT = knock ? SHRED_KNOCK_T : 0;   // (03/12) cada tercer golpe lo empuja
            s->knockDir = away;
        }
        return FALSE;
    }
    return FALSE;
}

static void faceTarget(ShredderBoss* s, s16 x, s16 px) {
    if (x < px - SHRED_TURN_DZ) s->dir = 1;
    else if (x > px + SHRED_TURN_DZ) s->dir = -1;
}

static void startAttack(ShredderBoss* s, u8 n) {
    enter(s, SHRED_ATTACK);
    s->atk = n;
}

static bool canRay(const ShredderBoss* s) {
    return !s->bare && (rayOwner == NULL || rayOwner == s);
}

// (03/12) Arcade: el temporizador de rayo se cumple -> se alinea con la
// tortuga (golpeable) y recien ahi carga. Reserva el rayo desde ya.
static void startRayLine(ShredderBoss* s) {
    rayOwner = s;
    s->rayWait = diffCooldown(SHRED_RAY_WAIT);
    enter(s, SHRED_RAYLINE);
}

static void startRay(ShredderBoss* s) {
    rayOwner = s;
    enter(s, SHRED_RAY);
    // (12/12) Chisporroteo de la carga del rayo (las chispas de la espada): electric_shock con mas ganancia (shredder_ray_sfx).
    XGM2_playPCMEx(shredder_ray_sfx, sizeof(shredder_ray_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
    if (!s->fx)
        s->fx = SPR_addSprite(&shredder_fx, -40, -40, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (s->fx) {
        SPR_setAutoAnimation(s->fx, FALSE);
        SPR_setAnimAndFrame(s->fx, 0, 0);
        SPR_setVisibility(s->fx, VISIBLE);
    }
}

// Despues de un ataque o del rayo.
static void afterAttack(ShredderBoss* s, bool near, bool tgtDown) {
    if (!near) {
        if (random() & 1) enter(s, SHRED_WALK);
        else enter(s, SHRED_STANCE);
    } else if (tgtDown) {
        enter(s, SHRED_STANCE);
    } else {
        enter(s, SHRED_WALK);
    }
}

static void beamFire(ShredderBoss* s, s16 x, s16 y) {
    if (!s->beamA)
        s->beamA = SPR_addSprite(&shredder_beam_a, -200, -200, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    if (!s->beamB)
        s->beamB = SPR_addSprite(&shredder_beam_b, -200, -200, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    s->beamOn = 1;
    s->beamT = 0;
    s->beamDir = s->dir;
    s->beamX = (s16)(x + s->dir * SHRED_TIP_DX);
    s->beamY = y;
    s->hitMask = 0;
    Sprite* parts[2] = { s->beamA, s->beamB };
    for (u8 i = 0; i < 2; i++) {
        if (!parts[i]) continue;
        SPR_setAutoAnimation(parts[i], FALSE);
        SPR_setAnimAndFrame(parts[i], 0, 0);
        SPR_setHFlip(parts[i], s->dir < 0);
        // Atras de todo: si en una linea se pasan los sprites, se corta el
        // rayo y no las tortugas.
        SPR_setDepth(parts[i], 0x7000);
        SPR_setVisibility(parts[i], VISIBLE);
    }
    // (12/12) El disparo: electric_shock sonaba casi inaudible (rms 7,6 %); shredder_ray_sfx es el mismo sonido con ganancia x2,9.
    XGM2_playPCMEx(shredder_ray_sfx, sizeof(shredder_ray_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
}

// (25/10) El rayo son TRES rayitos que se abren en abanico (arriba, centro,
// abajo; sprites shredder_beam_a/_b: a 268 px de la punta quedan a +-72 px del
// central). Antes solo pegaba en la lane de Shredder (+-SHRED_BEAM_DY) y una
// tortuga a la que los rayitos le pasaban por encima no sentia nada. Ahora
// pega si la lane coincide O si alguno de los tres rayitos cruza el cuerpo
// (BEAM_BODY_H hacia arriba desde los pies) a esa distancia.
#define BEAM_CORE_UP   65   // altura del rayito central sobre los pies de Shredder
#define BEAM_BODY_H    56   // alto del cuerpo de la tortuga
#define BEAM_BODY_TOL   6
static bool beamCrosses(const ShredderBoss* s, const Player* p, s16 fwd) {
    s16 dy = (s16)(getPlayerY(p) - s->beamY);       // pies de la tortuga vs lane
    if (sabs(dy) <= SHRED_BEAM_DY) return TRUE;
    if (fwd < 0) fwd = 0;
    s16 spread = (s16)((fwd * 69) >> 8);             // ~0.27 px por px de largo
    s16 lo = (s16)(dy - BEAM_BODY_H - BEAM_BODY_TOL);
    s16 hi = (s16)(dy + BEAM_BODY_TOL);
    for (s8 a = -1; a <= 1; a++) {
        s16 ay = (s16)(-BEAM_CORE_UP + a * spread);
        if (ay >= lo && ay <= hi) return TRUE;
    }
    return FALSE;
}

static void beamUpdate(ShredderBoss* s, Player** pls, u8 nPl) {
    if (!s->beamOn) return;
    s->beamT++;
    u8 f = 0;
    u16 acc = 0;
    while (f < 9 && s->beamT >= acc + beamTicks[f]) { acc += beamTicks[f]; f++; }
    if (s->beamT >= SHRED_BEAM_T) { hideExtras(s); return; }
    // A la tortuga de su lane que alcance: pierde la vida entera (ARCADE).
    // (07/11) En NORMAL: SHRED_BEAM_NORMAL_BARS barras exactas, electrocutada.
    for (u8 k = 0; k < nPl; k++) {
        u8 bit = (u8)(1 << k);
        if ((s->hitMask & bit) || !playerCanBeHit(pls[k])) continue;
        s16 fwd = (s16)((getPlayerHurtCX(pls[k]) - s->beamX) * s->beamDir);
        if (fwd < -8 || fwd > (s16)beamReach[f]) continue;
        if (!beamCrosses(s, pls[k], fwd)) continue;
        s->hitMask |= bit;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        if (dificultad == DIFICULTAD_NORMAL)
            playerBeamHitBars(pls[k], s->beamX, SHRED_BEAM_NORMAL_BARS);
        else
            playerDemutantHit(pls[k], s->beamX);
        // (16/10) El rayo electrocuta: "turtles shock pain" (CH1, voz).
        XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo), SOUND_PCM_CH2, 12, TRUE, FALSE);
    }
    s16 sx = (s16)(s->beamX - s->camX);
    s16 sy = (s16)(s->beamY - SHRED_TIP_DZ - 76 - s->camY);
    if (s->beamA) {
        SPR_setFrame(s->beamA, f);
        SPR_setPosition(s->beamA, (s->beamDir > 0) ? sx : (s16)(sx - 136), sy);
    }
    if (s->beamB) {
        SPR_setFrame(s->beamB, f);
        SPR_setPosition(s->beamB, (s->beamDir > 0) ? (s16)(sx + 136) : (s16)(sx - 272), sy);
    }
}

static void helmetUpdate(ShredderBoss* s) {
    if (!s->helmet) return;
    s->helmX += s->helmDir * 2;
    s->helmZ += s->helmVz;
    s->helmVz -= 4;
    if (s->helmZ <= 0) { s->helmZ = 0; s->helmVz = 40; }   // rebota
    s16 sx = (s16)(s->helmX - s->camX);
    if (sx < -24 || sx > 344) {
        SPR_releaseSprite(s->helmet);
        s->helmet = NULL;
        return;
    }
    SPR_setFrame(s->helmet, (u8)((s->helmT++ >> 1) & 3));
    SPR_setPosition(s->helmet, sx - 8, s->helmY - (s->helmZ >> 4) - 12 - s->camY);
    SPR_setDepth(s->helmet, (s16)(-s->helmY - 1));
}

static void render(ShredderBoss* s, bool visible) {
    s16 x = (s16)(s->xq >> 2);
    s16 y = (s16)(s->yq >> 2);
    SPR_setHFlip(s->sprite, s->dir < 0);
    SPR_setPosition(s->sprite, x - s->camX - SHRED_FRAME_W / 2, y - s->camY - SHRED_FOOT_OFFSET);
    SPR_setDepth(s->sprite, (s16)(-y));
    SPR_setVisibility(s->sprite, visible ? VISIBLE : HIDDEN);
}

static void fxAt(ShredderBoss* s, u8 anim, u8 frame, s16 wx, s16 wy) {
    if (!s->fx) return;
    SPR_setAnimAndFrame(s->fx, anim, frame);
    SPR_setHFlip(s->fx, s->dir < 0);
    SPR_setPosition(s->fx, wx - 16 - s->camX, wy - 16 - s->camY);
    SPR_setDepth(s->fx, (s16)(-(s->yq >> 2) - 2));
    SPR_setVisibility(s->fx, VISIBLE);
}

void shredderVanish(ShredderBoss* s) {
    s->backTimer = SHRED_NO_RETURN;
    if (s->state == SHRED_INACTIVE || s->state == SHRED_GONE || s->state == SHRED_DEATH) return;
    startDeath(s);
}

void shredderUpdate(ShredderBoss* s, Player** pls, u8 nPl, s16 camX, s16 camY) {
    if (s->state == SHRED_INACTIVE) return;
    s->camX = camX;
    s->camY = camY;
    helmetUpdate(s);
    switch (s->state) { case SHRED_STANCE: case SHRED_WAIT: case SHRED_WALK: case SHRED_ATTACK: case SHRED_RAY: case SHRED_HURT: case SHRED_BLOCK: cpuAllyTarget((s16)(s->xq >> 2), (s16)(s->yq >> 2), 0); break; default: break; }   // (03/12) co-op CPU

    if (s->state == SHRED_GONE) {
        // La copia vuelve a los 6 s (con casco y media vida), mas abajo.
        // (13/10) Vuelve saliendo otra vez del cuerpo del verdadero; si el
        // esta en medio de algo, prueba en el frame siguiente.
        if (s->clone && s->backTimer != SHRED_NO_RETURN && s->backTimer && --s->backTimer == 0) {
            if (s->twin) {
                if (!shredderSpawnSplit(s, s->twin, s->arenaL, s->arenaR, s->laneT, s->laneB))
                    s->backTimer = 1;
            } else {
                appear(s, (s16)(s->xq >> 2), (s16)((s->yq >> 2) + 25));
                s->yq = (s16)(sclamp((s16)(s->yq >> 2), s->laneT, s->laneB) * 4);
                XGM2_playPCMEx(shredder_laugh_sfx, sizeof(shredder_laugh_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE);
            }
        }
        return;
    }
    if (!s->sprite) return;

    s16 x = (s16)(s->xq >> 2);
    s16 y = (s16)(s->yq >> 2);
    Player* tgt = s->second ? secondPlayer(pls, nPl, x) : nearestPlayer(pls, nPl, x);
    s16 px = (s16)(getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2);
    s16 py = getPlayerY(tgt);
    s16 dX = (s16)(px - x);
    s16 dY = (s16)(py - y);
    bool alignY  = sabs(dY) <= SHRED_ALIGN_DY;
    bool near    = alignY && sabs(dX) <= SHRED_NEAR_DX;
    bool far     = alignY && sabs(dX) >  SHRED_FAR_DX;
    bool gameOn  = !isPlayerGameOver(tgt);
    bool tgtDown = isDown(tgt);
    bool tgtOut  = isOut(tgt);       // (13/10) perdio una vida: no la ataca
    bool visible = TRUE;

    s->timer++;
    if (s->rayWait && (s->state == SHRED_STANCE || s->state == SHRED_WALK ||
                       s->state == SHRED_WAIT || s->state == SHRED_BLOCK))
        s->rayWait--;
    if (s->invuln) s->invuln--;
    if (s->flash)  s->flash--;
    beamUpdate(s, pls, nPl);

    switch (s->state) {

    case SHRED_SPLIT: {
        // (13/10) La copia sale del cuerpo: los dos con la pose de parado,
        // titilando a frames alternos (uno se ve cuando el otro no), y se
        // separan hasta su lugar.
        setFrame(s, SHRED_ANIM_IDLE, 0);
        s16 st = sStep(&s->accX, 384);           // 1,5 px/f
        s->xq = (s16)(sToward(x, s->splitTo, st) * 4);
        visible = ((s->timer + (s->clone ? 1 : 0)) & 1) != 0;
        if (s->timer >= SHRED_SPLIT_T && (s->xq >> 2) == s->splitTo) {
            faceTarget(s, (s16)(s->xq >> 2), px);
            enter(s, SHRED_STANCE);
        }
        break;
    }

    case SHRED_APPEAR: {
        u8 f = (u8)((s->timer * 7) / SHRED_APPEAR_T);
        if (f > 6) f = 6;
        setFrame(s, SHRED_ANIM_APPEAR, f);
        s->dir = (dX >= 0) ? 1 : -1;
        if (s->timer >= SHRED_APPEAR_T) enter(s, ((s->yq >> 2) < s->laneT) ? SHRED_WALK : SHRED_STANCE);   // sale del portal caminando
        break;
    }

    case SHRED_STANCE:
        setFrame(s, SHRED_ANIM_IDLE, 0);
        faceTarget(s, x, px);
        if (s->timer < diffCooldown(SHRED_STANCE_T) || !gameOn) break;
        if (!tgtOut && !tgtDown && !s->rayWait && canRay(s)) { startRayLine(s); break; }
        if (tgtOut) { if (!near) enter(s, SHRED_WALK); break; }
        if (!near) enter(s, SHRED_WALK);
        else if (tgtDown) enter(s, SHRED_WAIT);
        else startAttack(s, (u8)(random() & 3));
        break;

    case SHRED_WAIT:
        // Espera a que la tortuga se levante.
        setFrame(s, SHRED_ANIM_IDLE, 0);
        faceTarget(s, x, px);
        if (!tgtDown || s->timer >= SHRED_WAIT_T) enter(s, SHRED_STANCE);
        break;

    case SHRED_WALK: {
        faceTarget(s, x, px);
        s16 spot = (s16)(px + ((s->clone && !s->second) ? -SHRED_SIDE_DX : SHRED_SIDE_DX));
        s16 sx = sStep(&s->accX, SHRED_WALK_Q);
        s16 sy = sStep(&s->accY, SHRED_WALK_Q);
        if (x < spot - 2)      s->xq += sx * 4;
        else if (x > spot + 2) s->xq -= sx * 4;
        s->yq = (s16)(sToward(y, py, sy) * 4);
        setFrame(s, (dY < -1) ? SHRED_ANIM_WALKUP : SHRED_ANIM_WALK,
                 (u8)((s->timer / SHRED_WALK_FRAME) % 6));
        if (!gameOn || s->timer < diffCooldown(SHRED_WALK_REACT)) break;
        if (!tgtOut && !tgtDown && !s->rayWait && canRay(s)) { startRayLine(s); break; }
        if (tgtOut) {
            // Se acomoda a su lado y la espera parado (no a la tortuga
            // tirada: cuando reaparece, vuelve a caminar y atacar).
            if (sabs((s16)(x - spot)) <= 2 && sabs(dY) <= 1) enter(s, SHRED_STANCE);
            break;
        }
        if (near) {
            if (tgtDown) {
                if (random() & 1) enter(s, SHRED_WAIT);
                else enter(s, SHRED_BLOCK);
            } else {
                startAttack(s, (u8)(random() & 3));
            }
        }
        break;
    }

    case SHRED_RAYLINE: {
        // (03/12) Arcade: a menos de SHRED_RAYLINE_DX se aleja de la tortuga
        // (de lado); si no, va a su fila. Dispara al quedar a menos de 3 px de
        // fila o a los SHRED_RAYLINE_MAX frames.
        faceTarget(s, x, px);
        if (!gameOn || tgtOut) {
            hideExtras(s);
            s->rayWait = 60;
            enter(s, SHRED_WALK);
            break;
        }
        s16 stx = sStep(&s->accX, SHRED_RAYLINE_Q);
        s16 sty = sStep(&s->accY, SHRED_RAYLINE_Q);
        bool vert = sabs(dX) >= SHRED_RAYLINE_DX;
        if (!vert) {
            s16 away = (dX >= 0) ? -1 : 1;
            if ((away < 0 && x <= s->arenaL + 2) || (away > 0 && x >= s->arenaR - 2)) vert = TRUE;
            else s->xq = (s16)(s->xq + away * stx * 4);
        }
        if (vert) s->yq = (s16)(sToward(y, py, sty) * 4);
        setFrame(s, (dY < -1) ? SHRED_ANIM_WALKUP : SHRED_ANIM_WALK,
                 (u8)((s->timer / SHRED_WALK_FRAME) % 6));
        if (sabs(dY) < 3 || s->timer >= SHRED_RAYLINE_MAX) startRay(s);
        break;
    }

    case SHRED_LOSEBAR:
        // (03/12) Se le rompe la armadura: parpadea y la pieza sale volando.
        if (s->timer < 4) SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_HURT, 0);
        else SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_B_HURT, (u8)(s->timer >= 8));
        if (!(s->timer & 3)) hitFlashStart();
        if (s->timer >= SHRED_LOSEBAR_T) {
            faceTarget(s, x, px);
            enter(s, SHRED_STANCE);
        }
        break;

    case SHRED_ATTACK: {
        const u8* tk = atkTicks[s->atk];
        u8 f = 0;
        u16 acc = tk[0];
        while (f < 3 && s->timer >= acc) { f++; acc += tk[f]; }
        setFrame(s, (u8)(SHRED_ANIM_ATK1 + s->atk), f);
        if (f >= atkHitFrame[s->atk]) {
            for (u8 k = 0; k < nPl; k++) {
                u8 bit = (u8)(1 << k);
                if ((s->hitMask & bit) || !playerCanBeHit(pls[k])) continue;
                s16 fwd = (s16)((getPlayerHurtCX(pls[k]) - x) * s->dir);
                if (fwd < -4 || fwd > atkReachF[s->atk][f]) continue;
                if (sabs((s16)(getPlayerY(pls[k]) - y)) > SHRED_HIT_DY) continue;
                s->hitMask |= bit;
                XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
                if (atkKnock[s->atk]) playerHitBarsKnockdown(pls[k], x, SHRED_ATK_DMG);
                else playerHitBars(pls[k], x, SHRED_ATK_DMG);
            }
        }
        if (s->timer >= tk[0] + tk[1] + tk[2] + tk[3]) afterAttack(s, near, tgtDown);
        break;
    }

    case SHRED_RAY: {
        u16 t = s->timer;
        if (t < SHRED_RAY_CHARGE) {
            setFrame(s, SHRED_ANIM_RAY, 0);
            u8 f = (u8)(t / 7);
            fxAt(s, 0, (f > 5) ? 5 : f, (s16)(x + s->dir * SHRED_TIP_UP_DX), (s16)(y - SHRED_TIP_UP_DZ));
        } else if (t < SHRED_RAY_CHARGE + SHRED_RAY_FLAME) {
            setFrame(s, SHRED_ANIM_RAY, 1);
            fxAt(s, 1, (u8)((t / 5) % 3), (s16)(x + s->dir * SHRED_TIP_UP_DX), (s16)(y - SHRED_TIP_UP_DZ + 2));
        } else {
            setFrame(s, SHRED_ANIM_RAY, 2);
            if (t == SHRED_RAY_CHARGE + SHRED_RAY_FLAME) beamFire(s, x, y);
            if (s->beamOn)
                fxAt(s, 2, 0, (s16)(x + s->dir * SHRED_TIP_DX), (s16)(y - SHRED_TIP_DZ));
            else if (s->fx)
                SPR_setVisibility(s->fx, HIDDEN);
        }
        if (t >= SHRED_RAY_CHARGE + SHRED_RAY_FLAME + SHRED_RAY_HOLD) {
            s->rayReady = 0;
            hideExtras(s);
            afterAttack(s, near, tgtDown);
        }
        break;
    }

    case SHRED_HURT:
        if (s->knockT) {                       // (03/12) retroceso (hacia atras)
            s->knockT--;
            s->xq = (s16)(s->xq + s->knockDir * SHRED_KNOCK_Q);
        }
        if (s->atk == 0xFF) SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_HURT, (u8)(s->timer >= 12));
        else setFrame(s, SHRED_ANIM_HURT, (u8)(s->timer >= 12));
        if (s->timer >= SHRED_HURT_T) {
            if (!near || tgtOut) {
                if ((random() % 3) == 0) enter(s, SHRED_STANCE);
                else enter(s, SHRED_WALK);
            } else if (tgtDown) {
                enter(s, SHRED_WAIT);
            } else if (s->hits >= 2) {
                enter(s, SHRED_BLOCK);
            } else {
                enter(s, SHRED_WALK);
            }
        }
        break;

    case SHRED_BLOCK:
        // Agachado, cubriendose: los golpes no entran (no es golpeable).
        setFrame(s, SHRED_ANIM_BLOCK, 0);
        if (s->timer >= SHRED_BLOCK_T) { s->hits = 0; enter(s, SHRED_STANCE); }
        break;

    case SHRED_DOWN: {
        // La copia cae (sin casco), queda tirada y se desvanece.
        u16 t = s->timer;
        SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_B_DEATH, (u8)((t < 30) ? 0 : ((t < 45) ? 1 : 2)));
        if (t > SHRED_CLONE_DIE_T - 40) visible = (t >> 1) & 1;
        if (t >= SHRED_CLONE_DIE_T) {
            enter(s, SHRED_GONE);
            SPR_setVisibility(s->sprite, HIDDEN);
            if (s->backTimer != SHRED_NO_RETURN) s->backTimer = SHRED_CLONE_BACK;
            return;
        }
        break;
    }

    case SHRED_DEATH: {
        // Golpeado y despues el fantasma palido que se desvanece.
        u16 t = s->timer;
        if (t < 24) {
            SPR_setAnimAndFrame(s->sprite, s->bare ? SHRED_ANIM_B_HURT : SHRED_ANIM_HURT, 0);
        } else {
            u16 g = (u16)((t - 24) / 30);
            SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_GHOST, (u8)((g > 2) ? 2 : g));
            u16 sh = (t < 110) ? 3 : ((t < 150) ? 2 : 1);
            visible = (t >> sh) & 1;
        }
        if (t >= SHRED_DEATH_T) {
            s->state = SHRED_GONE;
            if (!s->clone) {
                // (30/11) Arcade: el verdadero se queda tirado en el piso (un solo sprite, el de la caida de la
                // copia: SHRED_ANIM_B_DEATH, ultimo cuadro). Lo suelta shredderRelease.
                SPR_setAnimAndFrame(s->sprite, SHRED_ANIM_B_DEATH, 2);
                render(s, TRUE);
                return;
            }
            SPR_releaseSprite(s->sprite);
            s->sprite = NULL;
            return;
        }
        break;
    }

    default:
        break;
    }

    x = sclamp((s16)(s->xq >> 2), s->arenaL, s->arenaR);
    s->xq = (s16)(x * 4);
    y = (s16)(s->yq >> 2);
    if (s->state == SHRED_APPEAR) {
        y = sclamp(y, (s16)(s->laneT - SHRED_PORTAL_RISE), s->laneB);       // (03/12) adentro del portal
    } else if (y < s->laneT) {
        y = (s16)((y + 1 >= s->laneT) ? s->laneT : y + 1);                  // baja del portal a la lane
    } else {
        y = sclamp(y, s->laneT, s->laneB);
    }
    s->yq = (s16)(y * 4);
    render(s, visible);
}

void shredderRelease(ShredderBoss* s) {
    if (s->sprite) { SPR_releaseSprite(s->sprite); s->sprite = NULL; }
    if (s->beamA)  { SPR_releaseSprite(s->beamA);  s->beamA = NULL; }
    if (s->beamB)  { SPR_releaseSprite(s->beamB);  s->beamB = NULL; }
    if (s->fx)     { SPR_releaseSprite(s->fx);     s->fx = NULL; }
    if (s->helmet) { SPR_releaseSprite(s->helmet); s->helmet = NULL; }
    if (rayOwner == s) rayOwner = NULL;
    s->state = SHRED_INACTIVE;
}
