#include "robot.h"
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "cpu_ally.h"   // (03/12) co-op CPU: objetivos
#include "audio.h"   // electric_shock_sfx (electrocución del látigo)
#include "sfx_mix.h"

// ===========================================================================
// ROBOT DEL LÁTIGO — implementación (sheet nuevo: 13 anims, frame 184x80)
// ===========================================================================

static s16 rabs(s16 v)                 { return (v < 0) ? -v : v; }
static s16 rclamp(s16 v, s16 a, s16 b) { return (v < a) ? a : ((v > b) ? b : v); }

// Cambia de anim (con auto-animación ON: la mayoría se reproducen solas).
static void robotSetAnim(Robot* r, u8 a, bool loop) {
    if (r->anim == a) return;
    r->anim = a;
    SPR_setAutoAnimation(r->sprite, TRUE);
    SPR_setAnim(r->sprite, a);
    SPR_setAnimationLoop(r->sprite, loop);
}

// Reinicia desde el frame 0 aunque sea la misma anim.
static void robotRestartAnim(Robot* r, u8 a, bool loop) {
    r->anim = a;
    SPR_setAutoAnimation(r->sprite, TRUE);
    SPR_setAnimAndFrame(r->sprite, a, 0);
    SPR_setAnimationLoop(r->sprite, loop);
}

// El arte del robot mira SIEMPRE a la derecha -> flip cuando mira a la izquierda.
// Como el frame es ancho (184) y el cuerpo está a la izquierda, al espejar hay
// que correr la X para que el CENTRO del cuerpo (r->x) quede en su lugar.
static void robotRender(Robot* r) {
    bool flip = (r->dir < 0);
    s16 fl = r->x - (flip ? (ROBOT_FRAME_W - ROBOT_BODY_CX) : ROBOT_BODY_CX);
    SPR_setHFlip(r->sprite, flip);
    SPR_setPosition(r->sprite, fl - r->cameraOffsetX, r->y - ROBOT_FOOT_OFFSET - r->z - stageCamY);   // (18/11) - camara vertical
    // (18/11) Ya no titila al ser golpeado (la invulnerabilidad sigue, pero se queda visible).
    SPR_setVisibility(r->sprite, AUTO_FAST);
    SPR_setDepth(r->sprite, -(r->y));
}

static s16 robotStep(u8* acc, u16 q) {
    u16 t = (u16)(*acc + q);
    *acc = (u8)(t & 0xFF);
    return (s16)(t >> 8);
}

static s16 robotToward(s16 v, s16 to, s16 step) {
    if (v < to) return (to - v < step) ? to : v + step;
    if (v > to) return (v - to < step) ? to : v - step;
    return v;
}

// ---------------------------------------------------------------------------
// LÁSER — proyectil de vida independiente (sub-sprite whip_waves, anim láser)
// ---------------------------------------------------------------------------
static void robotKillBolt(Robot* r, u8 i) {
    if (r->laserSpr[i]) { SPR_releaseSprite(r->laserSpr[i]); r->laserSpr[i] = NULL; }
    r->laserActive[i] = FALSE;
}

static void robotKillLaser(Robot* r) {
    for (u8 i = 0; i < ROBOT_BOLTS; i++) robotKillBolt(r, i);
    r->boltsLeft = 0;
}

static bool robotLaserBusy(Robot* r) {
    for (u8 i = 0; i < ROBOT_BOLTS; i++) if (r->laserActive[i]) return TRUE;
    return r->boltsLeft != 0;
}

// X de la celda 96x16 del rayo i: con HFlip la linea de 32 px queda en los 32 px de la DERECHA.
static s16 boltCellX(const Robot* r, u8 i) {
    return (r->laserDir[i] < 0) ? (s16)(r->laserX[i] - (WHIP_SPRITE_W - ROBOT_BOLT_W)) : r->laserX[i];
}

