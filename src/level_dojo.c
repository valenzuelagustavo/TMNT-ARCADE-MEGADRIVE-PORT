// ===========================================================================
// level_dojo.c - Scene 5-2: THE DOJO (nivel exclusivo de NES) (04/11, fondo final 05/11)
// ===========================================================================
// Fondo + utileria (05/11, dojo_props.c): huecos de los que salen soldiers (y en los
// que se cae), candelabros que salen volando y canas de bambu que suben del piso.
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

static void bossStartDojo(s16 camX, s16 levelW) {
    (void)levelW;
    dojoPropsBoss(TRUE);            // (08/11) cada 20 s se abre una puerta y sale un soldier
    dojoPropsBoss(TRUE);            // (08/11) cada 20 s se abre una puerta y sale un soldier
    shogunSpawn(&shogun, (s16)(camX + 24), (s16)(camX + SCREEN_W - 24),
                LVLDOJO_WALK_Y_MIN, LVLDOJO_WALK_Y_MAX);
}

static bool bossUpdateDojo(Player** pls, u8 nPl, s16 camX) {
    shogunUpdate(&shogun, pls, nPl, camX);
    if (shogunIsDying(&shogun)) dojoPropsBoss(FALSE);
    s8 killer = -1;
    if (shogunPlayerHits(&shogun, pls, nPl, &killer) && killer >= 0)
        addPlayerScore(pls[(u8)killer], 5);
    return shogunIsFinished(&shogun);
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
static const StageWave dojoWaves[] = {
    { TG_DOOR0_X - TG_TRIG_DX, TG_DOOR0_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 0 } },
    { TG_DOOR1_X - TG_TRIG_DX, TG_DOOR1_X - TG_LOCK_DX, 1, { SP_TIGER }, { +1 }, { 1 } },
};

static bool dojoSpecialSpawn(u8 type, s8 side, s16 x, s16 camX) {
    (void)side; (void)camX;
    if (type == SP_TIGER) return dojoTigerStart((u8)x);
    return TRUE;
}

static u16 dojoSpecialAlive(void) { return dojoTigerAlive(); }

// Con un tigre en juego la oleada de la otra puerta no se dispara (si no, la
// camara se iria a la puerta 2 con el tigre 1 todavia vivo).
static bool dojoWaveBusy(void) { return dojoTigerAlive() > 0; }

static const StageLevel levelDojo = {
    .bgRaw        = &dojoBg,
    .bands        = &dojoBands,     // parallax de las ventanas
    .fg           = NULL,
    .bgSlots      = LVLDOJO_BG_WORST + 8,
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
    .levelInit    = dojoPropsInit,
    .levelUpdate  = dojoPropsUpdate,
    .levelRelease = dojoPropsRelease,
};

SceneId showSceneDojo() {
    return stageLevelRun(&levelDojo);
}
