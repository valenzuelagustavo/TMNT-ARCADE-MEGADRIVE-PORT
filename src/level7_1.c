// ===========================================================================
// level7_1.c - Scene 7: la FABRICA (factory) (26/09)
// ===========================================================================
// Quinto nivel con arte del proyecto del companero (Ray Project): el fondo de
// la fabrica (2024x224), las dos columnas de reticulado que pasan por delante
// y su colision pintada (col_factory.bin -> level7_1_limits.c, ver
// tools/gen_level7_1.py). Motor: stage_level.c, variante normal (fondo en
// BG_B, primer plano en BG_A con prioridad alta, como la cloaca).
//
// JEFE: el TENIENTE GRANITOR (granitor.c, portado del companero). Con las
// oleadas limpias y la camara en el fondo entra caminando por la derecha; el
// nivel se gana cuando se desarma (y sigue la Scene 8). PAL3 es suya.
// Musica (09/10): music_garage, "11 - Parking Garage (Scene 2-3) & The
// Factory (Scene 4)" -- el mismo tema que el garage 4-1, como en el arcade.
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "level7_1.h"          // bg_factory, bg_factory_fg (rescomp)
#include "level7_1_limits.h"   // lvl71WalkTop (generado)
#include "level7_1_fgtop.h"    // (18/10) columnas en la franja del HUD (generado)
#include "stage_level.h"
#include "hud.h"               // (30/10) numJugadores
#include "enemy.h"             // ENEMY_TYPE_*
#include "granitor.h"
#include "bebop.h"             // (26/11) Mega Mode: sub-jefes de la capsula
#include "rocksteady.h"
#include "audio.h"
#include "boss_vo.h"           // (25/11) bossVoPizzaTime
#include "enemies.h"           // (18/10) foot_soldier_white (paleta de PAL3)
#include "level3_1.h"          // (18/10) sewer_mouser(_boom): los Mousers
#include "level3_1_far.h"      // (30/11) sprites mudados a FAR
#include "baxter.h"            // (18/10) baxterRat*: los Mousers sueltos
#include "factory_fx.h"        // (18/10) lasers, capsula y abejas
#include "pizza_far.h"        // (12/11) pizza_box: la caja de pizza de todos los niveles (PAL1, la de las tortugas)
#include "glass_fall.h"       // (30/11) vidrios de las ventanas rotas
#include "level7_1_far.h"     // (12/11) splinter_tied / splinter_free: Splinter liberado (FAR); (30/11) we_got_to_save_splinter_bubble
#include "level7_1_belt.h"      // (02/12) fases de la cinta transportadora del fondo (generado)
#include "stage_bg.h"           // sbgPokeCell
#include "techno_hazards.h"    // (18/10) las columnas con laser del final
#include "robot.h"             // (09/11) Roadkill Rodney (kind 53 del arcade)
#include "level1.h"            // (09/11) robot_whip
#include "level1_far.h"      // (30/11) sprites mudados a FAR
#include "sfx_mix.h"           // (09/11) sfxBoom (la dinamita)
#include "difficulty.h"        // (09/11) diffWaveExtra (Mousers por hueco)

#define SCREEN_W            320
#define LVL71_W            2024
#define FOOT_DX  (PLAYER_SPRITE_W / 2)   // de x (borde del frame) al eje de los pies

// (09/11) OLEADAS DE LA ROM DEL ARCADE (area 7: res/images/rip_arcade/spawns/area_7.json,
// tools/rip_arcade_spawns.py), dificultad base = la de 1 jugador (diff <= 3; los extras los suma
// diffWaveExtra). Camara = x del registro - 352 - 25: el fondo del port va ~25 px antes que el del
// arcade (ventanas 1064/1128/1184 -> 1041/1105/1169, huecos de los Mousers 230/358 -> 213/333,
// la capsula a la camara 1175 = la 1200 de la capa B). lockX = esa camara, trigX = lockX + 180.
// Lado +1 = entra por la derecha (bit 6 de flags sin poner). Kinds: 00 morado, 05 lanza,
// 07 abanico (tira ondas; la ROM lo llama 'axe'), 09 fusil, 0B boomerang (amarillo), 03/4B cuchillo, 15 ventana,
// 18 dinamita, 4F hueco de Mousers, 53 Roadkill Rodney, 39 los lasers (factory_fx), 2B las
// columnas con canon (techno_hazards), 28 tambores de aceite (no portados), 26 pizza, 1E Granitor.
//   (antes: las paradas de camara medidas en el video, x 0,94, con naranjas donde la ROM tiene
//   los del fusil y sin las ventanas, los dinamiteros, el segundo hueco ni los Rodney)
#define P ENEMY_TYPE_FOOT_SOLDIER
#define S ENEMY_TYPE_FOOT_SOLDIER_SPEAR
#define F ENEMY_TYPE_FOOT_SOLDIER_FAN       // (09/11) el del abanico
#define G ENEMY_TYPE_FOOT_SOLDIER_GUN
#define Y ENEMY_TYPE_FOOT_SOLDIER_YELLOW
#define K ENEMY_TYPE_FOOT_SOLDIER_KNIFE
#define M SP_MOUSER
#define C SP_CAPSULE
#define W SP_WINDOW
#define T SP_TNT
#define R SP_RODNEY
#define SP_MOUSER   (STAGE_SPECIAL | 1)     // x[] = hueco (0 / 1)
#define SP_CAPSULE  (STAGE_SPECIAL | 2)     // la capsula en x[] con sus abejas
#define SP_WINDOW   (STAGE_SPECIAL | 3)     // (09/11) x[] = ventana (0..2): salta rompiendola
#define SP_TNT      (STAGE_SPECIAL | 4)     // (09/11) x[] = dinamitero (0 / 1)
#define SP_RODNEY   (STAGE_SPECIAL | 5)     // (09/11) el robot del latigo
#define CAP_X       1340
#define CAP_BASE_Y   100
#define CAP_BEES       8            // (18/10) 8 a la vez
static const StageWave waves71[] = {
    // x360-362 morados, x230 el primer hueco de Mousers, x170 el de la dinamita (detras de la caja)
    {  140,    0, 5, { P, P, P, M, T },       { +1, -1, +1, 0, 0 },           { 0, 0, 0, 0, 0 } },
    // x358 el segundo hueco (rompe la pared al quedar a menos de 0x100 en pantalla)
    {  280,  100, 1, { M },                   { 0 },                          { 1 } },
    // x512-513 abanicos; x553-554 lanzas por la izquierda
    {  315,  135, 2, { F, F },                { +1, +1 },                     { 0 } },
    {  356,  176, 2, { S, S },                { -1, -1 },                     { 0 } },
    // x608-610 y x704-706: lanzas (entre medio, los lasers: kind 39 x598/694/790)
    {  411,  231, 3, { S, S, S },             { +1, +1, +1 },                 { 0 } },
    {  507,  327, 3, { S, S, S },             { +1, +1, +1 },                 { 0 } },
    // x832-834 los del fusil
    {  635,  455, 3, { G, G, G },             { +1, +1, +1 },                 { 0 } },
    // x928-929 boomerang
    {  731,  551, 2, { Y, Y },                { +1, +1 },                     { 0 } },
    // x1096 boomerang
    {  899,  719, 1, { Y },                   { +1 },                         { 0 } },
    // x1064 / x1128 / x1184: los de las VENTANAS (la camara se clava donde se ve cada una)
    // con los boomerang x1160 y x1200, el abanico x1201 y el segundo dinamitero (x1244, barriles)
    {  971,  791, 2, { W, Y },                { 0, +1 },                      { 0, 0 } },
    { 1035,  855, 1, { W },                   { 0 },                          { 1 } },
    { 1099,  919, 4, { W, Y, F, T },          { 0, +1, +1, 0 },               { 2, 0, 0, 1 } },
    // x1544-1546 morados por la izquierda; la CAPSULA (capa B 0x4B000)
    // (10/11) Tramo de las columnas con laser (camara 1330..1783): menos soldiers (morados 3 -> 2,
    // boomerang 4 -> 2). La capsula traba la camara hasta que mueren TODAS sus abejas (waveBusy71) y
    // recien despues salen los Rodney; la oleada siguiente espera a que mueran los Rodney.
    { 1330, 1150, 2, { P, P },                { -1, -1 },                     { 0 } },
    { 1355, 1172, 1, { C },                   { 0 },                          { CAP_X } },
    // x1568-1570 tres Roadkill Rodney
    { 1371, 1191, 3, { R, R, R },             { 0, 0, 0 },                    { 0 } },
    // (09/12) Sin los amarillos (boomerang) de las columnas con canon (antes { 1419, 1239, 2, { Y, Y } }).
    // x1660 el que espera de espaldas (kind 4B: es uno del cuchillo)
    { 1463, 1283, 1, { K },                   { +1 },                         { 0 } },
    // (09/12) Pasadas las columnas con canon (la ultima, x 1580, queda fuera de camara con la camara en 1597+) la
    // camara se frena en 1625 y entran DOS oleadas, una despues de la otra (waveBusy71 espera a que mueran los de la
    // primera): 3 morados y despues 3 amarillos. Muertos todos se suelta la camara y se va al jefe.
    { 1785, 1625, 3, { P, P, P },             { +1, -1, +1 },                 { 0 } },
    // (trigX baja a proposito: si el jugador retrocede despues de la primera, la segunda entra igual)
    { 1650, 1625, 3, { Y, Y, Y },             { -1, +1, -1 },                 { 0 } },
};
#define W71_FINAL_A  ((s16)(sizeof(waves71) / sizeof(waves71[0])) - 2)   // (09/12) la de los 3 morados
#undef P
#undef S
#undef F
#undef G
#undef Y
#undef K
#undef M
#undef C
#undef W
#undef T
#undef R

// (18/10) Las 2 columnas con laser del final (arcade: camara 1498-1600), las
// de techno_hazards.c. A x 1540/1580 quedan fuera de pantalla con la camara
// del jefe (1704): no chocan con la paleta de Granitor (PAL3).
static const ThPillarDef pillars71[2] = {
    { 1540, 168, 6, 72, 12, 20, 0, 0, -1 },   // (23/10) sin moverse en profundidad,
    { 1580, 206, 4, 90, 18, 45, 0, 0, -1 },   // mirando a la izquierda (como siempre)
};

// (18/10) PLATAFORMA "NFP-1" (columnas 61-106 de la colision): arriba
// y 64..96, cara 96..128. Se sube saltando (tortugas) o con el saltito del
// escalon (soldiers): ver ledgeX0/X1 en stage_level.h.
#define PLAT_X0      488
#define PLAT_X1      856
#define PLAT_INSET    24            // borde de adelante: x 512..832
#define PLAT_TOP     94            // < 96: el piso de abajo de los costados llega a 96
#define PLAT_BOT    137            // (19/11) 128 -> 137: el arte tiene la cara hasta la fila 136 y el piso desde la 137 (se pisaba la pared)

