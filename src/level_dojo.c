#include <genesis.h>
#include "build_config.h"
#if TMNT_FULL   // (07/12) LITE no lleva este nivel (tools/gen_lite_res.py): ver DEVLOG 296
// ===========================================================================
// level_dojo.c - Scene 5-2: THE DOJO (nivel exclusivo de NES) (04/11, fondo final 05/11)
// ===========================================================================
// Fondo + utileria (05/11, dojo_props.c): huecos de los que salen soldiers (y en los
// que se cae), candelabros que salen volando y (10/11) canas de bambu que suben del piso
// en un tramo (con lanceros). Jefe: se abre una vez una puerta y salen 3 soldiers.
// Sin oleadas: al llegar al final del fondo (camara clavada) entra el jefe SHOGUN
// (07/11, shogun.c: lanza, y a los ~15 s se le separa la cabeza, que levita en
// circulos) y al derrotarlo las tortugas festejan (Cowabunga) y (25/11) se abre una PUERTA SECRETA
// en el piso por la que saltan; despues sigue la cutscene del Technodrome.
// Motor: stage_level.c, con el esquema de BANDAS del 3-1 (level_snow.c):
//   BG_A  el FRENTE (todo el dojo; el vidrio de las 6 ventanas (2 grupos de 3) es transparente
//         salvo las franjas del reflejo, que se mueven con la camara).
//   BG_B  banda 0: el SKYLINE de la ciudad de cada grupo, a 1/2 de la camara.
//         banda 1: las filas 0-3 del arte (canerias) a la camara: el HUD va en
//         WINDOW y tapa BG_A ahi; sin esto quedaba una franja negra arriba.
//   HUD   en WINDOW (filas 0-3).
// tools/gen_level_dojo.py arma todo desde res/images/lvl_dojo/.
// ===========================================================================
#include <genesis.h>
#include "scenes.h"
#include "level_dojo.h"        // pal_dojo, bg_dojo_* (rescomp)
#include "level_dojo_far.h"    // (30/11) bg_dojo_tiles (FAR: stage_bg lo lee con FAR_SAFE)
#include "level_dojo_bg.h"     // medidas y banda (generado)
#include "stage_level.h"
#include "audio.h"             // music_shogun
#include "dojo_props.h"        // (05/11) huecos, candelabros y bambu
#include "shogun.h"            // (07/11) el jefe
#include "dojo_tiger.h"        // (07/11) los tigres de las puertas (oleadas)
#include "dojo_scorpion.h"     // (27/11) los escorpiones (oleada)
#include "sfx_mix.h"           // (10/11) sfxBoom: los soldiers explotan al morir el jefe

#define LVLDOJO_END_FEET_X   (LVLDOJO_W - 200)
#define SCREEN_W             320

static const SbgRaw dojoBg = {
    (const u32*) bg_dojo_tiles,
    (const u16*) bg_dojo_map,
    LVLDOJO_BG_W, LVLDOJO_BG_ROWS,
    &pal_dojo,
    NULL,
};

static const StageBand dojoBandList[2] = {
    { LVLDOJO_SKY_ROW0, LVLDOJO_SKY_ROWS, LVLDOJO_SKY_W, LVLDOJO_SKY_NUM, LVLDOJO_SKY_DEN,
      (const u16*) bg_dojo_band0_map },
    // Las filas del HUD (WINDOW tapa BG_A): las canerias del arte van en BG_B, con la camara
    { LVLDOJO_TOP_ROW0, LVLDOJO_TOP_ROWS, LVLDOJO_TOP_W, LVLDOJO_TOP_NUM, LVLDOJO_TOP_DEN,
      (const u16*) bg_dojo_band1_map },
};
static const StageBands dojoBands = {
    (const u32*) bg_dojo_bands_tiles, LVLDOJO_BAND_TILES, 2, dojoBandList,
    LVLDOJO_BAND_WORST + 8,         // cache: solo lo que se ve
};

// ---------------------------------------------------------------------------
// (07/11) Jefe: SHOGUN (shogun.c). Arena = la ultima pantalla. Al entrar
// suena music_boss (stage_level la arranca en el bossStart).
// ---------------------------------------------------------------------------
static Shogun shogun;

static void dexReset(void);        // (25/11) puerta secreta del final, mas abajo
static void bossInitDojo(void) { shogunInit(&shogun); dexReset(); }

