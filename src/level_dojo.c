// ===========================================================================
// level_dojo.c - Scene 5-2: THE DOJO (nivel exclusivo de NES) (04/11, fondo final 05/11)
// ===========================================================================
// Fondo + utileria (05/11, dojo_props.c): huecos de los que salen soldiers (y en los
// que se cae), candelabros que salen volando y (10/11) canas de bambu que suben del piso
// en un tramo (con lanceros). Jefe: se abre una vez una puerta y salen 3 soldiers.
// Sin oleadas: al llegar al final del fondo (camara clavada) entra el jefe SHOGUN
// (07/11, shogun.c: lanza, y a los ~15 s se le separa la cabeza, que levita en
// circulos) y al derrotarlo sigue la cutscene del Technodrome.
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
#include "level_dojo_bg.h"     // medidas y banda (generado)
#include "stage_level.h"
#include "audio.h"             // music_shogun
#include "dojo_props.h"        // (05/11) huecos, candelabros y bambu
#include "shogun.h"            // (07/11) el jefe
#include "dojo_tiger.h"        // (07/11) los tigres de las puertas (oleadas)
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

static void bossInitDojo(void) { shogunInit(&shogun); }

static u16 bossEndWait;             // (10/11) frames esperando a que terminen de explotar los soldiers
// (17/11) Al vencer a Shogun las tortugas festejan (salto + Cowabunga) antes de cerrar el nivel.
// 0 esperando que se asienten, 1 festejo, 2 listo.
static u8  dojoCheerSt, dojoCheerDone;
static u16 dojoCheerT;

static void bossStartDojo(s16 camX, s16 levelW) {
    (void)levelW;
    bossEndWait = 0;
    dojoCheerSt = 0; dojoCheerDone = 0; dojoCheerT = 0;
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
    return TRUE;
}

static bool bossDyingDojo(void) { return shogunIsDying(&shogun); }

static void bossReleaseDojo(void) { shogunRelease(&shogun); }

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
// Camara clavada con el primer hueco/puerta del grupo ~121 px adentro (como los tigres); la parada se
// dispara con el que va adelante 21 px pasado ese punto.
#define STOP_WAVE(lock, k)  { (lock) + 21, (lock), 1, { SP_STOP }, { +1 }, { (k) } }
// (10/11) Tramo de las canas (x 914..1376, dojo_props.c): 2 oleadas de LANZEROS (foot soldier de la
// lanza) mientras salen las canas. Van ANTES del tigre de la puerta 0 (trigX 1219); las oleadas
// se disparan en orden de trigX.
#define CANE_WAVE_A_X   940         // pies del lider que la disparan / camara clavada
#define CANE_WAVE_A_LOCK 950
#define CANE_WAVE_B_X  1060
#define CANE_WAVE_B_LOCK 1080
static const StageWave dojoWaves[] = {
    STOP_WAVE( 254, 0),             // (12/11) puerta 375
    STOP_WAVE( 309, 1),             // hueco 430 + puerta 457
    STOP_WAVE( 583, 2),             // puerta 704
    STOP_WAVE( 603, 3),             // huecos 724, 748 y 860
    STOP_WAVE( 665, 4),             // puerta 786
    { CANE_WAVE_A_X, CANE_WAVE_A_LOCK, 2,
      { ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR },
      { -1, +1 }, { 0, 0 } },
    { CANE_WAVE_B_X, CANE_WAVE_B_LOCK, 3,
      { ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR, ENEMY_TYPE_FOOT_SOLDIER_SPEAR },
      { +1, -1, +1 }, { 0, 0, 0 } },
    { TG_DOOR0_X - TG_TRIG_DX, TG_DOOR0_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 0 } },
    { TG_DOOR1_X - TG_TRIG_DX, TG_DOOR1_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 1 } },
    STOP_WAVE(1525, 5),             // (12/11) huecos 1646, 1695 y 1704 (al morir el 2do tigre)
    STOP_WAVE(1659, 6),             // huecos 1780, 1843 y 1962
    STOP_WAVE(1979, 7),             // puertas 2100 y 2182 + hueco 2150 (antes del jefe)
};

// (10/11) Entrada: sin intro, pero con introStep != NULL las tortugas arrancan escondidas y entran
// CAYENDO desde arriba (dropStraight: derecho, como saliendo del hueco del ascensor).
static bool dojoIntroStep(s16 camX) { (void)camX; return FALSE; }

static bool dojoSpecialSpawn(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)camX;
    if (type == SP_TIGER) return dojoTigerStart((u8)x);
    if (type == SP_STOP)  return dojoStopStart((u8)x);       // (12/11)
    return TRUE;
}

// (12/11) Una parada cuenta como 1 actor vivo mientras le falte sacar algun soldier.
static u16 dojoSpecialAlive(void) { return (u16)(dojoTigerAlive() + (dojoStopPending() ? 1 : 0)); }

// Con un tigre en juego la oleada de la otra puerta no se dispara (si no, la
// camara se iria a la puerta 2 con el tigre 1 todavia vivo).
// (10/11) Tramo de las canas (la camara todavia antes de la puerta 0): la oleada siguiente espera a
// que mueran TODOS los soldiers. La camara queda clavada en la oleada en curso hasta matarlos y
// recien ahi se dispara la proxima (antes encadenaban sin esperar y se podia avanzar con vivos).
// (12/11) Con las paradas es para todo el nivel: la siguiente no se dispara hasta que la anterior termino
// de sacar a sus soldiers y murieron todos.
static bool dojoWaveBusy(void) {
    if (dojoTigerAlive() > 0 || dojoStopPending()) return TRUE;
    return (bool)(stageAliveEnemies() > 0);
}

static const StageLevel levelDojo = {
    .bgRaw        = &dojoBg,
    .bands        = &dojoBands,     // parallax de las ventanas
    .fg           = NULL,
    .bgSlots      = LVLDOJO_BG_WORST + 8,
    .maxAlive1P   = 5,               // (15/11) VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles
    .maxAlive2P   = 4,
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