// Los Mousers (y Granitor) no usan el escalon: para ellos la plataforma es
// pared, se quedan en el piso de abajo.
static s16 walkTopLow71(s16 fx) {
    if (fx >= PLAT_X0 && fx < PLAT_X1) return PLAT_BOT;
    return stageWalkTopAt(fx);
}

// (03/11) HUECOS DE LOS MOUSERS (kind 4F del arcade). (09/11) Son DOS, los dos que estan
// pintados en el fondo (x 213 y 333, y 81; el arcade los tiene en x 230 y 358). Cada uno se
// abre cuando queda a menos de HL71_OPEN_SX en pantalla (la ROM: 0x100 de 288), 3 poses, y suelta
// sus Mousers de a uno: el primero a los 16 frames y despues uno cada 60 (spawn_time 0x10 / 0x3C).
// Cuantos: mouser_hole_counts (ROM 051AEE) por la dificultad: 4 la base (1 jugador).
// Caen desde la boca a una lane del piso.
#define HL71_N          2
#define HL71_Y         81
#define HL71_GROW_T     8      // frames por pose al abrirse
#define HL71_FIRST     16
#define HL71_GAP       60
#define HL71_ALIVE      3      // a lo sumo estos vivos a la vez (VRAM)
#define HL71_FOOTS_MAX  2      // (18/11) los Mousers no salen hasta que queden a lo sumo 2 soldiers en pantalla
#define HL71_COUNT      4
#define HL71_OPEN_SX  240
static const s16 hl71X[HL71_N] = { 213, 333 };
static Sprite* hl71Spr[HL71_N];
static bool    hl71Used[HL71_N];      // ya se pidio: no vuelve a soltar
static bool    hl71Open[HL71_N];      // ya rompio la pared
static u8      hl71Left[HL71_N];      // Mousers que faltan
static u8      hl71Frame[HL71_N];     // 0..2 abriendose
static u16     hl71T[HL71_N];

static void hole71Start(u8 h) {
    if (h >= HL71_N || hl71Used[h]) return;
    hl71Used[h] = TRUE; hl71Open[h] = FALSE;
    hl71Left[h] = (u8)(HL71_COUNT + diffWaveExtra(HL71_COUNT));
    hl71Frame[h] = 0; hl71T[h] = 0;
}

static u16 hole71Pending(void) {
    u16 n = 0;
    for (u8 h = 0; h < HL71_N; h++) if (hl71Used[h] && hl71Left[h]) n++;
    return n;
}

static void hole71Update(s16 camX) {
    for (u8 h = 0; h < HL71_N; h++) {
        if (!hl71Used[h]) continue;
        s16 sx = (s16)(hl71X[h] - 12 - camX);
        if (!hl71Open[h]) {
            if (sx + 12 >= HL71_OPEN_SX) continue;          // todavia lejos: la pared entera
            hl71Open[h] = TRUE;
        }
        if (!hl71Spr[h]) {
            if (!sprVramFits(factory_hole.maxNumTile)) continue;
            hl71Spr[h] = SPR_addSprite(&factory_hole, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (!hl71Spr[h]) continue;
            SPR_setAutoAnimation(hl71Spr[h], FALSE);
            SPR_setFrame(hl71Spr[h], hl71Frame[h]);
            SPR_setDepth(hl71Spr[h], SPR_MAX_DEPTH);        // detras de todos
        }
        if (sx < -30 || sx > SCREEN_W + 6) SPR_setVisibility(hl71Spr[h], HIDDEN);
        else { SPR_setVisibility(hl71Spr[h], VISIBLE); SPR_setPosition(hl71Spr[h], sx, (s16)(HL71_Y - 8)); }
        if (hl71Frame[h] < 2) {                              // abriendose
            if (++hl71T[h] >= HL71_GROW_T) {
                hl71T[h] = 0; hl71Frame[h]++;
                SPR_setFrame(hl71Spr[h], hl71Frame[h]);
                if (hl71Frame[h] == 2) hl71T[h] = (u16)(HL71_GAP - HL71_FIRST);
            }
            continue;
        }
        if (!hl71Left[h]) continue;
        if (++hl71T[h] < HL71_GAP) continue;
        if (baxterRatAliveCount() >= HL71_ALIVE) continue;
        if (stageAliveEnemies() > HL71_FOOTS_MAX) continue;   // (18/11) primero los soldiers; el hueco espera
        s16 top = walkTopLow71(hl71X[h]);
        s16 land = (s16)(top + 4 + (s16)(random() % 24));
        if (land > 200) land = 200;
        s16 x = (s16)(hl71X[h] - 6 + (s16)(random() % 12));
        s16 fz = (s16)(land - (HL71_Y + 3));               // pies en la boca del hueco
        if (fz < 0) fz = 0;
        if (!baxterRatSpawnAt(&sewer_mouser, &sewer_mouser_boom, x, land, fz, TRUE)) continue;
        hl71T[h] = 0; hl71Left[h]--;
    }
}

// ---------------------------------------------------------------------------
// (09/11) VENTANAS: el soldier salta rompiendo el vidrio (kind 15 del arcade,
// window_soldier_drop), como en el 2-1: aparece con los pies en el alfeizar y cae pateando
// hasta el pie de la pared. La ventana queda ROTA (factory_window, PAL0) y suena el vidrio.
// ---------------------------------------------------------------------------
#define WN71_N          3
#define WN71_W         40              // celda de factory_window
#define WN71_SILL      56              // pies al salir (borde de abajo del vidrio)
#define WN71_LANE_DY    6
static const s16 wn71X[WN71_N] = { 1021, 1085, 1149 };   // borde izquierdo de la celda (mundo)
static bool    wn71Broken[WN71_N];
static Sprite* wn71Spr[WN71_N];

static bool window71Spawn(u8 w, s16 camX) {
    if (w >= WN71_N) return TRUE;
    s16 cx = (s16)(wn71X[w] + WN71_W / 2);
    if (cx < camX) {                                     // ya paso: entra por la derecha
        return stageSpawnEnemyAt(ENEMY_TYPE_FOOT_SOLDIER, +1, 0, 0);
    }
    s16 sx = (s16)(cx - camX);
    if (sx < 24 || sx > SCREEN_W - 24) return FALSE;     // que se lo vea saltar
    Enemy* e = stageClaimEnemy(ENEMY_TYPE_FOOT_SOLDIER);
    if (!e) return FALSE;
    s16 y = (s16)(walkTopLow71(cx) + WN71_LANE_DY);
    s16 z = (s16)(y - WN71_SILL);
    if (z < 0) z = 0;
    initEnemyFrontWindowSpawn(e, (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2), y, -1, PAL2, ENEMY_TYPE_FOOT_SOLDIER);   // (02/12) ventana de frente: sin patada
    e->jumpZ   = z;
    e->jumpZq  = (s32)z << 8;
    e->jumpVel = 0;
    if (!stageClaimDone(e)) return FALSE;
    if (!wn71Broken[w]) {
        wn71Broken[w] = TRUE;
        XGM2_playPCMEx(window_broken_sfx, sizeof(window_broken_sfx), SOUND_PCM_CH3, 14, TRUE, FALSE);
        // (30/11) Los vidrios salen del centro del cristal hacia donde sale el soldier (dir -1, initEnemyKickSpawn).
        glassFallStart(&factory_glass_fall, cx, 28, -1);
    }
    return TRUE;
}

static void window71Update(s16 camX) {
    glassFallUpdate(camX, stageCamY);                    // (30/11)
    for (u8 w = 0; w < WN71_N; w++) {
        if (!wn71Broken[w]) continue;
        s16 sx = (s16)(wn71X[w] - camX);
        if (sx <= -WN71_W || sx >= SCREEN_W) {
            if (wn71Spr[w]) { SPR_releaseSprite(wn71Spr[w]); wn71Spr[w] = NULL; }
            continue;
        }
        if (!wn71Spr[w]) {
            if (!sprVramFits(factory_window.maxNumTile)) continue;
            wn71Spr[w] = SPR_addSprite(&factory_window, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!wn71Spr[w]) continue;
            SPR_setAutoAnimation(wn71Spr[w], FALSE);
            SPR_setFrame(wn71Spr[w], w);
            SPR_setDepth(wn71Spr[w], SPR_MAX_DEPTH);       // pegada a la pared
        }
        SPR_setPosition(wn71Spr[w], sx, (s16)(0 - stageCamY));
    }
}

// ---------------------------------------------------------------------------
// (09/11) LOS DE LA DINAMITA (kind 18, bomber): se asoman desde atras de algo, tiran UN
// cartucho hacia la izquierda (de donde vienen las tortugas) y despues persiguen. El mismo
// tirador del 1-1 / 2-1 (initEnemyTntSpawn + tntUpdate): la caja STOCKMAN (x 170 del
// arcade) y los barriles (x 1244).
// ---------------------------------------------------------------------------
#define TNT71_N        2
#define TNT71_DMG      2
static const s16 tnt71X[TNT71_N] = { 184, 1222 };      // centro del que tira (mundo)
static u8 tnt71HitMask;

static bool tnt71Spawn(u8 i) {
    if (i >= TNT71_N) return TRUE;
    Enemy* e = stageClaimEnemy(ENEMY_TYPE_FOOT_SOLDIER);
    if (!e) return FALSE;
    s16 cx = tnt71X[i];
    s16 y  = (s16)(walkTopLow71(cx) + 4);
    initEnemyTntSpawn(e, (s16)(cx - ENEMY_SPRITE_W_PURPLE / 2), y, +1, PAL2,
                      (s16)(cx - 99), (s16)(y + 23));
    return stageClaimDone(e);
}

static void tnt71Update(Player** pls, u8 nPl, s16 camX) {
    if (tntUpdate(camX)) sfxBoom(15);
    if (!tntBlastActive()) { tnt71HitMask = 0; return; }
    for (u8 k = 0; k < nPl; k++) {
        if (tnt71HitMask & (u8)(1 << k)) continue;
        if (!playerCanBeHit(pls[k])) continue;
        if (!tntBlastHits(getPlayerHurtCX(pls[k]), getPlayerY(pls[k]), PLAYER_BODY_HALF_W)) continue;
        playerHitBars(pls[k], tntBlastX(), TNT71_DMG);
        tnt71HitMask |= (u8)(1 << k);
    }
}

// ---------------------------------------------------------------------------
// (09/11) ROADKILL RODNEY (kind 53, x1568-1570 del arcade): el robot del latigo del 1-1 / 5-1
// (robot.c, PAL3 = la paleta del foot blanco, la que ya esta cargada aca). ~73 tiles cada uno:
// sin VRAM se reintenta.
// ---------------------------------------------------------------------------
#define ROD71_MAX      3
static Robot rod71[ROD71_MAX];

static bool rod71Start(s16 camX) {
    for (u16 i = 0; i < ROD71_MAX; i++) {
        if (robotIsActive(&rod71[i]) || rod71[i].sprite) continue;
        if (!sprVramFits(robot_whip.maxNumTile)) return FALSE;
        robotInit(&rod71[i]);
        robotSetBounds(&rod71[i], 40, (s16)(LVL71_W - 40), (s16)(LVL71_TOP_MIN + 36), 210);
        s16 x = (s16)(camX + SCREEN_W - 90 - (s16)(i * 56));
        s16 y = (s16)(130 + (s16)((random() + i * 41) % 70));
        robotSpawn(&rod71[i], x, y);
        return TRUE;
    }
    return FALSE;
}

static u16 rod71Active(void) {
    u16 n = 0;
    for (u16 i = 0; i < ROD71_MAX; i++) if (robotIsActive(&rod71[i])) n++;
    return n;
}

static void rod71Update(Player** pls, u8 nPl, s16 camX) {
    for (u16 i = 0; i < ROD71_MAX; i++) {
        if (!robotIsActive(&rod71[i])) continue;
        robotUpdateN(&rod71[i], camX, pls, nPl, 60);
        if (!robotCanBeHit(&rod71[i])) continue;
        s16 rx = robotGetCenterX(&rod71[i]), ry = robotGetCenterY(&rod71[i]);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHits(pls[k], rx, ry)) continue;
            robotDamage(&rod71[i], robotDamageFor(pls[k]),
                        (s16)(getPlayerWorldX(pls[k]) + PLAYER_SPRITE_W / 2));
            if (rod71[i].state == ROBOT_DEAD) addPlayerScore(pls[k], 5);
            break;
        }
    }
}