static u16 bossEndWait;             // (10/11) frames esperando a que terminen de explotar los soldiers
// (17/11) Al vencer a Shogun las tortugas festejan (salto + Cowabunga) antes de cerrar el nivel.
// 0 esperando que se asienten, 1 festejo, 2 listo.
static u8  dojoCheerSt, dojoCheerDone;
static u16 dojoCheerT;

// ---------------------------------------------------------------------------
// (25/11) PUERTA SECRETA del piso (final del nivel)
// ---------------------------------------------------------------------------
// Despues del Cowabunga aparece, en el piso de la pantalla final, el parche que se abre hasta quedar un
// hueco negro (dojo_exit_hole, 8 cuadros de 104x41, "BURACO DOJO FINAL.png"; el cuadro 0 es el piso pintado,
// asi que no se nota cuando aparece). Las tortugas que estan paradas encima caminan afuera de la zona ANTES de
// que se abra; ya abierto saltan adentro de a una y se hunden (como la salida del 2-1 y del 7-1:
// playerExitJumpStart + playerManholeEnter). Cuando no queda ninguna, un respiro y termina el nivel.
#define DEX_X          2315     // esquina de arriba a la izquierda del sprite (mundo): el cuadro 0 calza con el piso
#define DEX_Y           156
#define DEX_W           104
#define DEX_H            41
#define DEX_CX          (DEX_X + DEX_W / 2)
#define DEX_LAND_Y      176     // lane de caida: el centro del hueco
#define DEX_ZONE_PAD     16     // la zona "encima" es la caja del hueco + este margen (pies)
#define DEX_ZONE_PAD_Y    6
#define DEX_FRAME_T       4     // ticks por cuadro de la apertura (8 cuadros)
#define DEX_OPEN_HOLD    14     // quietas despues de abrirse, antes de saltar
#define DEX_PRE_DX       76     // punto de salto: a este costado del centro...
#define DEX_NEAR_DX     100     // ...y si ya estan a menos de esto, saltan sin caminar
#define DEX_JUMP_F       44
#define DEX_SPREAD       18     // separacion entre una tortuga y otra al caer
#define DEX_CLEAR_MAX   240     // tope de la fase de despejar la zona (cuadros)
#define DEX_WALK_MAX    240
#define DEX_SPRITE_WAIT 120     // si no hay VRAM para el sprite en este tiempo, sigue sin el
#define DEX_HOLD         60     // sala vacia antes de cerrar el nivel
typedef enum { DXP_CLEAR = 0, DXP_OPEN, DXP_ENTER } DexPhase;
typedef enum { DX_WALK = 0, DX_READY, DX_JUMP, DX_SINK, DX_GONE } DexTurtle;
static Sprite* dexSpr;
static u8  dexPhase, dexOn;
static u8  dexSt[MAX_PLAYERS];
static u16 dexT, dexPhaseT, dexHold;
static s8  dexFrame;                // cuadro dibujado (-1 = ninguno)

static void dexRelease(void) {
    if (dexSpr) { SPR_releaseSprite(dexSpr); dexSpr = NULL; }
    dexFrame = -1;
}

static void dexReset(void) { dexSpr = NULL; dexOn = 0; dexFrame = -1; }

static bool dexInZone(const Player* p) {
    s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
    return fx >= DEX_X - DEX_ZONE_PAD && fx <= DEX_X + DEX_W + DEX_ZONE_PAD &&
           p->y >= DEX_Y - DEX_ZONE_PAD_Y && p->y <= DEX_Y + DEX_H + DEX_ZONE_PAD_Y;
}