static void robotFireBolt(Robot* r) {
    u8 i = 0;
    while (i < ROBOT_BOLTS && r->laserActive[i]) i++;
    if (i >= ROBOT_BOLTS) return;
    r->laserActive[i] = TRUE;
    // (16/10) "rodney shoot" del arcade. (06/11) CH2 con caida a CH3: ver sfx_mix.h.
    sfxShot(14);
    r->laserDir[i] = r->dir;
    r->laserAcc[i] = 0;
    // (18/11) Nace en la PUNTA del arma (ROBOT_BOLT_MUZZLE del centro del cuerpo), no en el centro.
    // laserX = borde izquierdo del rayo (ROBOT_BOLT_W de largo); la celda se corre al dibujar.
    r->laserX[i] = (r->dir > 0) ? (s16)(r->x + ROBOT_BOLT_MUZZLE)
                                : (s16)(r->x - ROBOT_BOLT_MUZZLE - ROBOT_BOLT_W);
    r->laserY[i] = r->y;
    s16 drawY = (r->y - ROBOT_FOOT_OFFSET) + ROBOT_LASER_DY - stageCamY;   // a la altura de la punta del arma (18/11: - camara vertical)
    // (16/10) PAL3: el arte nuevo (gen_robot_enemies.py) va en la paleta del
    // foot blanco, que el 1-1 ya tiene cargada en PAL3.
    r->laserSpr[i] = SPR_addSprite(&whip_waves, boltCellX(r, i) - r->cameraOffsetX, drawY,
                                   TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    if (r->laserSpr[i]) {
        SPR_setHFlip(r->laserSpr[i], (r->laserDir[i] < 0));
        SPR_setAutoAnimation(r->laserSpr[i], FALSE);   // (18/11) siempre el cuadro 0 (32 px)
        SPR_setAnimAndFrame(r->laserSpr[i], WHIP_ANIM_LASER, 0);
        SPR_setDepth(r->laserSpr[i], -(r->y) - 1);
    }
}

// Arranca la rafaga: el primero sale ya, los otros 2 cada ROBOT_BOLT_GAP frames.
static void robotFireLaser(Robot* r) {
    if (robotLaserBusy(r)) return;
    r->boltsLeft = ROBOT_BOLTS - 1;
    r->boltTick = 0;
    robotFireBolt(r);
}

static void robotUpdateLaser(Robot* r, Player** ps, u8 n) {
    if (r->boltsLeft && ++r->boltTick >= ROBOT_BOLT_GAP) {
        r->boltTick = 0;
        r->boltsLeft--;
        robotFireBolt(r);
    }
    for (u8 b = 0; b < ROBOT_BOLTS; b++) {
        if (!r->laserActive[b]) continue;
        r->laserX[b] += r->laserDir[b] * robotStep(&r->laserAcc[b], ROBOT_LASER_Q);

        // Se corta al salir de CAMARA: la X de sprite del VDP envuelve fuera de
        // pantalla y el rayo reaparecia por el otro borde.
        s16 sx = r->laserX[b] - r->cameraOffsetX;
        if (sx + ROBOT_BOLT_W < -16 || sx > ROBOT_SCREEN_W + 16) {
            robotKillBolt(r, b);
            continue;
        }
        bool hit = FALSE;
        for (u8 i = 0; i < n && !hit; i++) {
            Player* p = ps[i];
            if (!p) continue;
            s16 pcx = getPlayerHurtCX(p);
            s16 py  = getPlayerY(p);
            if (pcx >= r->laserX[b] && pcx <= r->laserX[b] + ROBOT_BOLT_W &&
                rabs(py - r->laserY[b]) <= ROBOT_LASER_TOL_Y && playerCanBeHit(p)) {
                playerHitBars(p, r->laserX[b] + ROBOT_BOLT_W / 2, ROBOT_LASER_DMG);
                robotKillBolt(r, b);
                hit = TRUE;
            }
        }
        if (!hit && r->laserSpr[b])
            SPR_setPosition(r->laserSpr[b], boltCellX(r, b) - r->cameraOffsetX,
                            (r->laserY[b] - ROBOT_FOOT_OFFSET) + ROBOT_LASER_DY - stageCamY);
    }
}

// Alcance actual del látigo según el frame del lanzamiento.
static s16 robotWhipReach(const Robot* r) {
    s16 reach = ROBOT_WHIP_REACH_MIN + (s16)r->throwFrame * ROBOT_WHIP_STEP;
    return (reach > ROBOT_WHIP_REACH_MAX) ? ROBOT_WHIP_REACH_MAX : reach;
}

// Largos reales del cable tenso (ver ROBOT_WHIP_GRAB_* en robot.h).
static const s16 robotGrabReach[ROBOT_WHIP_GRAB_N] = {
    ROBOT_WHIP_GRAB_R0, ROBOT_WHIP_GRAB_R1, ROBOT_WHIP_GRAB_R2, ROBOT_WHIP_GRAB_R3
};

// Variante de largo cuyo cable termina MAS CERCA de 'want' px del cuerpo.
static u8 robotGrabIndex(s16 want) {
    u8  best = 0;
    s16 bestErr = rabs(robotGrabReach[0] - want);
    for (u8 i = 1; i < ROBOT_WHIP_GRAB_N; i++) {
        s16 err = rabs(robotGrabReach[i] - want);
        if (err < bestErr) { bestErr = err; best = i; }
    }
    return best;
}

// La variante elegida, recortada por si la fila tiene menos frames.
static u8 robotElectroFrame(const Robot* r) {
    u8 n = (u8)r->sprite->animation->numFrame;   // frames de la anim actual
    if (n <= 1) return 0;
    return (r->grabFrame >= n) ? (u8)(n - 1) : r->grabFrame;
}

// ---------------------------------------------------------------------------
// (11/10) Globo "Do not resist us"
// ---------------------------------------------------------------------------
static void robotBubbleOff(Robot* r) {
    if (r->bubble) { SPR_releaseSprite(r->bubble); r->bubble = NULL; }
}

// (17/12) say = 1: el globo de la voz del robot al salir del suelo; 0: el del agarre del latigo.
static void robotBubbleOn(Robot* r, u8 say) {
    robotBubbleOff(r);
    r->bubble = SPR_addSprite(LRES(robot_resist_bubble), 0, 0,
                              TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    r->bubbleT = 0;
    r->bubbleSay = say;
    if (r->bubble) SPR_setDepth(r->bubble, SPR_MIN_DEPTH);
}

static void robotBubbleUpdate(Robot* r) {
    if (!r->bubble) return;
    // (17/12) El de la voz dura ROBOT_SAY_T en cualquier estado (el robot sale del suelo y corre); el del
    // agarre dura mientras la tortuga esta enganchada.
    if (r->bubbleSay ? (++r->bubbleT >= ROBOT_SAY_T || r->state == ROBOT_DEAD)
                     : (r->state != ROBOT_GRAB || ++r->bubbleT >= ROBOT_BUBBLE_T)) {
        robotBubbleOff(r);
        return;
    }
    s16 bx = r->x - ROBOT_BUBBLE_TAIL_X - r->cameraOffsetX;
    s16 by = r->y - ROBOT_BUBBLE_DY - stageCamY;
    if (bx < 0) bx = 0;
    if (bx > ROBOT_SCREEN_W - ROBOT_BUBBLE_W) bx = ROBOT_SCREEN_W - ROBOT_BUBBLE_W;
    if (by < ROBOT_BUBBLE_MIN_Y) by = ROBOT_BUBBLE_MIN_Y;
    SPR_setPosition(r->bubble, bx, by);
}

// (17/12) La voz "Do not resist us" (robot_twip_sfx) suena UNA vez por tanda: si salen 3 robots (o 2 en
// el 1-1) solo habla el primero. Se mide con el reloj de vblanks (vtimer) y no con el estado de los
// robots, porque cada nivel tiene su propio arreglo de Robot y se reinician por separado.
static bool robotSayValid = FALSE;
static u32  robotSayLast  = 0;
static bool robotSayOnce(void) {
    u32 now = vtimer;
    if (robotSayValid && (u32)(now - robotSayLast) < ROBOT_SAY_GROUP_T) return FALSE;
    robotSayValid = TRUE;
    robotSayLast  = now;
    return TRUE;
}

// El globo de la voz se pide recien al actualizar (no en robotSpawn): asi no le saca VRAM a los
// robots que se crean en el mismo cuadro (cada uno son 73 tiles; un robot sin sprite queda GONE).
static void robotSayUpdate(Robot* r) {
    if (!r->sayWait) return;
    if (!r->bubble && SPR_getLargestFreeVRAMBlock() >= ROBOT_BUBBLE_TILES + 8) {
        robotBubbleOn(r, 1);
        r->sayWait = 0;
    } else {
        r->sayWait--;
    }
}

// ---------------------------------------------------------------------------
// Arranque de cada estado
// ---------------------------------------------------------------------------
static void robotEnter(Robot* r, RobotState s) {
    r->state = s;
    r->timer = 0;
}

static void robotToFlee(Robot* r) {
    robotEnter(r, ROBOT_FLEE);
    r->z = 0;
    robotRestartAnim(r, ROBOT_ANIM_WALK_LONG, TRUE);   // (11/10) rueda sin chispas
}

// (11/10) Frenada: primero DERRAPA con las chispas ([3]) siguiendo de largo.
static void robotToBrake(Robot* r) {
    robotEnter(r, ROBOT_BRAKE);
    // (16/10) "rodney stop": el derrape antes de plantarse / darse vuelta.
    XGM2_playPCMEx(rodney_stop_sfx, sizeof(rodney_stop_sfx), SOUND_PCM_CH3, 12, TRUE, FALSE);
    robotRestartAnim(r, ROBOT_ANIM_WALK, TRUE);
}

// ---------------------------------------------------------------------------
// API pública
// ---------------------------------------------------------------------------
void robotInit(Robot* r) {
    memset(r, 0, sizeof(Robot));
    r->sprite = NULL;
    r->state = ROBOT_INACTIVE;
    r->dir = -1;
    r->hurtDir = 1;
    r->hp = ROBOT_HP;
    r->anim = 0xFF;
    r->bubble = NULL;
    r->bubbleSay = 0;  r->sayWait = 0;
    r->minX = ROBOT_MIN_X;  r->maxX = ROBOT_MAX_X;
    r->laneTop = ROBOT_LANE_TOP;  r->laneBottom = ROBOT_LANE_BOTTOM;
}

void robotSetBounds(Robot* r, s16 minX, s16 maxX, s16 laneTop, s16 laneBottom) {
    r->minX = minX;  r->maxX = maxX;
    r->laneTop = laneTop;  r->laneBottom = laneBottom;
}

void robotSpawn(Robot* r, s16 centerX, s16 spawnY) {
    r->x = centerX;
    r->y = spawnY;
    r->dir = -1;
    r->hp = ROBOT_HP;
    r->state = ROBOT_APPEAR;
    r->z = 0;
    r->dying = FALSE;
    r->anim = 0xFF;
    r->drainTimer = 0;
    r->accX = r->accY = 0;
    r->sprite = SPR_addSprite(&robot_whip, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    // (16/10) Comparte PAL3 (paleta del foot blanco), ya cargada por el 1-1.
    // Antes PAL2 (la de los foot morados): el arte nuevo viene en la del blanco.
    // Si el presupuesto de VRAM de sprites esta agotado (modo 4 jugadores: 4
    // tortugas + 4 marcos de HUD + 4 robots), SPR_addSprite devuelve NULL. Un
    // robot sin sprite no actua y el nivel no terminaria nunca: se lo da por
    // terminado (ROBOT_GONE).
    if (!r->sprite) {
        r->state = ROBOT_GONE;
        return;
    }
    robotRestartAnim(r, ROBOT_ANIM_APPEAR, FALSE);
    robotRender(r);
    // Voz "Do not resist us" del robot al salir del suelo. CH2: SOUND_PCM_CH4 NO existe en el
    // driver XGM2 (solo hay 3 canales PCM reales) y corrompia el comando.
    // (17/12) Una sola vez por tanda (aunque salgan 3) y con su globo (robotSayUpdate).
    if (robotSayOnce()) {
        XGM2_playPCMEx(robot_twip_sfx, sizeof(robot_twip_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
        r->sayWait = ROBOT_SAY_WAIT;
    }
}

bool robotIsActive(const Robot* r) {
    return (r->state != ROBOT_INACTIVE && r->state != ROBOT_GONE);
}

bool robotCanBeHit(const Robot* r) {
    // (11/10) Siempre, salvo saliendo del suelo, despedido, explotando o con
    // una tortuga enganchada (el agarre se suelta solo cuando ella zafa).
    return (r->state != ROBOT_INACTIVE && r->state != ROBOT_GONE &&
            r->state != ROBOT_APPEAR && r->state != ROBOT_HURT &&
            r->state != ROBOT_DEAD && r->state != ROBOT_GRAB &&
            r->invuln == 0);
}

s16 robotGetCenterX(const Robot* r) { return r->x; }
s16 robotGetCenterY(const Robot* r) { return r->y; }

s16 robotDamageFor(const Player* p) {
    if (isPlayerSpecialAttack(p)) return ROBOT_SPECIAL_DMG;
    if (isPlayerJumpKicking(p) || isPlayerSpinAttack(p)) return ROBOT_KICK_DMG;
    return 1;
}

void robotDamage(Robot* r, s16 dmg, s16 attackerX) {
    if (!robotCanBeHit(r)) return;
    // (08/11) 12 de salud como la ROM; (20/11) la patada voladora saca 6 (dos patadas lo matan, como en el arcade)
    r->hp -= cheatGod ? 999 : (dmg >= ROBOT_SPECIAL_DMG) ? ROBOT_SPECIAL_DMG : (dmg >= ROBOT_KICK_DMG) ? ROBOT_KICK_DMG : ROBOT_NORMAL_DMG;   // (30/11) codigo de prueba
    // (18/11) El mismo sonido que al golpear a Baxter (baxter_hit_sfx), en cualquier golpe.
    // (antes: "mouser (rodney or manhole) hit" del arcade)
    XGM2_playPCMEx(baxter_hit_sfx, sizeof(baxter_hit_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);

    // (11/10) Sale DESPEDIDO alejandose del que le pego, mirandolo. El golpe
    // final hace el mismo arco y explota al tocar el piso.
    r->dying   = (r->hp <= 0);
    r->hurtDir = (r->x >= attackerX) ? 1 : -1;
    r->dir = (s8)-r->hurtDir;
    r->z = 0;
    robotEnter(r, ROBOT_HURT);
    robotRestartAnim(r, ROBOT_ANIM_HURT, FALSE);
    SPR_setAutoAnimation(r->sprite, FALSE);
}

// Comienza el lanzamiento del látigo (control manual de frames para poder
// recogerlo al revés si no engancha).
static void robotBeginThrow(Robot* r) {
    r->state = ROBOT_THROW;
    // (16/10) "rodney lasso": sale el latigo.
    XGM2_playPCMEx(rodney_lasso_sfx, sizeof(rodney_lasso_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
    robotRestartAnim(r, ROBOT_ANIM_WHIP_THROW, FALSE);
    SPR_setAutoAnimation(r->sprite, FALSE);   // frames a mano
    r->throwFrames = (u8)r->sprite->animation->numFrame;
    if (r->throwFrames == 0) r->throwFrames = 1;
    r->throwFrame = 0;
    r->throwTick = 0;
    SPR_setAnimAndFrame(r->sprite, ROBOT_ANIM_WHIP_THROW, 0);
}

// Envoltorio de 1-2 jugadores sobre la version de N.
void robotUpdate(Robot* r, s16 cameraX, Player* p1, Player* p2, bool twoPlayers, u16 fps) {
    Player* ps[2] = { p1, (twoPlayers && p2) ? p2 : p1 };
    robotUpdateN(r, cameraX, ps, (twoPlayers && p2) ? 2 : 1, fps);
}

void robotUpdateN(Robot* r, s16 cameraX, Player** pls, u8 nPl, u16 fps) {
    if (r->state == ROBOT_INACTIVE || r->state == ROBOT_GONE || !r->sprite) return;
    r->cameraOffsetX = cameraX;
    r->timer++;
    if (r->invuln) r->invuln--;
    switch (r->state) { case ROBOT_FLEE: case ROBOT_BRAKE: case ROBOT_WINDUP: case ROBOT_THROW: case ROBOT_RETRACT: case ROBOT_LASER: case ROBOT_HURT: cpuAllyTarget(r->x, r->y, 0); break; default: break; }   // (03/12) co-op CPU

    // Jugador objetivo: el MAS CERCANO en X, entre los que haya (1..4). Los
    // que estan sin vidas no cuentan (salvo que no quede nadie).
    Player* tgt = pls[0];
    for (u8 k = 1; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        if (isPlayerGameOver(tgt) ||
            rabs(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2 - r->x) <
            rabs(getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2 - r->x))
            tgt = pls[k];
    }
    s16 pcx  = getPlayerWorldX(tgt) + PLAYER_SPRITE_W / 2;
    s16 py   = getPlayerY(tgt);
    s16 ddx  = pcx - r->x;
    s8  toward = (ddx >= 0) ? 1 : -1;

    switch (r->state) {

        case ROBOT_APPEAR: {
            if (SPR_isAnimationDone(r->sprite)) {
                r->dir = toward;
                robotToFlee(r);
            }
            break;
        }

        case ROBOT_FLEE: {
            // Se da vuelta al salir de camara o al quedar lejos detras de la
            // tortuga: la cruza una y otra vez.
            // (08/11) ROM: corre hasta pasarse ROBOT_FLEE_BEHIND px de la tortuga
            // (o 180 frames) y ahi frena (el derrape) y se da vuelta. Al salir
            // de camara tambien da la vuelta.
            // (18/11) Frena ROBOT_EDGE_MARGIN antes del borde: el derrape lo lleva un poco mas y no sale.
            if ((r->dir < 0 && r->x < cameraX + ROBOT_EDGE_MARGIN) ||
                (r->dir > 0 && r->x > cameraX + ROBOT_SCREEN_W - ROBOT_EDGE_MARGIN)) {
                robotToBrake(r);
                break;
            }
            if ((r->dir > 0 && r->x > pcx + ROBOT_FLEE_BEHIND) ||
                (r->dir < 0 && r->x < pcx - ROBOT_FLEE_BEHIND)) {
                robotToBrake(r);
                break;
            }
            // (12/11) Tope de la arena (r->maxX / r->minX): ahi frena y se da vuelta igual que al
            // salir de camara. Antes seguia "caminando" contra el tope hasta agotar los 180 cuadros
            // (3 s), porque el clamp del final del update lo dejaba clavado y nunca se pasaba de
            // la tortuga ni salia de camara (reporte de Nostromo1978: "lento, torpe, pegado a la pared").
            if ((r->dir > 0 && r->x >= r->maxX) || (r->dir < 0 && r->x <= r->minX)) {
                robotToBrake(r);
                break;
            }
            r->x += r->dir * robotStep(&r->accX, ROBOT_FLEE_Q);
            r->y = robotToward(r->y, py - ROBOT_FLEE_LANE_DY,
                               robotStep(&r->accY, ROBOT_FLEE_LANE_Q));
            robotSetAnim(r, ROBOT_ANIM_WALK_LONG, TRUE);
            if (r->timer >= ROBOT_FLEE_T) robotToBrake(r);
            break;
        }

        case ROBOT_BRAKE: {
            r->y = robotToward(r->y, py, robotStep(&r->accY, ROBOT_BRAKE_Q));
            if (r->timer <= ROBOT_SKID_T) {
                // (11/10) Derrape: sigue de largo frenando (velocidad que
                // baja linealmente a 0) con las chispas de la rueda.
                u16 q = (u16)(((u32)ROBOT_FLEE_Q * (ROBOT_SKID_T - r->timer)) / ROBOT_SKID_T);
                r->x += r->dir * robotStep(&r->accX, q);
                if (r->timer == ROBOT_SKID_T) {
                    // Parado: si la tortuga quedo atras, se da vuelta.
                    if (toward != r->dir) {
                        r->dir = toward;
                        robotRestartAnim(r, ROBOT_ANIM_TURN, FALSE);
                    } else {
                        robotRestartAnim(r, ROBOT_ANIM_IDLE, TRUE);
                    }
                }
                break;
            }
            r->dir = toward;
            if (r->anim == ROBOT_ANIM_TURN && SPR_isAnimationDone(r->sprite))
                robotSetAnim(r, ROBOT_ANIM_IDLE, TRUE);
            if (r->timer < ROBOT_BRAKE_T) break;
            r->y = py;                         // se planta en su lane
            // (11/10) Cerca y alineada: latigo (3 de 4). Lejos: laser (3 de 4).
            bool near = (rabs(ddx) <= ROBOT_WHIP_PICK_DX) &&
                        (rabs(py - r->y) <= ROBOT_WHIP_PICK_DY);
            bool whip = near ? ((random() & 3) != 0) : ((random() & 3) == 0);
            if (whip) {
                robotEnter(r, ROBOT_WINDUP);
                robotRestartAnim(r, ROBOT_ANIM_WHIP_WINDUP, FALSE);
            } else {
                robotEnter(r, ROBOT_LASER);
                r->laserFired = FALSE;
                robotRestartAnim(r, ROBOT_ANIM_LASER, FALSE);
            }
            break;
        }

        case ROBOT_WINDUP: {
            // Preparación; siempre antes del látigo. Sigue mirando a la
            // tortuga y alineandose.
            r->dir = toward;
            r->y = robotToward(r->y, py, robotStep(&r->accY, ROBOT_BRAKE_Q));
            if (SPR_isAnimationDone(r->sprite)) robotBeginThrow(r);
            break;
        }

        case ROBOT_THROW: {
            // El látigo se estira frame a frame. En cada frame se chequea si
            // engancha; si llega al final sin contacto, se recoge (RETRACT).
            s16 reach = robotWhipReach(r);
            s16 fwd = (r->dir >= 0) ? (pcx - r->x) : (r->x - pcx);
            if (fwd >= 0 && fwd <= reach && rabs(py - r->y) <= ROBOT_WHIP_TOL_Y &&
                playerCanBeHit(tgt) && !playerIsGrabbed(tgt)) {
                // Enganchó: se elige el largo de cable que mejor cae a la
                // distancia real y se le pega un TIRON a la tortuga para que la
                // punta termine justo en su cuerpo.
                r->grabFrame = robotGrabIndex(fwd - ROBOT_WHIP_GRAB_INSET);
                s16 pcxNew = r->x + r->dir * (robotGrabReach[r->grabFrame]
                                              + ROBOT_WHIP_GRAB_INSET);
                playerWhipGrabAt(tgt, pcxNew - PLAYER_SPRITE_W / 2, r->y);
                robotEnter(r, ROBOT_GRAB);
                robotBubbleOn(r, 0);           // (11/10) "Do not resist us"
                r->drainTimer = 0;
                r->electroTgl = 0;
                // Pose de agarre CONGELADA en la variante elegida.
                robotRestartAnim(r, ROBOT_ANIM_CAUGHT, FALSE);
                SPR_setAutoAnimation(r->sprite, FALSE);
                SPR_setFrame(r->sprite, robotElectroFrame(r));
            } else if (++r->throwTick >= ROBOT_THROW_TICKS) {
                r->throwTick = 0;
                if (r->throwFrame + 1 >= r->throwFrames) {
                    r->state = ROBOT_RETRACT;   // no enganchó -> recoger
                } else {
                    r->throwFrame++;
                    SPR_setFrame(r->sprite, r->throwFrame);
                }
            }
            break;
        }

        case ROBOT_RETRACT: {
            if (++r->throwTick >= ROBOT_THROW_TICKS) {
                r->throwTick = 0;
                if (r->throwFrame == 0) {
                    robotToFlee(r);
                } else {
                    r->throwFrame--;
                    SPR_setFrame(r->sprite, r->throwFrame);
                }
            }
            break;
        }

        case ROBOT_GRAB: {
            // Pose CAUGHT congelada unos frames y despues alterna las anims de
            // electrocución (7/8) con el mismo largo de cable.
            if (r->anim == ROBOT_ANIM_CAUGHT && r->timer == ROBOT_CAUGHT_FRAMES) {
                robotSetAnim(r, ROBOT_ANIM_ELECTRO_A, FALSE);
                SPR_setAutoAnimation(r->sprite, FALSE);
                r->grabFrame = robotElectroFrame(r);
                SPR_setFrame(r->sprite, r->grabFrame);
                // Zumbido en loop hasta que zafe.
                XGM2_playPCMEx(electric_shock_sfx, sizeof(electric_shock_sfx),
                               SOUND_PCM_CH3, 15, TRUE, TRUE);
                // (16/10) Y el grito de la tortuga ("turtles shock pain").
                XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo), SOUND_PCM_CH2, 12, TRUE, FALSE);
            }
            if (r->anim != ROBOT_ANIM_CAUGHT) {
                r->electroTgl++;
                if ((r->electroTgl & 7) == 0) {
                    u8 next = (r->anim == ROBOT_ANIM_ELECTRO_A)
                              ? ROBOT_ANIM_ELECTRO_B : ROBOT_ANIM_ELECTRO_A;
                    r->anim = next;
                    SPR_setAnim(r->sprite, next);
                    SPR_setAutoAnimation(r->sprite, FALSE);
                    r->grabFrame = robotElectroFrame(r);
                    SPR_setFrame(r->sprite, r->grabFrame);
                }
            }
            // Drena 1 barra cada ROBOT_ELECTRO_SECONDS.
            if (++r->drainTimer >= fps * ROBOT_ELECTRO_SECONDS) {
                r->drainTimer = 0;
                playerElectroDrain(tgt);
                // (16/10) Cada barra que pierde, grita de nuevo.
                XGM2_playPCMEx(shock_pain_vo, sizeof(shock_pain_vo), SOUND_PCM_CH2, 12, TRUE, FALSE);
            }
            // Zafó (mashing) o cayó KO -> soltar y volver a correr.
            if (!playerIsGrabbed(tgt)) {
                XGM2_stopPCM(SOUND_PCM_CH3);
                robotToFlee(r);
            }
            break;
        }

        case ROBOT_LASER: {
            // (11/10) El rayo sale con el ultimo frame de la anim (el del rayo):
            // antes van el aro, el rulo y la flecha.
            if (!r->laserFired && r->timer > ROBOT_LASER_FIRE_DELAY &&
                r->sprite->frameInd >= (s16)r->sprite->animation->numFrame - 1)
                { robotFireLaser(r); r->laserFired = TRUE; }
            if (r->timer >= ROBOT_LASER_T) robotToFlee(r);   // el rayo sigue solo
            break;
        }

        case ROBOT_HURT: {
            // (11/10) Despedido en arco: frame 0 el golpe, 1 en el aire y 2
            // tirado al tocar el piso. Despues vuelve a rodar HACIA la
            // tortuga (o explota, si fue el golpe final).
            if (r->timer <= ROBOT_HURT_T) {
                s32 t = r->timer, n = ROBOT_HURT_T;
                r->x += r->hurtDir * robotStep(&r->accX, ROBOT_HURT_Q);
                r->z = (s16)((4 * ROBOT_HURT_PEAK * t * (n - t)) / (n * n));
                SPR_setFrame(r->sprite, (r->timer < 4) ? 0 : 1);
                if (r->timer == ROBOT_HURT_T) {
                    r->z = 0;
                    if (r->dying) {
                        r->state = ROBOT_DEAD;
                        sfxBoom(15);                              // (12/11) la explosion de los foot soldiers
                        robotRestartAnim(r, ROBOT_ANIM_DESTROY, FALSE);
                        SPR_setAutoAnimation(r->sprite, FALSE);   // (08/11) cuadros a mano, 2 ticks c/u
                        r->timer = 0;
                        break;
                    }
                    SPR_setFrame(r->sprite, 2);
                }
            } else if (r->timer >= ROBOT_HURT_T + ROBOT_DOWN_T) {
                r->dir = toward;
                r->invuln = ROBOT_INVULN_T;     // (21/10) ver ROBOT_INVULN_T
                robotToFlee(r);
            }
            break;
        }

        case ROBOT_DEAD: {
            // (08/11) ROM 0x5879E: 9 cuadros de 2 ticks (el robot azul + explosion aparte)
            if (r->timer > 18) {
                SPR_releaseSprite(r->sprite); r->sprite = NULL;
                robotKillLaser(r);
                robotBubbleOff(r);
                r->state = ROBOT_GONE;
                return;
            }
            SPR_setFrame(r->sprite, 1 + (r->timer - 1) / 2);
            break;
        }

        default: break;
    }

    r->x = rclamp(r->x, r->minX, r->maxX);
    // (18/11) El empuje del golpe y el derrape no lo sacan de pantalla.
    if (r->state == ROBOT_HURT || r->state == ROBOT_BRAKE || r->state == ROBOT_FLEE)
        r->x = rclamp(r->x, cameraX + ROBOT_SCREEN_PAD, cameraX + ROBOT_SCREEN_W - ROBOT_SCREEN_PAD);
    r->y = rclamp(r->y, r->laneTop, r->laneBottom);
    robotUpdateLaser(r, pls, nPl);
    robotSayUpdate(r);
    robotBubbleUpdate(r);
    robotRender(r);
}