static void rod71Release(void) {
    for (u16 i = 0; i < ROD71_MAX; i++) {
        if (rod71[i].sprite) { SPR_releaseSprite(rod71[i].sprite); rod71[i].sprite = NULL; }
        for (u8 b = 0; b < ROBOT_BOLTS; b++)
            if (rod71[i].laserSpr[b]) { SPR_releaseSprite(rod71[i].laserSpr[b]); rod71[i].laserSpr[b] = NULL; }
        if (rod71[i].bubble) { SPR_releaseSprite(rod71[i].bubble); rod71[i].bubble = NULL; }
        rod71[i].state = ROBOT_INACTIVE;
    }
}


// ---------------------------------------------------------------------------
// (26/11) MEGA MODE: SUB-JEFES BEBOP Y ROCKSTEADY en la capsula del taladro
// ---------------------------------------------------------------------------
// En Arcade la capsula suelta 8 abejas (factory_fx.c). En Mega Mode (dificultad != ARCADE) la
// capsula hace todo igual (temblor, taladro, sube, puerta) pero adentro estan Bebop y Rocksteady:
// al abrirse la puerta sale Bebop (parado en la puerta, grita y salta al piso) y ~70 cuadros
// despues Rocksteady (sale caminando de la puerta), como en el garage 4-1, y pelean con las mismas
// reglas, incluida la embestida doble. Hasta que caen los dos la camara queda clavada
// (specialAlive71 / waveBusy71) y no sigue la oleada de los Rodney. Despues el nivel retoma su tema.
// - Paletas: Bebop carga la compartida en PAL3 (la del foot blanco, que vuelve al terminar) y la
//   "quemada" del parpadeo de vida baja en PAL2 (la de los foot soldiers, que tambien vuelve).
// - VRAM: Bebop (210 tiles) entra apenas hay lugar (con la capsula de 180 ya en pantalla); Rocksteady
//   (169) espera a que haya lugar, en la practica a veces hasta que cae Bebop (como el garage con 2
//   tortugas). Si Bebop no entra en SB71_VRAM_GIVEUP cuadros se sigue sin los sub-jefes (no se
//   traba el nivel).
// - La arena sale de la camara en el momento de abrirse la puerta (la camara ya esta clavada).
#define SB71_ROCK_AFTER       70     // cuadros despues de Bebop (ya salto de la capsula)
#define SB71_VRAM_RESERVE     24     // aire para las balas y el disparo de Bebop
#define SB71_CLEAR_GIVEUP   1800     // (03/12) 30 s esperando a que mueran soldiers/Mousers/Rodney antes de que entren los jefes
#define SB71_VRAM_GIVEUP     900     // sin lugar para Bebop tanto tiempo: se sigue sin sub-jefes
#define SB71_DOOR_Y          (CAP_BASE_Y + 2)   // pies de quien sale por la puerta (donde salian las abejas)
#define SB71_BEBOP_DROP       6      // px que Bebop aparece mas abajo que la puerta (si no, asoma por detras de la capsula)
#define SB71_BEBOP_LAND_DX   -50     // Bebop salta de la puerta (CAP_X) al piso, a la izquierda y abajo
#define SB71_BEBOP_LAND_Y    150
#define SB71_ROCK_LANE_Y     158     // lane a la que baja Rocksteady
#define SB71_LANE_BOT        216
// Embestida doble (la del garage: ver level4_1.c duoUpdate41). La primera antes que en el garage,
// la pelea es mas corta.
#define SB71_DUO_FIRST_T     900
#define SB71_DUO_EVERY_T    2700
#define SB71_DUO_RETRY_T     600
#define SB71_DUO_MOVE_MAX    360
#define SB71_DUO_LANE_MIN    110
#define SB71_DUO_LANE_MAX    204
#define SB71_DUO_HIT_DX       44
#define SB71_DUO_HIT_DY       12

enum { SB_OFF = 0, SB_WAIT, SB_FIGHT, SB_DONE };
enum { SBD_IDLE = 0, SBD_MOVING, SBD_CHARGING };
static bool        sb71Mega;           // dificultad != ARCADE (se lee en levelInit71)
static u8          sb71St;
static Bebop       sb71B;
static Rocksteady  sb71R;
static BebopArena      sb71BA;
static RocksteadyArena sb71RA;
static bool        sb71BOut, sb71ROut;
static u16         sb71RWait, sb71Wait, sb71Clear;   // (03/12) sb71Clear: cuadros esperando que no quede nadie con PAL2/PAL3
static s16         sb71Cam;            // camara de la pelea (clavada)
static u8          sb71DuoSt;
static u16         sb71DuoT, sb71DuoNext;

static s16 sb71BotAt(s16 x) { (void)x; return SB71_LANE_BOT; }
static s16 sb71Abs(s16 v) { return (v < 0) ? (s16)-v : v; }

static void sb71Init(void) {
    sb71Mega = (bool)(dificultad != DIFICULTAD_ARCADE);
    sb71St = SB_OFF;
    sb71BOut = sb71ROut = FALSE;
    sb71RWait = sb71Wait = sb71Clear = 0;
    sb71DuoSt = SBD_IDLE; sb71DuoT = 0; sb71DuoNext = SB71_DUO_FIRST_T;
    bebopInit(&sb71B);
    rocksteadyInit(&sb71R);
    rocksteadyBulletInit();
}

static bool sb71Busy(void) { return (bool)(sb71St == SB_WAIT || sb71St == SB_FIGHT); }

static void sb71Release(void) {
    bebopRelease(&sb71B);
    rocksteadyBulletReleaseAll();
    if (sb71R.sprite) { SPR_releaseSprite(sb71R.sprite); sb71R.sprite = NULL; }
    sb71R.state = ROCKSTEADY_INACTIVE;
}

static void sb71BuildArenas(s16 camX) {
    sb71Cam = camX;
    sb71BA.xMin = (s16)(camX + 48);
    sb71BA.xMax = (s16)(camX + SCREEN_W - 48);
    sb71BA.laneTop = (s16)(LVL71_TOP_MIN + 4);
    sb71BA.laneBot = SB71_LANE_BOT;
    sb71BA.topAt = walkTopLow71;
    sb71BA.botAt = sb71BotAt;
    sb71BA.carX = (s16)(CAP_X + FFX_CAP_DOOR_DX);     // (09/12) parado en el hueco de la puerta de la capsula (esta 11 px a la izquierda del centro)
    sb71BA.carY = (s16)(SB71_DOOR_Y + SB71_BEBOP_DROP);   // (26/11) unos px mas abajo: asi sale DELANTE de la capsula y no de atras
    sb71BA.landX = (s16)(CAP_X + SB71_BEBOP_LAND_DX); // salta al piso
    sb71BA.landY = SB71_BEBOP_LAND_Y;
    sb71BA.startOnCar = TRUE;
    sb71BA.carHold = 50;
    sb71BA.entryInFront = TRUE;                       // sale por DELANTE de la capsula (si no, asoma por detras)
    sb71BA.flashPal = PAL2;                           // parpadeo: el sprite pasa a PAL2 (quemada)

    sb71RA.laneTop = (s16)(LVL71_TOP_MIN + 4);
    sb71RA.laneBot = (s16)(SB71_LANE_BOT - 4);
    sb71RA.xMin = (s16)(camX - 40);                   // r->x = borde izquierdo del frame de 104
    sb71RA.xMax = (s16)(camX + SCREEN_W - 64);
    sb71RA.spawnX = (s16)(CAP_X + FFX_CAP_DOOR_DX - ROCKSTEADY_FRAME_W / 2);   // (09/12) del hueco de la puerta
    sb71RA.spawnY = SB71_DOOR_Y;
    sb71RA.emergeY = SB71_ROCK_LANE_Y;
    sb71RA.emergeStand = 40;
    sb71RA.pal = PAL3;                                // la paleta compartida con Bebop
    sb71RA.hp = 0;                                    // ROCKSTEADY_HP
    sb71RA.flashPal = PAL2;
}

static void sb71DuoCancel(void) {
    bebopDuoCancel(&sb71B);
    rocksteadyDuoCancel(&sb71R);
    sb71DuoSt = SBD_IDLE; sb71DuoT = 0; sb71DuoNext = SB71_DUO_RETRY_T;
}