// Un cuadro de la secuencia. TRUE cuando termino (hay que cerrar el nivel).
static bool dojoExitStep(Player** pls, u8 nPl, s16 camX) {
    const s16 foot = (s16)(PLAYER_SPRITE_W / 2);
    if (!dexOn) {
        dexOn = TRUE; dexT = 0; dexPhaseT = 0; dexHold = 0; dexPhase = DXP_CLEAR; dexFrame = -1;
        for (u8 k = 0; k < MAX_PLAYERS; k++) dexSt[k] = (k < nPl) ? DX_WALK : DX_GONE;
    }
    if (dexT < 0xFFF0) dexT++;
    if (dexPhaseT < 0xFFF0) dexPhaseT++;

    // El sprite del hueco: aparece al abrirse (cuadro 0 = el piso). Se reintenta si falta VRAM.
    if (dexPhase >= DXP_OPEN) {
        if (!dexSpr && dexPhaseT < DEX_SPRITE_WAIT + 2 && sprVramFits(dojo_exit_hole.maxNumTile)) {
            dexSpr = SPR_addSprite(&dojo_exit_hole, -128, -128, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (dexSpr) {
                SPR_setAutoAnimation(dexSpr, FALSE);
                SPR_setDepth(dexSpr, SPR_MAX_DEPTH);        // en el piso, detras de todo
                dexFrame = -1;
            }
        }
    }
    if (dexSpr) {
        s8 f = 0;
        if (dexPhase == DXP_OPEN) {
            u16 q = (u16)(dexPhaseT / DEX_FRAME_T);
            f = (s8)(q > 7 ? 7 : q);
        } else if (dexPhase == DXP_ENTER) {
            f = 7;
        }
        if (f != dexFrame) { SPR_setFrame(dexSpr, f); dexFrame = f; }
        SPR_setPosition(dexSpr, (s16)(DEX_X - camX), (s16)(DEX_Y - stageCamY));
    }

    bool busy = FALSE, allGone = TRUE;
    for (u8 k = 0; k < nPl; k++)
        if (dexSt[k] == DX_JUMP || dexSt[k] == DX_SINK) busy = TRUE;

    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (dexSt[k] != DX_GONE && (isPlayerGameOver(p) || !p->sprite)) dexSt[k] = DX_GONE;
        if (dexSt[k] == DX_GONE) continue;
        allGone = FALSE;
        p->invincible = 2;                                  // nada las toca
        stageScriptMask |= (u8)(1 << k);
        s16 fx = (s16)(p->x + foot);

        if (dexPhase == DXP_CLEAR) {
            // Las que estan parados encima caminan afuera de la zona (por el lado en que estan).
            if (dexInZone(p)) {
                s16 tx = (fx < DEX_CX) ? (s16)(DEX_X - DEX_ZONE_PAD - 10)
                                       : (s16)(DEX_X + DEX_W + DEX_ZONE_PAD + 10);
                playerCutsceneWalkTo(p, (s16)(tx - foot), p->y);
            } else {
                playerCutsceneStand(p);
            }
        } else if (dexPhase == DXP_OPEN) {
            playerCutsceneStand(p);
        } else {
            switch (dexSt[k]) {
            case DX_WALK: {
                s16 dx = (s16)(fx - DEX_CX); if (dx < 0) dx = (s16)-dx;
                if (dx <= DEX_NEAR_DX) { playerCutsceneStand(p); dexSt[k] = DX_READY; break; }
                s16 side = (fx <= DEX_CX) ? -1 : 1;
                if (playerCutsceneWalkTo(p, (s16)(DEX_CX + side * DEX_PRE_DX - foot), p->y) ||
                    dexPhaseT >= DEX_WALK_MAX)
                    dexSt[k] = DX_READY;
                break;
            }
            case DX_READY:
                if (!busy) {
                    playerExitJumpStart(p, (s16)(DEX_CX - foot + (s16)k * DEX_SPREAD - (s16)((nPl - 1) * DEX_SPREAD) / 2),
                                        DEX_LAND_Y, DEX_JUMP_F, PLAYER_EXIT_JUMP_PEAK);
                    dexSt[k] = DX_JUMP;
                    busy = TRUE;
                } else {
                    playerCutsceneStand(p);                  // espera su turno
                }
                break;
            case DX_JUMP:
                if (playerExitJumpStep(p)) {
                    playerManholeEnter(p);                   // cae por el hueco (anim 21)
                    dexSt[k] = DX_SINK;
                }
                break;
            case DX_SINK:
                // (stage_level ya corre playerManholeStep de quien esta en el pozo)
                if (playerManholeGone(p)) {
                    if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                    dexSt[k] = DX_GONE;
                }
                break;
            default: break;
            }
        }
    }

    // Cambios de fase
    if (dexPhase == DXP_CLEAR) {
        bool clear = TRUE;
        for (u8 k = 0; k < nPl; k++)
            if (dexSt[k] != DX_GONE && dexInZone(pls[k])) clear = FALSE;
        if (clear || dexT >= DEX_CLEAR_MAX) {
            dexPhase = DXP_OPEN; dexPhaseT = 0;
            // (12/12) Se abre la puerta del piso: el sonido de las puertas de ascensor (el mismo del 1-1 y del Technodrome).
            XGM2_playPCMEx(elevator_door_sfx, sizeof(elevator_door_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            // (15/12) El candelabro que no golpearon (el 6to, x 2330) quedaba parado sobre el hueco: cae adentro cuando ya esta casi negro.
            dojoPropsHoleOpen(DEX_X, (s16)(DEX_X + DEX_W), DEX_Y, (s16)(DEX_Y + DEX_H), (u8)(5 * DEX_FRAME_T));
        }
    } else if (dexPhase == DXP_OPEN) {
        if (dexPhaseT >= 8 * DEX_FRAME_T + DEX_OPEN_HOLD) { dexPhase = DXP_ENTER; dexPhaseT = 0; }
    }
    if (dexPhase != DXP_ENTER) return FALSE;
    if (!allGone) { dexHold = 0; return FALSE; }
    return ++dexHold >= DEX_HOLD;
}

static void bossStartDojo(s16 camX, s16 levelW) {
    (void)levelW;
    bossEndWait = 0;
    dojoCheerSt = 0; dojoCheerDone = 0; dojoCheerT = 0;
    dexOn = 0;
    dojoPropsBoss(TRUE);            // (10/11) se abre UNA vez la puerta de la pantalla final y salen 3 soldiers
    shogunSpawn(&shogun, (s16)(camX + 24), (s16)(camX + SCREEN_W - 24),
                LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
}

// (10/11) Muerto el jefe, los soldiers que quedan (los de la puerta) explotan en el lugar. Los que
// no se pueden tocar todavia (saliendo de la puerta) caen en un frame siguiente. Devuelve cuantos
// siguen en juego (explotando o por explotar).
static u16 bossKillFoot(bool kill) {
    Enemy* en = stageEnemies();
    u16 alive = 0;
    for (u16 i = 0; en && i < MAX_ENEMIES; i++) {
        Enemy* e = &en[i];
        if (e->state == ENEMY_STATE_INACTIVE) continue;
        alive++;
        if (!kill || e->state == ENEMY_STATE_DEAD || e->state == ENEMY_STATE_SPAWNING) continue;
        if (damageEnemy(e, (s16)(e->hp > 0 ? e->hp : ENEMY_HP))) sfxBoom(15);
    }
    return alive;
}

static bool bossUpdateDojo(Player** pls, u8 nPl, s16 camX) {
    shogunUpdate(&shogun, pls, nPl, camX);
    bool dying = shogunIsDying(&shogun);
    if (dying) dojoPropsBoss(FALSE);            // no sale nadie mas por la puerta
    s8 killer = -1;
    if (shogunPlayerHits(&shogun, pls, nPl, &killer) && killer >= 0)
        addPlayerScore(pls[(u8)killer], 5);
    if (!dying) return FALSE;
    u16 alive = bossKillFoot(TRUE);             // explotan los soldiers
    if (!shogunIsFinished(&shogun)) return FALSE;
    // El nivel termina cuando el jefe ya se fue Y no queda ningun soldier (tope de 10 s por si alguno se traba).
    if (alive && ++bossEndWait < (u16)(10 * (IS_PAL_SYSTEM ? 50 : 60))) return FALSE;
    // (17/11) Festejo: esperan a asentarse (terminan lo que hacian, tope 90 cuadros), saltan con el Cowabunga y recien
    // ahi termina el nivel.
    dojoCheerT++;
    if (dojoCheerSt == 0) {
        bool settled = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !p->sprite) continue;
            if (!((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p))) settled = FALSE;
        }
        if (settled || dojoCheerT >= 90) {
            stageScriptMask = 0x0F;
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (isPlayerGameOver(p) || !p->sprite) { dojoCheerDone |= (u8)(1 << k); continue; }
                p->state = STATE_IDLE;
                p->jumpZ = 0; p->jumpZq = 0;
                playerCheerStart(p);
            }
            dojoCheerSt = 1;
        }
        return FALSE;
    }
    if (dojoCheerSt == 1) {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            if (dojoCheerDone & (1 << k)) continue;
            if (playerCheerStep(pls[k])) dojoCheerDone |= (u8)(1 << k);
            else all = FALSE;
        }
        if (all) dojoCheerSt = 2;
        return FALSE;
    }
    // (25/11) Cowabunga hecho: se abre la puerta secreta del piso y saltan adentro; recien ahi termina el nivel.
    return dojoExitStep(pls, nPl, camX);
}

static bool bossDyingDojo(void) { return shogunIsDying(&shogun); }

static void bossReleaseDojo(void) { shogunRelease(&shogun); dexRelease(); dexOn = 0; }

// ---------------------------------------------------------------------------
// (07/11) OLEADAS: solo los dos PORTA TIGRE (actores del nivel, STAGE_SPECIAL).
// Cada una activa su puerta y clava la camara con la puerta en el medio hasta
// matar al tigre (que vuelve a cruzar la pantalla hasta morir). Los soldiers
// siguen saliendo de los huecos (dojo_props.c); los vivos tambien traban.
// x = numero de puerta.
// ---------------------------------------------------------------------------
#define SP_TIGER  (STAGE_SPECIAL | 1)
// (12/11) PARADA OBLIGATORIA: un grupo de puertas y huecos (dojo_props.c, x = numero de parada). Camara
// clavada hasta que salieron todos sus soldiers y murieron.
#define SP_STOP   (STAGE_SPECIAL | 2)
// (27/11) ESCORPIONES: 2 a la vez entran por la derecha, camara clavada hasta matar 4 (dojo_scorpion.c).
#define SP_SCORP  (STAGE_SPECIAL | 3)
// Despues de los soldiers de los huecos que salen al morir el 2do tigre (paradas 5 y 6) y antes de la parada 7.
#define SCORP_WAVE_X     1800       // pies del lider que la disparan
#define SCORP_WAVE_LOCK  1780       // camara clavada aca (se ve 1780..2100)
// Camara clavada con el primer hueco/puerta del grupo ~121 px adentro (como los tigres); la parada se
// dispara con el que va adelante 21 px pasado ese punto.
#define STOP_WAVE(lock, k)  { (lock) + 21, (lock), 1, { SP_STOP }, { +1 }, { (k) } }
// (19/12) Tramo de las canas (x 914..1376, dojo_props.c): SIN foot soldiers (antes 2 oleadas de lanceros y el
// hueco de x 1330; Gustavo los saco). Quedan las canas y el primer tigre.
// Al morir el 2do tigre la camara queda clavada (lock 1525) y entran 3 oleadas que se alternan: lanceros,
// boomerang (el amarillo) y lanceros; al morir la ultima se suelta la camara. Reemplazan a la parada 5 (los
// soldiers de los huecos 1646, 1695 y 1704, que ya no se arman). Las oleadas se disparan en orden de trigX.
#define AFTER_TIGER_X     1546      // pies del lider que las disparan (= parada 5 de antes: 1525 + 21)
#define AFTER_TIGER_LOCK  1525      // camara clavada aca
static const StageWave dojoWaves[] = {
    STOP_WAVE( 254, 0),             // (12/11) puerta 375
    STOP_WAVE( 309, 1),             // hueco 430 + puerta 457
    STOP_WAVE( 583, 2),             // puerta 704
    STOP_WAVE( 603, 3),             // huecos 724, 748 y 860
    STOP_WAVE( 665, 4),             // puerta 786
    { TG_DOOR0_X - TG_TRIG_DX, TG_DOOR0_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 0 } },
    { TG_DOOR1_X - TG_TRIG_DX, TG_DOOR1_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 1 } },
    // (19/12) Al morir el 2do tigre: lanceros / boomerang / lanceros (reemplaza la parada 5)
    { AFTER_TIGER_X, AFTER_TIGER_LOCK, 2,
      { ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR },
      { -1, +1 }, { 0, 0 } },
    { AFTER_TIGER_X, AFTER_TIGER_LOCK, 2,
      { ENEMY_TYPE_FOOT_SOLDIER_YELLOW, ENEMY_TYPE_FOOT_SOLDIER_YELLOW },
      { +1, -1 }, { 0, 0 } },
    { AFTER_TIGER_X, AFTER_TIGER_LOCK, 3,
      { ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR },
      { +1, -1, +1 }, { 0, 0, 0 } },
    STOP_WAVE(1659, 6),             // huecos 1780, 1843 y 1962
    { SCORP_WAVE_X, SCORP_WAVE_LOCK, 1, { SP_SCORP }, { +1 }, { 0 } },   // (27/11) 4 escorpiones, de a 2
    STOP_WAVE(1979, 7),             // puertas 2100 y 2182 + hueco 2150 (antes del jefe)
};