static void sb71DuoUpdate(void) {
    Bebop* b = &sb71B; Rocksteady* r = &sb71R;
    bool bAlive = (bool)(b->hp > 0 && b->state != BEBOP_DEAD && b->state != BEBOP_GONE);
    bool rAlive = (bool)(r->hp > 0 && r->state != ROCKSTEADY_DEAD && r->state != ROCKSTEADY_GONE);
    if (!bAlive || !rAlive) {
        if (sb71DuoSt == SBD_MOVING) sb71DuoCancel();
        sb71DuoSt = SBD_IDLE;
        return;
    }
    const s16 leftCx  = (s16)(sb71Cam + 56);
    const s16 rightCx = (s16)(sb71Cam + SCREEN_W - 52);
    if (sb71DuoT < 0xFFFF) sb71DuoT++;
    s16 bcx = bebopGetCenterX(b), rcx = rocksteadyGetCenterX(r);
    switch (sb71DuoSt) {
    case SBD_IDLE: {
        if (sb71DuoT < sb71DuoNext || !bebopDuoFree(b) || !rocksteadyDuoFree(r)) break;
        s16 lane = (s16)((b->y + r->y) / 2);
        if (lane < SB71_DUO_LANE_MIN) lane = SB71_DUO_LANE_MIN;
        if (lane > SB71_DUO_LANE_MAX) lane = SB71_DUO_LANE_MAX;
        bool bLeft = (bool)(bcx <= rcx);
        bebopDuoGo(b, bLeft ? leftCx : rightCx, lane, bLeft ? 1 : -1);
        rocksteadyDuoGo(r, bLeft ? rightCx : leftCx, lane, bLeft ? -1 : 1);
        sb71DuoSt = SBD_MOVING; sb71DuoT = 0;
        break;
    }
    case SBD_MOVING:
        if (!bebopDuoActive(b) || !rocksteadyDuoActive(r) || sb71DuoT > SB71_DUO_MOVE_MAX) {
            sb71DuoCancel();
            break;
        }
        if (bebopDuoWaiting(b) && rocksteadyDuoWaiting(r)) {
            bebopDuoCharge(b);
            rocksteadyDuoCharge(r);
            sb71DuoSt = SBD_CHARGING; sb71DuoT = 0;
        }
        break;
    case SBD_CHARGING:
        if (!bebopDuoCharging(b) || !rocksteadyDuoCharging(r)) {
            b->duo = 0; r->duo = 0;                    // uno se freno (borde): el otro termina solo
            sb71DuoSt = SBD_IDLE; sb71DuoT = 0; sb71DuoNext = SB71_DUO_EVERY_T;
            break;
        }
        if (b->state == BEBOP_CHARGE && r->state == ROCKSTEADY_CHARGE &&
            sb71Abs((s16)(bcx - rcx)) <= SB71_DUO_HIT_DX && sb71Abs((s16)(b->y - r->y)) <= SB71_DUO_HIT_DY) {
            bebopDuoBump(b, (s8)((bcx < rcx) ? -1 : 1));
            rocksteadyDuoBump(r, (s8)((rcx < bcx) ? -1 : 1));
            XGM2_playPCMEx(boss_hit, sizeof(boss_hit), SOUND_PCM_CH3, 15, TRUE, FALSE);
            sb71DuoSt = SBD_IDLE; sb71DuoT = 0; sb71DuoNext = SB71_DUO_EVERY_T;
        }
        break;
    }
}

static void sb71Hits(Player** pls, u8 nPl) {
    if (bebopCanBeHit(&sb71B)) {
        s16 bcx = bebopGetCenterX(&sb71B);
        s16 by  = bebopGetCenterY(&sb71B);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHitsBoss(pls[k], bcx, by, BEBOP_BODY_HALF_W, BEBOP_BODY_H,
                                      BEBOP_HIT_DY_UP, BEBOP_HIT_DY_DOWN))
                continue;
            s16 dmg = isPlayerSpecialAttack(pls[k]) ? BEBOP_SPECIAL_DMG
                    : (isPlayerJumpKicking(pls[k]) ? BEBOP_JUMPKICK_DMG : 1);
            XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            if (bebopDamageFrom(&sb71B, dmg, getPlayerHurtCX(pls[k]))) addPlayerScore(pls[k], 5);
            break;
        }
    }
    if (rocksteadyCanBeHit(&sb71R)) {
        s16 bcx = rocksteadyGetCenterX(&sb71R);
        s16 by  = rocksteadyGetCenterY(&sb71R);
        for (u8 k = 0; k < nPl; k++) {
            if (!playerAttackHitsBoss(pls[k], bcx, by, ROCKSTEADY_BODY_HALF_W,
                                      ROCKSTEADY_BODY_H, RS_HIT_DY_UP, RS_HIT_DY_DOWN)) continue;
            rocksteadyDamage(&sb71R, isPlayerSpecialAttack(pls[k]) ? ROCKSTEADY_SPECIAL_DMG
                                   : (isPlayerJumpKicking(pls[k]) ? ROCKSTEADY_JUMPKICK_DMG : 1));
            XGM2_playPCMEx(boss_hit_v2_sfx, sizeof(boss_hit_v2_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            if (sb71R.state == ROCKSTEADY_DEAD) addPlayerScore(pls[k], 5);
            break;
        }
    }
    // Las balas de Rocksteady (filtran por altura: con el antiaereo le pegan al que salta).
    s16 hitX = 0;
    for (u8 k = 0; k < nPl; k++) {
        if (!playerCanBeHitAir(pls[k])) continue;
        if (!rocksteadyBulletCheckHitPlayer(getPlayerWorldX(pls[k]), getPlayerY(pls[k]),
                                            getPlayerJumpZ(pls[k]), &hitX)) continue;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);   // el golpe a la tortuga (como sfxHit del garage)
        playerHitProjectile(pls[k], hitX, ROCKSTEADY_BULLET_DMG);
    }
}

// Los sub-jefes se fueron (o no pudieron entrar): PAL3 y PAL2 vuelven a ser las del nivel y
// suena el tema del nivel otra vez (bossMusicDeath lo habia cortado con la muerte del segundo).
static void sb71Finish(bool resumeMusic) {
    sb71Release();
    PAL_setPalette(PAL3, foot_soldier_white_mega.palette->data, DMA_QUEUE);
    PAL_setPalette(PAL2, enemySheetPalette(), DMA_QUEUE);
    sb71St = SB_DONE;
    if (resumeMusic) stageResumeMusic();
}

static void sb71Update(Player** pls, u8 nPl, s16 camX) {
    if (sb71St == SB_OFF || sb71St == SB_DONE) return;
    if (sb71St == SB_WAIT) {
        if (!ffxCapsuleOpened()) return;
        // (03/12) Soldiers: ya no hay (la capsula no sale con ninguno vivo, ver special71). Quedan por si acaso los Mousers de
        // los huecos y los Rodney, que tambien usan PAL3 (la que pisa Bebop): los jefes esperan en la puerta abierta a que
        // mueran. Red de seguridad: pasados SB71_CLEAR_GIVEUP cuadros los que sobren se sacan sin explosion.
        if (stageAliveEnemies() + baxterRatAliveCount() + rod71Active() > 0) {
            if (++sb71Clear < SB71_CLEAR_GIVEUP) return;
            stageDismissEnemies();
            baxterRatReleaseAll();
            rod71Release();
        }
        // La puerta ya se abrio: Bebop sale apenas haya VRAM.
        if (!sprVramFits((u16)(bebop_boss.maxNumTile + SB71_VRAM_RESERVE)) ||
            SPR_getFreeVRAM() < bebop_boss.maxNumTile + SB71_VRAM_RESERVE) {
            if (++sb71Wait >= SB71_VRAM_GIVEUP) sb71Finish(TRUE);   // sin lugar: sin sub-jefes
            return;
        }
        sb71BuildArenas(camX);
        sb71BOut = TRUE;
        sb71St = SB_FIGHT;
        // Grito completo y despues el tema del jefe (boss_vo.h); el tema se corta con la muerte del 2do.
        // (09/12) Sin el grito de entrada de Bebop (vo NULL): solo el corte y el tema del jefe.
        bossVoStart(NULL, 0, music_boss, 80);
        bossMusicSetBosses(2);
        bebopSpawnArena(&sb71B, &sb71BA);             // carga la paleta compartida en PAL3
        bossFlashLoadLine(PAL2, bebop_boss.palette->data);   // la "quemada" (PAL2: no hay soldiers en esta pelea)
    }
    // --- Rocksteady: cuando Bebop ya salto de la capsula Y hay VRAM ---
    if (sb71BOut && !sb71ROut) {
        if (sb71RWait < SB71_ROCK_AFTER) sb71RWait++;
        else if (sprVramFits((u16)(rocksteady_boss.maxNumTile + SB71_VRAM_RESERVE)) &&
                 SPR_getFreeVRAM() >= rocksteady_boss.maxNumTile + SB71_VRAM_RESERVE) {
            sb71ROut = TRUE;
            rocksteadySpawnArena(&sb71R, &sb71RA);
        }
    }
    if (sb71BOut) {
        bebopUpdate(&sb71B, pls, nPl, camX, stageCamY);
    }
    if (sb71ROut) {
        rocksteadyUpdateN(&sb71R, camX, pls, nPl);
        rocksteadyBulletUpdate(camX);
    }
    sb71Hits(pls, nPl);
    if (sb71BOut && sb71ROut) sb71DuoUpdate();
    if (sb71BOut && bebopIsGone(&sb71B) && sb71ROut && sb71R.state == ROCKSTEADY_GONE)
        sb71Finish(TRUE);
}

static bool special71(u8 type, s8 side, s16 x, s16 camX) {
    (void)side;
    switch (type) {
    case SP_CAPSULE:
        // (26/11) Mega Mode: la capsula sale sin abejas y de ahi salen Bebop y Rocksteady (sb71*).
        if (sb71Mega) {
            // (03/12) La capsula no sale mientras queden soldiers vivos (la oleada se queda esperando: el escenario reintenta):
            // Bebop pisa PAL2/PAL3 y los soldiers vivos quedaban con los colores del jefe (tester: "Clown Foot Soldiers").
            if (stageAliveEnemies() > 0) return FALSE;
            if (!ffxCapsuleStart(x, CAP_BASE_Y, 0)) return FALSE;
            sb71St = SB_WAIT; sb71Wait = 0; sb71Clear = 0;
            return TRUE;
        }
        return ffxCapsuleStart(x, CAP_BASE_Y, CAP_BEES);
    case SP_MOUSER:  hole71Start((u8)x); return TRUE;
    case SP_WINDOW:  return window71Spawn((u8)x, camX);
    case SP_TNT:     return tnt71Spawn((u8)x);
    case SP_RODNEY:  return rod71Start(camX);
    default:         return TRUE;
    }
}

static u16 specialAlive71(void) {
    return (u16)(baxterRatAliveCount() + ffxAlive() + hole71Pending() + rod71Active() + (sb71Busy() ? 1 : 0));
}