// (10/11) Entrada: sin intro, pero con introStep != NULL las tortugas arrancan escondidas y entran
// CAYENDO desde arriba (dropStraight: derecho, como saliendo del hueco del ascensor).
static bool dojoIntroStep(s16 camX) { (void)camX; return FALSE; }

static bool dojoSpecialSpawn(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)camX;
    if (type == SP_TIGER) return dojoTigerStart((u8)x);
    if (type == SP_STOP)  return dojoStopStart((u8)x);       // (12/11)
    if (type == SP_SCORP) return dojoScorpionStart();        // (27/11)
    return TRUE;
}

// (12/11) Una parada cuenta como 1 actor vivo mientras le falte sacar algun soldier.
static u16 dojoSpecialAlive(void) { return (u16)(dojoTigerAlive() + (dojoStopPending() ? 1 : 0) + dojoScorpionAlive()); }

// Con un tigre en juego la oleada de la otra puerta no se dispara (si no, la
// camara se iria a la puerta 2 con el tigre 1 todavia vivo).
// (10/11) Tramo de las canas (la camara todavia antes de la puerta 0): la oleada siguiente espera a
// que mueran TODOS los soldiers. La camara queda clavada en la oleada en curso hasta matarlos y
// recien ahi se dispara la proxima (antes encadenaban sin esperar y se podia avanzar con vivos).
// (12/11) Con las paradas es para todo el nivel: la siguiente no se dispara hasta que la anterior termino
// de sacar a sus soldiers y murieron todos.
static bool dojoWaveBusy(void) {
    if (dojoTigerAlive() > 0 || dojoStopPending() || dojoScorpionAlive() > 0) return TRUE;
    return (bool)(stageAliveEnemies() > 0);
}

static const StageLevel levelDojo = {
    .bgRaw        = &dojoBg,
    .bands        = &dojoBands,     // parallax de las ventanas
    .fg           = NULL,
    .bgSlots      = LVLDOJO_BG_WORST + 8,
    .maxAlive1P   = 4,               // (25/11) tope pedido: nunca mas de 4 foots a la vez jugando de a 1 (antes 5; VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles)
    .maxAlive2P   = 3,               // (17/12) 3 foots a la vez con 2 jugadores (y con CO-OP CPU: es nPl 2); antes 4 (Gustavo)
    .levelW       = LVLDOJO_W,
    .walkTop      = NULL,           // sin obstaculos: tope parejo (walkYMin)
    .walkCols     = 0,
    .walkYMin     = LVLDOJO_WALK_Y_MIN,
    .walkYMax     = LVLDOJO_WALK_Y_MAX,
    .waves        = dojoWaves,      // (07/11) los tigres; los soldiers salen de los huecos (dojo_props.c)
    .nWaves       = sizeof(dojoWaves) / sizeof(dojoWaves[0]),
    .specialSpawn = dojoSpecialSpawn,
    .specialAlive = dojoSpecialAlive,
    .waveBusy     = dojoWaveBusy,
    .bossFeetX    = LVLDOJO_END_FEET_X,
    .music        = music_shogun,
    .musicVol     = 80,
    .bossMusic    = music_boss,     // (07/11) el tema de jefe al entrar el Shogun
    .bossMusicVol = 80,
    .bossInit     = bossInitDojo,
    .bossStart    = bossStartDojo,
    .bossUpdate   = bossUpdateDojo,
    .bossDying    = bossDyingDojo,
    .bossRelease  = bossReleaseDojo,
    .nextScene    = SCENE_CUT_TECHNODROME,
    .introStep    = dojoIntroStep,
    .dropStraight = TRUE,
    .levelInit    = dojoPropsInit,
    .levelUpdate  = dojoPropsUpdate,
    .levelRelease = dojoPropsRelease,
};

SceneId showSceneDojo() {
    return stageLevelRun(&levelDojo);
}
#else   // TMNT_LITE
#include "scenes.h"
// (07/12) LITE: sin dojo; el recorrido sigue en la cutscene del Technodrome
SceneId showSceneDojo() { return SCENE_CUT_TECHNODROME; }
#endif // TMNT_FULL