// (10/11) La oleada siguiente NO arranca mientras siga la capsula del taladro (rumble, subida,
// puerta, abejas sueltas y vivas) ni queden Rodney vivos: primero la capsula, despues los del
// latigo, y recien muertos esos sigue el resto. La camara queda clavada todo ese tiempo
// (stage_level no suelta camLockX con specialAlive > 0).
// (09/12) La oleada de los 3 morados del final (W71_FINAL_A) tiene que morir entera antes de que entren los 3
// amarillos: stage_level dispara la siguiente apenas salio el ultimo de la anterior. waveAliveCap71 se llama cada
// cuadro con la oleada en curso, asi que ahi se anota cual es.
static s16 wave71Cur = -1;
static bool waveBusy71(void) {
    if (wave71Cur == W71_FINAL_A && stageAliveEnemies() > 0) return TRUE;
    return (bool)(ffxAlive() > 0 || rod71Active() > 0 || sb71Busy());
}

// (29/11) TOPE DE LANZAS: las oleadas de lanzas (waves71 indices 3, 4 y 5: x 356 con 2, x 411 y x 507 con 3 cada una)
// ralentizaban (Gustavo). Medido en el emulador sin LTO: la fabrica ya gasta 60-70% de CPU sin enemigos y cada soldier suma
// 8-13 puntos, asi que 3 lanzas + lo que quede vivo cruza el 100%. En esas oleadas hay como mucho W71_SPEAR_ALIVE vivos a la
// vez (solo baja el tope del nivel): el que sobra entra cuando cae uno (StageLevel.waveAliveCap, como la nieve).
#define W71_SPEAR_FIRST  3
#define W71_SPEAR_LAST   5
#define W71_SPEAR_ALIVE  2
static u16 waveAliveCap71(s16 waveIdx) {
    wave71Cur = waveIdx;
    return (waveIdx >= W71_SPEAR_FIRST && waveIdx <= W71_SPEAR_LAST) ? W71_SPEAR_ALIVE : 0;
}

// ---------------------------------------------------------------------------
// INTRO (18/10): los Mousers se llevan a Splinter
// ---------------------------------------------------------------------------
// Apenas arranca el nivel, el grupo de Mousers con Splinter a cuestas entra
// por la izquierda y cruza la pantalla hacia la derecha hasta salir. Recien
// ahi entran las tortugas, cayendo de un salto desde la izquierda (lo hace
// stage_level, ver introStep). Paleta propia en PAL3: en la fabrica no hay
// foot soldiers blancos y Granitor carga la suya al entrar.
#define INTRO_W          72        // celda del sprite
#define INTRO_FEET      176        // pies (y de pantalla del borde de abajo)
#define INTRO_SPEED_Q   448        // 1,75 px/f (8.8)
#define INTRO_ANIM_T      6        // frames de juego por cuadro de la anim
#define INTRO_DELAY      20        // un respiro despues del fundido

static Sprite* introSpr;
static s16 introX;
static u8  introAcc, introTick, introFrame;
static u16 introWait;

static void intro71Begin(u16* target) {
    for (u16 i = 0; i < 16; i++) target[48 + i] = mousers_splinter.palette->data[i];
    introSpr = SPR_addSprite(&mousers_splinter, -INTRO_W, INTRO_FEET - 64,
                             TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    introX = -INTRO_W;
    introAcc = 0; introTick = 0; introFrame = 0;
    introWait = INTRO_DELAY;
    if (introSpr) {
        SPR_setAutoAnimation(introSpr, FALSE);
        SPR_setAnimAndFrame(introSpr, 0, 0);
        SPR_setDepth(introSpr, (s16)(-INTRO_FEET));
    }
}

static bool intro71Step(s16 camX) {
    (void)camX;
    if (!introSpr) {                             // sin VRAM: sin intro
        PAL_setPalette(PAL3, foot_soldier_white_mega.palette->data, DMA_QUEUE);
        return FALSE;
    }
    if (introWait) { introWait--; return TRUE; }
    u16 t = (u16)(introAcc + INTRO_SPEED_Q);
    introAcc = (u8)(t & 0xFF);
    introX = (s16)(introX + (s16)(t >> 8));
    if (++introTick >= INTRO_ANIM_T) {
        introTick = 0;
        if (++introFrame >= 3) introFrame = 0;
        SPR_setFrame(introSpr, introFrame);
    }
    if (introX >= SCREEN_W) {                    // ya salio por la derecha
        SPR_releaseSprite(introSpr);
        introSpr = NULL;
        // (18/10) PAL3 pasa a ser la del blanco: Mousers, abejas, blancos
        // del cuchillo y columnas (Granitor la pisa al entrar).
        PAL_setPalette(PAL3, foot_soldier_white_mega.palette->data, DMA_QUEUE);
        return FALSE;
    }
    SPR_setPosition(introSpr, introX, (s16)(INTRO_FEET - 64));
    return TRUE;
}

// ---------------------------------------------------------------------------
// VAN ESTRELLADA (30/10): techo y paragolpes verdes sobre el fondo
// ---------------------------------------------------------------------------
// En el arcade la Van de las tortugas esta estrellada contra la pared del
// principio. bg_factory trae su carroceria gris/amarilla pero no el verde
// (PAL0 no lo tiene), asi que el techo y el paragolpes van como sprites en
// PAL1 (tools/gen_van_overlay.py). Estan pegados al fondo (se mueven con la
// camara) y atras de todo; se sueltan apenas salen de pantalla, asi que no
// ocupan VRAM en las peleas. Con 3-4 jugadores (modo liviano) no se ponen.
#define VAN_ROOF_X        0        // mundo
#define VAN_ROOF_Y        0
#define VAN_BUMPER_X     16
#define VAN_BUMPER_Y     49
#define VAN_W            80        // x de mundo donde termina el dibujo

static Sprite* vanRoof;
static Sprite* vanBumper;

static Sprite* vanMake(const SpriteDefinition* def) {
    Sprite* s = SPR_addSprite(def, 0, -256, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    if (!s) return NULL;                         // sin VRAM: queda sin el adorno
    SPR_setAutoAnimation(s, FALSE);
    SPR_setDepth(s, SPR_MAX_DEPTH);              // atras de todo (es parte del fondo)
    return s;
}

static void vanRelease71(void) {
    if (vanRoof)   { SPR_releaseSprite(vanRoof);   vanRoof = NULL; }
    if (vanBumper) { SPR_releaseSprite(vanBumper); vanBumper = NULL; }
}

static void vanUpdate71(s16 camX) {
    if (camX >= VAN_W) { vanRelease71(); return; }   // ya salio de pantalla
    if (!vanRoof)   vanRoof   = vanMake(&van_roof);
    if (!vanBumper) vanBumper = vanMake(&van_bumper);
    if (vanRoof)   SPR_setPosition(vanRoof,   (s16)(VAN_ROOF_X - camX),   VAN_ROOF_Y);
    if (vanBumper) SPR_setPosition(vanBumper, (s16)(VAN_BUMPER_X - camX), VAN_BUMPER_Y);
}

// ---------------------------------------------------------------------------
// SPLINTER ATADO (18/10) en la pared del fondo de la sala de Granitor
// ---------------------------------------------------------------------------
// Cuelga de una soga (que sale desde arriba de la pantalla) a la derecha de
// la puerta, como en el arcade. Se queda quieto 3-4 s y despues forcejea
// (frames 1-2-3-2) un par de ciclos antes de volver a quedarse quieto.
// tools/gen_factory_splinter.py parte el dibujo en dos:
//   - el cuerpo (5x10 tiles, filas 4-13) va en BG_A como OVERLAY de
//     stage_level (prioridad baja, PAL1 = la de las tortugas): como sprite,
//     en la pelea el limite de pixeles por linea (Granitor + tortugas) se
//     comia media figura. Animar = cargar los 50 tiles del frame.
//   - la soga en la franja del HUD (filas 0-3, que en BG_A no scrollean) va
//     como un sprite de 8x32, que se pide solo mientras esta en pantalla.
#define SPL_COL          242       // columna de tile de mundo (x 1936): soga en x 1971
#define SPL_ROW            4
#define SPL_TW             5
#define SPL_TH            10
#define SPL_ROPE_DX       32       // x del sprite de la soga dentro del dibujo
#define SPL_STILL_MIN    200       // frames quieto: 200..263 (3,3 a 4,4 s)
#define SPL_ANIM_T         5       // frames de juego por cuadro del forcejeo
#define SPL_CYCLES         2       // ciclos de forcejeo

static const u8 splStruggle[] = { 1, 2, 3, 2 };

static Sprite* splRope;
static u16 splWait;
static u8  splStep, splTick;       // splStep: 0 = quieto; 1.. = paso del forcejeo
static u8  splFrame;

// (12/11) LIBERACION: con Granitor desarmado la soga baja a Splinter hasta el piso (se alarga
// mientras baja) y ahi se suelta: pasa a splinter_free (3 cuadros, parado moviendo los brazos).
// El overlay de BG_A no se puede mover en vertical, asi que al empezar a bajar se lo borra y el
// mismo dibujo (cuadro 0) sigue como sprite (splinter_tied, FAR). Cada 3 filas la soga repite su
// dibujo, por eso SPL_DROP_DY es multiplo de 3: un segundo tramo de soga (splRope2), puesto en
// la fila multiplo de 3 que sigue, tapa el hueco que deja el cuerpo al bajar.
#define SPL_BODY_X       (SPL_COL * 8)         // x de mundo del cuerpo atado
#define SPL_BODY_Y         32                  // y de pantalla (fila 4 de tiles)
#define SPL_FEET_Y        106                  // pies del cuerpo atado (sin bajar)
#define SPL_DROP_DY        30                  // cuanto baja hasta el piso (multiplo de 3)
#define SPL_DROP_T          2                  // frames por px de bajada
#define SPL_WAIT_T         40                  // quieto antes de bajar
#define SPL_LAND_T         12                  // quieto en el piso antes de soltarse
#define SPL_FREE_X       1928                  // x de mundo del cuadro de splinter_free (56 px)
#define SPL_FREE_H         80
#define SPL_FREE_FEET     (SPL_FEET_Y + SPL_DROP_DY)   // pies al llegar al piso
#define SPL_FREE_T          8                  // frames por cuadro de los brazos
#define SPL_FREE_HOLD     100                  // frames libre antes de que las tortugas salten
#define SPL_FAIL_MAX      120                  // frames esperando VRAM antes de rendirse
typedef enum { SPLR_TIED = 0, SPLR_WAIT, SPLR_SPAWN, SPLR_CLEAR, SPLR_DROP, SPLR_LAND,
               SPLR_FREE, SPLR_DONE } SplPhase;
static const u8 splFreeSeq[] = { 0, 1, 2, 1 };
static Sprite* splRope2;           // tramo de soga que se alarga
static Sprite* splTied;            // el cuerpo atado bajando
static Sprite* splFree;            // Splinter suelto
static u8  splPhase;
static u8  splDy, splFail, splFStep;
static u16 splT, splHold;

static u16  splPal;                // (23/11) linea de paleta de Splinter: PAL3 (la del foot blanco) hasta Granitor, despues PAL2

static void splinterSetFrame(u8 f) {
    splFrame = f;
    stageOverlayFrame(splinter_tide_ts.tiles + (u32)f * (SPL_TW * SPL_TH) * 8);
    if (splRope) SPR_setFrame(splRope, f);
}

static void splinterInit71(void) {
    splRope = NULL;
    splRope2 = NULL; splTied = NULL; splFree = NULL;      // (12/11) los libera clearScene
    splPhase = SPLR_TIED; splDy = 0; splFail = 0; splFStep = 0; splT = 0; splHold = 0;
    splWait = SPL_STILL_MIN;
    splStep = 0;
    splTick = 0;
    // (23/11) Splinter lleva la paleta de los foot soldiers blancos: PAL3 hasta que arranca Granitor (que la pisa), asi se
    // ve atado desde que se avanza hacia la sala; ahi pasa a PAL2 (ver splinterToBossPal71).
    splPal = PAL3;
    splinterSetFrame(0);
}

// (23/11) Arranca Granitor y se queda con PAL3: Splinter (overlay, soga y los sprites que siguen) se muda a PAL2 con su paleta.
// Es seguro: bossStart71 corre con las oleadas terminadas y ningun foot soldier morado vivo (PAL2).
static void splinterToBossPal71(void) {
    PAL_setPalette(PAL2, splinter_tied.palette->data, DMA);
    stageOverlaySetPal(PAL2);
    splPal = PAL2;
    if (splRope) SPR_setPalette(splRope, PAL2);
}

static void splinterUpdate71(Player** pls, u8 nPl, s16 camX) {
    (void)pls; (void)nPl;
    if (splPhase >= SPLR_FREE) return;            // (12/11) ya sin soga: lo lleva splinterFree71

    // Quieto -> forcejeo (SPL_CYCLES vueltas de splStruggle) -> quieto
    if (splPhase != SPLR_TIED) {
        // (12/11) Liberandose: quieto (el cuadro 0 es el del sprite que baja)
    } else if (splStep == 0) {
        if (splWait) splWait--;
        else { splStep = 1; splTick = 0; splinterSetFrame(splStruggle[0]); }
    } else if (++splTick >= SPL_ANIM_T) {
        splTick = 0;
        if (++splStep > SPL_CYCLES * sizeof(splStruggle)) {
            splStep = 0;
            splWait = (u16)(SPL_STILL_MIN + (random() & 63));
            splinterSetFrame(0);
        } else {
            splinterSetFrame(splStruggle[(splStep - 1) & 3]);
        }
    }

    // La soga de arriba (sprite), solo en pantalla.
    s16 rx = (s16)(SPL_COL * 8 + SPL_ROPE_DX - camX);
    if (rx <= -8 || rx >= SCREEN_W) {
        if (splRope) { SPR_releaseSprite(splRope); splRope = NULL; }
        return;
    }
    if (!splRope) {
        splRope = SPR_addSprite(&splinter_rope, rx, 0, TILE_ATTR(splPal, FALSE, FALSE, FALSE));
        if (!splRope) return;                    // sin VRAM: se reintenta
        SPR_setAutoAnimation(splRope, FALSE);
        SPR_setDepth(splRope, SPR_MAX_DEPTH);
        SPR_setFrame(splRope, splFrame);
    }
    SPR_setPosition(splRope, rx, 0);
}

static void splinterRelease71(void) {
    if (splRope)  { SPR_releaseSprite(splRope);  splRope  = NULL; }
    if (splRope2) { SPR_releaseSprite(splRope2); splRope2 = NULL; }   // (12/11)
    if (splTied)  { SPR_releaseSprite(splTied);  splTied  = NULL; }
    if (splFree)  { SPR_releaseSprite(splFree);  splFree  = NULL; }
}

// (12/11) Splinter se libera. Se llama cada frame desde bossUpdate71 una vez que Granitor cayo;
// devuelve TRUE cuando ya paso SPL_FREE_HOLD frames suelto (o si no hubo VRAM para el dibujo):
// ahi arranca la salida de las tortugas. Sigue animandolo despues, mientras ellas saltan.
static bool splinterFree71(s16 camX) {
    const s16 bx = (s16)(SPL_BODY_X - camX);
    const s16 rx = (s16)(SPL_COL * 8 + SPL_ROPE_DX - camX);
    const u16 at = TILE_ATTR(PAL2, FALSE, FALSE, FALSE);   // (23/11) PAL2: la paleta de Splinter
    switch (splPhase) {
    case SPLR_TIED:
        splinterSetFrame(0);                       // deja de forcejear
        splPhase = SPLR_WAIT; splT = 0;
        break;

    case SPLR_WAIT:
        if (++splT >= SPL_WAIT_T) { splPhase = SPLR_SPAWN; splFail = 0; }
        break;

    case SPLR_SPAWN:                               // el sprite aparece ENCIMA del overlay...
        if (!splTied && sprVramFits(splinter_tied.maxNumTile))
            splTied = SPR_addSprite(&splinter_tied, bx, (s16)(SPL_BODY_Y - stageCamY), at);
        if (splTied) {
            SPR_setAutoAnimation(splTied, FALSE);
            SPR_setDepth(splTied, (s16)-(SPL_FEET_Y + stageCamY));
            splPhase = SPLR_CLEAR;
        } else if (++splFail > SPL_FAIL_MAX) {
            splPhase = SPLR_DONE;                  // sin VRAM: sigue colgado y sale la salida
        }
        break;

    case SPLR_CLEAR:                               // ...y un frame despues se borra el overlay
        stageOverlayClear();
        splPhase = SPLR_DROP; splDy = 0; splT = 0;
        victoryMusicStart();                       // (28/11) Splinter empieza a bajar: music_scene_clear2 (sigue por la cutscene)
        break;

    case SPLR_DROP:
        if (++splT >= SPL_DROP_T) { splT = 0; if (splDy < SPL_DROP_DY) splDy++; }
        SPR_setPosition(splTied, bx, (s16)(SPL_BODY_Y + splDy - stageCamY));
        SPR_setDepth(splTied, (s16)-(SPL_FEET_Y + splDy + stageCamY));
        if (splDy > 0) {
            // El tramo nuevo de soga: en la fila multiplo de 3 que cubre hasta la cabeza.
            const s16 ry = (s16)(((splDy + 2) / 3) * 3 - stageCamY);
            if (!splRope2 && sprVramFits(splinter_rope.maxNumTile)) {
                splRope2 = SPR_addSprite(&splinter_rope, rx, ry, at);
                if (splRope2) {
                    SPR_setAutoAnimation(splRope2, FALSE);
                    SPR_setDepth(splRope2, SPR_MAX_DEPTH);
                    SPR_setFrame(splRope2, 0);
                }
            }
            if (splRope2) SPR_setPosition(splRope2, rx, ry);
        }
        if (splDy >= SPL_DROP_DY) { splPhase = SPLR_LAND; splT = 0; splFail = 0; }
        break;

    case SPLR_LAND:                                // llego al piso: se suelta
        if (++splT < SPL_LAND_T) break;
        if (splTied)  { SPR_releaseSprite(splTied);  splTied  = NULL; }   // (primero: libera VRAM)
        if (splRope)  { SPR_releaseSprite(splRope);  splRope  = NULL; }
        if (splRope2) { SPR_releaseSprite(splRope2); splRope2 = NULL; }
        if (!splFree && sprVramFits(splinter_free.maxNumTile))
            splFree = SPR_addSprite(&splinter_free, (s16)(SPL_FREE_X - camX),
                                    (s16)(SPL_FREE_FEET - SPL_FREE_H - stageCamY), at);
        if (splFree) {
            SPR_setAutoAnimation(splFree, FALSE);
            SPR_setDepth(splFree, (s16)-(SPL_FREE_FEET + stageCamY));
            SPR_setFrame(splFree, splFreeSeq[0]);
            splPhase = SPLR_FREE; splT = 0; splFStep = 0; splHold = 0;
        } else if (++splFail > SPL_FAIL_MAX) {
            splPhase = SPLR_DONE;
        }
        break;

    case SPLR_FREE:                                // parado moviendo los brazos (0-1-2-1)
        if (++splT >= SPL_FREE_T) {
            splT = 0;
            splFStep = (u8)((splFStep + 1) & 3);
            SPR_setFrame(splFree, splFreeSeq[splFStep]);
        }
        SPR_setPosition(splFree, (s16)(SPL_FREE_X - camX), (s16)(SPL_FREE_FEET - SPL_FREE_H - stageCamY));
        if (splHold < SPL_FREE_HOLD) splHold++;
        break;

    default: break;
    }
    return (bool)(splPhase == SPLR_DONE || (splPhase == SPLR_FREE && splHold >= SPL_FREE_HOLD));
}

// ---------------------------------------------------------------------------
// (03/11) LAS DOS CAJAS DE PIZZA de la pelea con Granitor
// ---------------------------------------------------------------------------
// En el arcade hay dos cajas tiradas al costado izquierdo de la sala, contra
// la rampa (captura medida: arcade x 0..287 = mundo 1737..2024, es decir la
// pantalla del port va 1704..2024). Aparecen cuando arranca el jefe y quedan
// hasta que una tortuga las toca: le recupera toda la vida, la caja se abre
// con "ENERGY" y desaparece (mismo esquema que la del garage 4-1; sprite
// factory_pizza en PAL0, la del fondo).
#define PZ71_N            2
#define PZ71_FEET_DY     46    // la caja apoya en la fila 46 de la celda de 40x48
#define PZ71_BOX_X0       4    // la caja dentro de la celda
#define PZ71_BOX_X1      35
#define PZ71_PICK_DX     14
#define PZ71_PICK_DY     14
#define PZ71_OPEN_TICKS   8
#define PZ71_SHOW_TICKS  68
static const s16 pz71X[PZ71_N]    = { 1748, 1765 };   // celda (mundo)
static const s16 pz71Feet[PZ71_N] = {  116,  140 };   // pies de la caja (mundo)
enum { PZ_OFF = 0, PZ_WAIT, PZ_OPEN, PZ_DONE };
static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }
static u8      pz71St[PZ71_N];
static u16     pz71T[PZ71_N];
static Sprite* pz71Spr[PZ71_N];
static bool    pz71On;
static bool    pz71Voiced;     // (25/11) el "Pizza time!" suena una sola vez (son 2 cajas)

static void pizzaInit71(void) {
    pz71On = FALSE;
    pz71Voiced = FALSE;
    for (u8 i = 0; i < PZ71_N; i++) { pz71St[i] = PZ_OFF; pz71T[i] = 0; pz71Spr[i] = NULL; }
}

static void pizzaRelease71(void) {
    for (u8 i = 0; i < PZ71_N; i++) {
        if (pz71Spr[i]) { SPR_releaseSprite(pz71Spr[i]); pz71Spr[i] = NULL; }
    }
}

static void pizzaUpdate71(Player** pls, u8 nPl, s16 camX) {
    if (!pz71On) return;
    for (u8 i = 0; i < PZ71_N; i++) {
        if (pz71St[i] == PZ_DONE) continue;
        if (pz71St[i] == PZ_OFF) {
            if (!sprVramFits(pizza_box.maxNumTile)) continue;   // se reintenta
            pz71Spr[i] = SPR_addSprite(&pizza_box, 0, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            if (!pz71Spr[i]) continue;
            SPR_setAutoAnimation(pz71Spr[i], FALSE);
            pz71St[i] = PZ_WAIT;
            if (!pz71Voiced) {                  // (25/11) aparecen las cajas: "Pizza time!"
                bossVoPizzaTime();
                pz71Voiced = TRUE;
            }
        }
        if (pz71St[i] == PZ_WAIT) {
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
                if (!cpuAllyMayEat(p)) continue;   // (03/12) co-op CPU: solo con la barra baja
                s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
                if (fx < pz71X[i] + PZ71_BOX_X0 - PZ71_PICK_DX || fx > pz71X[i] + PZ71_BOX_X1 + PZ71_PICK_DX) continue;
                if (a16((s16)(p->y - pz71Feet[i])) > PZ71_PICK_DY) continue;
                p->health = PLAYER_MAX_HEALTH;            // toda la vida
                XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
                pz71St[i] = PZ_OPEN; pz71T[i] = 0;
                break;
            }
        } else if (pz71St[i] == PZ_OPEN) {
            if (++pz71T[i] >= 2 * PZ71_OPEN_TICKS + PZ71_SHOW_TICKS) {
                SPR_releaseSprite(pz71Spr[i]); pz71Spr[i] = NULL;
                pz71St[i] = PZ_DONE;
                continue;
            }
        }
        if (pz71Spr[i]) {
            s16 f = 0;
            if (pz71St[i] == PZ_OPEN)
                f = (pz71T[i] < PZ71_OPEN_TICKS) ? 1 : (pz71T[i] < 2 * PZ71_OPEN_TICKS) ? 2 : 3;
            SPR_setAnimAndFrame(pz71Spr[i], 0, f);
            SPR_setPosition(pz71Spr[i], (s16)(pz71X[i] - camX), (s16)(pz71Feet[i] - PZ71_FEET_DY - stageCamY));
            SPR_setDepth(pz71Spr[i], (s16)(-pz71Feet[i]));
        }
    }
}

// ---------------------------------------------------------------------------
// (03/11) SALIDA: las tortugas saltan al hueco del ascensor
// ---------------------------------------------------------------------------
// Con Granitor desarmado no se corta en seco: cada tortuga camina (si esta
// lejos) hasta un punto delante del ascensor, SALTA al hueco oscuro que hay al
// pie de su puerta (centro x 1872, pies en la fila 97, el borde del piso) y se
// hunde con los cuadros de la caida del pozo (anim 21: cae con los brazos
// arriba y queda solo la mirada), como la salida del 2-1. Saltan de a una.
// Cuando no queda ninguna, EX71_HOLD frames de sala vacia y recien ahi el jingle.
#define EX71_X           1872   // centro del hueco (mundo)
#define EX71_Y             97   // lane de caida: el borde de arriba del piso
#define EX71_SPREAD        10   // separacion entre una tortuga y otra al caer
#define EX71_DX            64   // punto de salto: a este costado del hueco...
#define EX71_PRE_Y        114   // ...y a esta lane (mas adelante)
#define EX71_RANGE_X       88   // mas cerca que esto: salta sin caminar
#define EX71_RANGE_Y       32
#define EX71_JUMP_F        44
#define EX71_SETTLE_MAX   120
#define EX71_WALK_MAX     360
#define EX71_HOLD          60
typedef enum { EX_WAIT = 0, EX_WALK, EX_READY, EX_JUMP, EX_SINK, EX_GONE } ExState71;
static u8  ex71On;
static u8  ex71St[MAX_PLAYERS];
static u16 ex71T, ex71Hold;

static bool bossExit71(Player** pls, u8 nPl) {
    if (!ex71On) {
        ex71On = TRUE; ex71T = 0; ex71Hold = 0;
        for (u8 k = 0; k < MAX_PLAYERS; k++) ex71St[k] = (k < nPl) ? EX_WAIT : EX_GONE;
    }
    if (ex71T < 0xFFF0) ex71T++;
    bool busy = FALSE, allGone = TRUE;
    for (u8 k = 0; k < nPl; k++)
        if (ex71St[k] == EX_JUMP || ex71St[k] == EX_SINK) busy = TRUE;

    for (u8 k = 0; k < nPl; k++) {
        Player* p = pls[k];
        if (ex71St[k] != EX_GONE && (isPlayerGameOver(p) || !p->sprite)) ex71St[k] = EX_GONE;
        if (ex71St[k] != EX_GONE && ex71St[k] != EX_WAIT) p->invincible = 2;   // nada las toca

        switch (ex71St[k]) {
        case EX_WAIT:
            // Termina lo que estaba haciendo (golpe, salto, levantarse...).
            if (((p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p)) ||
                ex71T >= EX71_SETTLE_MAX) {
                p->state = STATE_IDLE;
                p->jumpZ = 0; p->jumpZq = 0;
                p->invincible = 2;
                stageScriptMask |= (u8)(1 << k);
                ex71St[k] = EX_WALK;
            }
            break;

        case EX_WALK: {
            s16 fx = (s16)(p->x + FOOT_DX);
            s16 dx = (s16)(fx - EX71_X); if (dx < 0) dx = (s16)-dx;
            s16 dy = (s16)(p->y - EX71_Y); if (dy < 0) dy = (s16)-dy;
            if (dx <= EX71_RANGE_X && dy <= EX71_RANGE_Y + (EX71_PRE_Y - EX71_Y)) {
                playerCutsceneStand(p);
                ex71St[k] = EX_READY;
                break;
            }
            s16 side = (fx <= EX71_X) ? -1 : 1;
            if (playerCutsceneWalkTo(p, (s16)(EX71_X + side * EX71_DX - FOOT_DX), EX71_PRE_Y) ||
                ex71T >= EX71_SETTLE_MAX + EX71_WALK_MAX)
                ex71St[k] = EX_READY;
            break;
        }

        case EX_READY:
            if (!busy) {
                playerExitJumpStart(p, (s16)(EX71_X - FOOT_DX + (s16)k * EX71_SPREAD - (s16)((nPl - 1) * EX71_SPREAD) / 2),
                                    EX71_Y, EX71_JUMP_F, PLAYER_EXIT_JUMP_PEAK);
                ex71St[k] = EX_JUMP;
                busy = TRUE;
            } else {
                playerCutsceneStand(p);              // espera su turno
            }
            break;

        case EX_JUMP:
            if (playerExitJumpStep(p)) {
                playerManholeEnter(p);               // cae por el hueco (anim 21)
                ex71St[k] = EX_SINK;
            }
            break;

        case EX_SINK:
            // (stage_level ya corre playerManholeStep de quien esta en el pozo)
            if (playerManholeGone(p)) {
                if (p->sprite) SPR_setVisibility(p->sprite, HIDDEN);
                ex71St[k] = EX_GONE;
            }
            break;

        default: break;
        }
        if (ex71St[k] != EX_GONE) allGone = FALSE;
    }
    if (!allGone) { ex71Hold = 0; return FALSE; }
    return ++ex71Hold >= EX71_HOLD;
}

// ---------------------------------------------------------------------------
// Jefe: Granitor y sus llamas
// ---------------------------------------------------------------------------
static Granitor granitor;

static void bossInit71(void) {
    granitorInit(&granitor);
    ex71On = 0;
}

static void bossStart71(s16 camX, s16 levelW) {
    (void)levelW;
    // (18/10) Cae del techo frente a la puerta del ascensor (camX + 24 +
    // GRAN_DROP_DX = la x 200 de pantalla).
    granitorSpawn(&granitor, (s16)(camX + 24), (s16)(camX + SCREEN_W - 24),
                  LVL71_TOP_MIN, 216, walkTopLow71);
    pz71On = TRUE;                               // (03/11) las dos cajas de pizza
    splinterToBossPal71();                       // (23/11) Granitor toma PAL3: Splinter pasa a PAL2
}

// ---------------------------------------------------------------------------
// (30/11) "We gotta save Splinter": apenas entran las tortugas al nivel (terminada la intro de los Mousers) suena la
// voz (canal de las voces, como hang_on_guys / pizza_time) y el globo (we_got_to_save_splinter_bubble, 64x32, PAL1,
// tools/gen_globos_lang.py) sigue la cabeza de P1 mientras dura. Una sola vez por partida del nivel.
// ---------------------------------------------------------------------------
#define SAVE_BUB_TAIL_X    38      // columna de la punta de la cola del globo (la cola es la del hang_on_guys)
#define SAVE_BUB_HEAD      66      // de los pies a lo alto de la cabeza (como HITBTN_HEAD en player.c)
#define SAVE_BUB_GAP        2      // aire entre la punta de la cola y la cabeza
#define SAVE_BUB_MIN_Y      4      // mientras cae desde arriba no se sale por el borde de arriba
#define SAVE_BUB_TAIL_F     6      // cuadros que sigue el globo despues de la voz
static u8      saveSt;             // 0 todavia no, 1 sonando, 2 ya fue
static u16     saveT;
static Sprite* saveBub;

static void saveSplinterUpdate71(Player** pls, s16 camX) {
    if (saveSt == 2) return;
    Player* p = pls[0];
    if (saveSt == 0) {
        saveSt = 1; saveT = 0;
        XGM2_playPCMEx(we_got_to_save_splinter_vo, sizeof(we_got_to_save_splinter_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        if (sprVramFits(LRES(we_got_to_save_splinter_bubble)->maxNumTile)) {
            saveBub = SPR_addSprite(LRES(we_got_to_save_splinter_bubble), 0, -128, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
            if (saveBub) SPR_setDepth(saveBub, SPR_MIN_DEPTH);
        }
    }
    const u16 voF = (u16)(((u32) sizeof(we_got_to_save_splinter_vo) * (IS_PAL_SYSTEM ? 50 : 60)) / 6650);
    if (++saveT >= (u16)(voF + SAVE_BUB_TAIL_F)) {
        if (saveBub) { SPR_releaseSprite(saveBub); saveBub = NULL; }
        saveSt = 2;
        return;
    }
    if (saveBub) {
        // En el 7-1 no hay camara vertical (stageCamY = 0): la cabeza esta a (p->y - Z - HEAD) de pantalla.
        s16 bx = (s16)(p->x - camX + PLAYER_SPRITE_W / 2 - SAVE_BUB_TAIL_X);
        s16 by = (s16)(p->y - stageCamY - playerDrawZ(p) - SAVE_BUB_HEAD - 32 - SAVE_BUB_GAP);
        if (bx < 0) bx = 0;
        if (bx > SCREEN_W - 64) bx = (s16)(SCREEN_W - 64);
        if (by < SAVE_BUB_MIN_Y) by = SAVE_BUB_MIN_Y;
        SPR_setPosition(saveBub, bx, by);
    }
}

// ---------------------------------------------------------------------------
// (18/10) Ganchos del nivel: Splinter + Mousers + lasers/capsula/abejas +
// columnas.
// ---------------------------------------------------------------------------
static void levelInit71(void) {
    wave71Cur = -1;                              // (09/12)
    vanRoof = NULL; vanBumper = NULL;            // (30/10) los sprites los libera clearScene
    for (u8 h = 0; h < HL71_N; h++) {            // (03/11, 09/11: dos) huecos de los Mousers
        hl71Spr[h] = NULL; hl71Used[h] = FALSE; hl71Open[h] = FALSE; hl71Left[h] = 0;
    }
    for (u8 w = 0; w < WN71_N; w++) { wn71Broken[w] = FALSE; wn71Spr[w] = NULL; }   // (09/11)
    for (u16 i = 0; i < ROD71_MAX; i++) robotInit(&rod71[i]);
    tntInit(); tnt71HitMask = 0;
    vanUpdate71(0);                              // ya estan durante la intro
    splinterInit71();
    ffxInit();
    sb71Init();                                  // (26/11) sub-jefes de Mega Mode
    baxterRatInitAll();
    thInit(stageExtraVram(), pillars71, 2, 78);   // 78: sin camara vertical
    pizzaInit71();
    saveSt = 0; saveT = 0; saveBub = NULL;       // (30/11) "We gotta save Splinter" (los sprites los libera clearScene)
}

// (02/12) CINTA TRANSPORTADORA del fondo (arriba a la izquierda de la plataforma NFP-1): rayas diagonales de 12 px que
// corren a la DERECHA a BELT_PX_PER_SEC (20 px/s = 1 px cada 3 cuadros NTSC). Se animan 5 tiles del fondo
// reescribiendolos en VRAM al cambiar de fase (stage_bg.c sbgPokeCell); las fases las genera
// tools/gen_factory_belt.py. Velocidad por cuadro en Q8, segun la norma (el tiempo manda, no los cuadros).
#define BELT_STEP_Q8_NTSC  85      // 20 px/s / 60 Hz * 256
#define BELT_STEP_Q8_PAL  102      // 20 px/s / 50 Hz * 256
static u16 beltAcc;                // Q8, 0 .. 12*256-1
static u8  beltPhase = 0xFF;       // ultima fase escrita (0xFF = ninguna: escribe en la primera llamada)
static void beltStep71(void) {
    beltAcc = (u16)(beltAcc + (IS_PAL_SYSTEM ? BELT_STEP_Q8_PAL : BELT_STEP_Q8_NTSC));
    if (beltAcc >= (u16)(BELT_PHASES << 8)) beltAcc = (u16)(beltAcc - (BELT_PHASES << 8));
    u8 ph = (u8)(beltAcc >> 8);
    if (ph == beltPhase) return;
    beltPhase = ph;
    for (u16 k = 0; k < BELT_KINDS; k++) sbgPokeCell(beltCol[k], BELT_ROW, beltTile[k][ph]);
}

static void levelUpdate71(Player** pls, u8 nPl, s16 camX) {
    beltStep71();                                // (02/12) cinta transportadora del fondo
    vanUpdate71(camX);                           // (30/10)
    splinterUpdate71(pls, nPl, camX);
    ffxLasersUpdate(pls, nPl, camX);
    ffxUpdate(pls, nPl, camX, 96, 208);
    sb71Update(pls, nPl, camX);                  // (26/11) Bebop y Rocksteady (Mega Mode)
    baxterRatSetArena(camX, (s16)(camX + SCREEN_W), LVL71_TOP_MIN, 216);
    hole71Update(camX);                          // (03/11)
    window71Update(camX);                        // (09/11)
    tnt71Update(pls, nPl, camX);
    rod71Update(pls, nPl, camX);
    baxterRatUpdateAll(pls, nPl, camX, walkTopLow71);
    baxterRatPlayerHits(pls, nPl);
    thPillarsUpdate(pls, nPl, camX, 0);
    pizzaUpdate71(pls, nPl, camX);               // (03/11) ya activas con el jefe
    saveSplinterUpdate71(pls, camX);             // (30/11) voz + globo al entrar
}

static void levelRelease71(void) {
    vanRelease71();                              // (30/10)
    splinterRelease71();
    ffxRelease();
    sb71Release();                               // (26/11)
    baxterRatReleaseAll();
    for (u8 h = 0; h < HL71_N; h++)             // (03/11)
        if (hl71Spr[h]) { SPR_releaseSprite(hl71Spr[h]); hl71Spr[h] = NULL; }
    for (u8 w = 0; w < WN71_N; w++)             // (09/11)
        if (wn71Spr[w]) { SPR_releaseSprite(wn71Spr[w]); wn71Spr[w] = NULL; }
    glassFallRelease();                          // (30/11)
    rod71Release();
    tntReleaseAll();
    thRelease();
    pizzaRelease71();
    if (saveBub) { SPR_releaseSprite(saveBub); saveBub = NULL; }     // (30/11)
}

static bool bossUpdate71(Player** pls, u8 nPl, s16 camX) {
    granitorUpdate(&granitor, pls, nPl, camX);
    granitorFlameUpdate(pls, nPl, camX);
    s8 killer = -1;
    if (granitorPlayerHits(&granitor, pls, nPl, &killer) && killer >= 0)
        addPlayerScore(pls[(u8)killer], 5);
    // (03/11) Desarmado: las tortugas saltan al hueco del ascensor (bossExit71).
    if (!granitorIsGone(&granitor)) return FALSE;
    // (12/11) Antes se libera a Splinter (la soga lo baja al piso y se suelta).
    if (!splinterFree71(camX)) return FALSE;
    return bossExit71(pls, nPl);
}

static bool bossDying71(void) {
    return granitorIsDying(&granitor);
}

static void bossRelease71(void) {
    granitorRelease(&granitor);
}

static const PlayerWallSpan lvl71FlipSpans[1] = { { 1956, 2001 } };

static const StageLevel level71 = {
    .bg           = &bg_factory,
    .fg           = &bg_factory_fg,
    // (18/10) Las columnas llegan hasta arriba: lo que cae en las filas del
    // HUD (que en BG_A no scrollean) va como sprites (fgTop), como en la cloaca.
    .fgTop        = &factory_fg_top,
    .fgTopX       = lvl71FgTopX,
    .fgTopN       = LVL71_FGTOP_N,
    .fgTopF       = lvl71FgTopF,
    .fgTopFrames  = LVL71_FGTOP_FRAMES,
    .ovCol        = SPL_COL,           // (18/10) Splinter atado (overlay en BG_A)
    .ovRow        = SPL_ROW,
    .ovW          = SPL_TW,
    .ovH          = SPL_TH,
    .ovPal        = PAL3,              // (23/11) Splinter con la paleta de Gustavo = la del foot blanco (PAL3 hasta Granitor); en la pelea pasa a PAL2
    .extraTiles   = TH_VRAM_TILES,     // (18/10) columnas con laser (techno_hazards)
    .bgSlots      = 384,            // >= 358, el peor caso medido
    .maxAlive1P   = 4,               // (18/11) 5 -> 4 (se llenaba de enemigos); (15/11) VRAM medida con rescomp: tortuga 64 + soldier 53-62 tiles
    .maxAlive2P   = 3,               // (04/12) 4 -> 3 (Gustavo: con 4 vivos y 2 jugadores hay ralentizacion)
    .levelW       = LVL71_W,
    .flipSpans    = lvl71FlipSpans,    // (14/11) voltereta: la diagonal del final de la fabrica
    .flipN        = 1,
    .walkTop      = lvl71WalkTop,
    .walkCols     = LVL71_COLS,
    .walkYMin     = LVL71_TOP_MIN,
    .walkYMax     = 216,
    .ledgeTop     = PLAT_TOP,          // (18/10) la plataforma NFP-1
    .ledgeBot     = PLAT_BOT,
    .ledgeX0      = PLAT_X0,
    .ledgeX1      = PLAT_X1,
    .ledgeInset   = PLAT_INSET,
    .waves        = waves71,
    .nWaves       = sizeof(waves71) / sizeof(waves71[0]),
    .bossFeetX    = 1800,
    .music        = music_garage,     // (09/10) "Parking Garage (2-3) & The Factory (4)"; antes sonaba el del 2-1
    .musicVol     = 80,
    .bossMusic    = music_boss,
    .bossMusicVol = 80,
    .bossInit     = bossInit71,
    .bossStart    = bossStart71,
    .bossUpdate   = bossUpdate71,
    .bossDying    = bossDying71,
    .bossRelease  = bossRelease71,
    .introBegin   = intro71Begin,      // (18/10) los Mousers se llevan a Splinter
    .dropFrozen   = TRUE,              // (22/11) caen con el frame de la cinematica de la azotea
    .introStep    = intro71Step,
    .levelInit    = levelInit71,       // (18/10) Splinter, Mousers, capsula, lasers, columnas
    .levelUpdate  = levelUpdate71,
    .levelRelease = levelRelease71,
    .specialSpawn = special71,
    .specialAlive = specialAlive71,
    .waveBusy     = waveBusy71,       // (10/11) capsula -> abejas muertas -> Rodney -> resto
    .waveAliveCap = waveAliveCap71,   // (29/11) lanzas: 2 vivas a la vez
    .nextScene    = SCENE_CUT_SPLINTER,   // (18/10) 5-1 -> Splinter -> 5-2 (dojo)
};

SceneId showScene71() {
    return stageLevelRun(&level71);
}
