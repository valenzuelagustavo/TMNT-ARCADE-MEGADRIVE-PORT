// ===========================================================================
// level3_1.c - Scene 3: la CLOACA (sewer) (26/09)
// ===========================================================================
// Primer nivel armado con material del proyecto del companero (Ray Project).
// (28/09) Fondo y primer plano NUEVOS, sacados de la hoja "Arcade - Teenage
// Mutant Ninja Turtles - Backgrounds - Stage 3.png" (tools/gen_level3_1_bg.py);
// la colision sigue siendo la pintada de Ray (col_sewer.bin ->
// level3_1_limits.c, ver tools/gen_level3_1.py).
//
// Desde la Scene 4 el motor vive en stage_level.c: aca solo quedan los datos
// del nivel (fondo, franja caminable, oleadas, musica) y los ganchos del jefe.
//
// FONDO: 2253 tiles unicos, en el formato ancho de stage_bg.c (no entra en
// un IMAGE); peor caso en 42 columnas: 796. PRIMER PLANO: los caños (74
// tiles) en BG_A con prioridad alta; las tortugas pasan por detras.
//
// ESCALON (28/09): la vereda y el canal ya no son una sola franja. La cara
// del escalon (el recuadro negro pintado en "ejemplo de escalon.png":
// filas 192..213 del fondo = Y de mundo 160..181; el 29/09 se agrando un tile
// hacia abajo, hasta 189) no se pisa: desde la vereda
// uno se deja caer al agua, y desde el agua hay que SALTAR para subir (ver
// ledgeTop/ledgeBot en stage_level.h).
//
// JEFE: BAXTER STOCKMAN (baxter.c). Con las oleadas limpias y la camara en el
// fondo entra volando por la izquierda; cuando su nave explota y no quedan ratas
// (04/12) sale SLASH (slash_boss.c: entra nadando por la derecha, salta a la
// plataforma y pelea solo ahi) y, al hundirse, empieza la escena final.
// PAL3 es del jefe de turno.
// Musica: music_level3 (res/audio.res), el tema del sewer; en Mega Mode music_level3_mega (03/12).
// ===========================================================================

#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "scenes.h"
#include "level3_1.h"          // pal_sewer, bg_sewer_map, bg_sewer_fg (rescomp)
#include "level3_1_far.h"      // (18/11) bg_sewer_tiles (FAR)
#include "level3_1_limits.h"   // lvl31WalkTop (generado)
#include "level3_1_fgtop.h"    // lvl31FgTopX (generado, tools/gen_level3_1_bg.py)
#include "stage_level.h"
#include "hud.h"               // (20/12) HUDC_P1
#include "enemy.h"             // ENEMY_TYPE_*
#include "baxter.h"
#include "slash_boss.h"      // (04/12) Slash: la pelea entre Baxter y la escena final
#include "props_2_1.h"        // (03/11) pizza_time_bubble
#include "pizza_far.h"        // (12/11) pizza_box: la caja de pizza de todos los niveles (PAL1, la de las tortugas)
#include "boss_vo.h"           // (01/10)
#include "audio.h"
#include "player.h"
#include "sfx_mix.h"

#define SCREEN_W            320
// (18/10) Tope de la vereda: 96 + los 8 px que se bajo la colision (ver
// SIDEWALK_DY en tools/gen_level3_1.py), para no pisar la pared.
#define LVL31_WALK_MIN      104
#define LVL31_W            1248
#define LVL31_LEDGE_TOP     160     // ultima Y de pies de la vereda
#define LVL31_LEDGE_BOT     190     // primera Y de pies del canal (29/09: +1 tile)

static const SbgRaw sewer31 = {
    (const u32*) bg_sewer_tiles,
    (const u16*) bg_sewer_map,
    LVL31_W / 8, 32,        // (29/09) 32 filas: el fondo entero hasta la fila 255
    &pal_sewer,
};

// ---------------------------------------------------------------------------
// OLEADAS: se disparan cuando los PIES del que va adelante pasan trigX; la
// camara queda clavada en lockX hasta que caen todos los de la oleada.
// ---------------------------------------------------------------------------
// (08/11) OLEADAS DE LA ROM DEL ARCADE (area 3 = la cloaca): tools/rip_arcade_spawns.py saca los
// registros de spawn (x del scroll, carril, tipo, lado, dificultad minima) y
// tools/gen_level3_waves.py arma esta tabla. camara del port = x del registro - 352 (el scroll de
// spawn arranca en 352; Baxter esta en x 1276 = camara 924). Lado: sin el bit 6 entra por la DERECHA,
// con el bit 6 por la IZQUIERDA. Tipos: 00 morado, 01 espada (SWD), 02 martillo (H), 03 cuchillo (KN);
// las ondulaciones del agua (kind 17) sueltan un morado a los 90 cuadros (WA, en X de mundo
// registro + 19); los dos morados de los caños (kind 00 param 05); los huecos (kind 4F) = SP_MOUSERS
// con la cantidad de la tabla mouser_hole_counts de la ROM. Un registro sale si la dificultad >= su
// minimo: aca va la de 1 jugador (3); mas jugadores y el Arcade Mode suman soldados (diffWaveExtra).
// (Antes: oleadas medidas a ojo del video, 12/10; el arcade tambien trae espadas, que no estaban.)
#define P   ENEMY_TYPE_FOOT_SOLDIER
#define SWD ENEMY_TYPE_FOOT_SOLDIER_WHITE
#define KN  ENEMY_TYPE_FOOT_SOLDIER_KNIFE
#define H   ENEMY_TYPE_FOOT_SOLDIER_HAMMER
#define WA  STAGE_IN_WATER
#define SP_MOUSERS (STAGE_SPECIAL + 0)
#define MO SP_MOUSERS
static const StageWave waves31[] = {
    {    0,    0, 6, { P, P, P, KN, SWD, KN }, { WA, WA, WA, -1, +1, -1 }, { 291, 240, 189, 0, 0, 0 } },
    {  204,   32, 3, { H, KN, H }, { +1, -1, +1 }, { 0, 0, 0 } },
    {  332,  160, 3, { SWD, H, KN }, { +1, +1, -1 }, { 0, 0, 0 } },
    {  396,  224, 5, { H, H, KN, KN, MO }, { +1, +1, -1, -1, 4 }, { 0, 0, 0, 0, 0 } },
    // (02/12) Los dos morados de los canos entran COLGADOS (STAGE_PIPE_R el 4to, STAGE_PIPE_L el 5to): uno por
    // cada lado, avanzan hasta casi el centro y se sueltan. Camara trabada en 396 (antes 368) para que las
    // tuberias del primer plano (x 385..721 de la imagen) cubran toda la pantalla.
    {  568,  396, 6, { P, P, P, P, P, MO }, { WA, WA, WA, STAGE_PIPE_R, STAGE_PIPE_L, 7 }, { 643, 599, 555, 0, 0, 1 } },
    {  658,  486, 1, { MO }, { 6 }, { 2 } },
    // (20/12) La reja de los postes: 2 foots de espada (antes 3, los del arcade; pedido de Gustavo tras un reporte de un tester).
    // Son 2 en TOTAL con cualquier cantidad de jugadores y dificultad: lvl31WaveCap no deja que los extras los suban.
    {  748,  576, 2, { SWD, SWD }, { +1, +1 }, { 0, 0 } },
    {  844,  672, 4, { KN, KN, KN, MO }, { +1, +1, +1, 5 }, { 0, 0, 0, 3 } },
    // (04/12) Camara trabada en 816 (antes 800): con 800 el ultimo poste (x 797..813, la reja) asomaba en el borde izquierdo de
    // la pantalla; con 816 sale entero, se sueltan los postes (SW_POLE_CAM1) y se libera su VRAM. trigX = lockX + 172 (la camara
    // sigue a los pies con 120 px de zona muerta y los pies estan 52 px a la derecha de x), como en las demas; los X de las que
    // salen del agua corren los mismos 16 px para quedar en el mismo lugar de la pantalla.
    {  988,  816, 7, { P, P, P, H, KN, KN, MO }, { WA, WA, WA, +1, -1, -1, 5 }, { 1116, 1090, 1064, 0, 0, 0, 4 } },
    { 1068,  896, 6, { P, P, P, KN, KN, KN }, { WA, WA, WA, -1, -1, -1 }, { 1196, 1170, 1144, 0, 0, 0 } },
};
#undef P
#undef SWD
#undef KN
#undef H
#undef WA
#undef MO

#define LVL31_WAVE_GATE   6     // (20/12) indice en waves31 de la oleada de la reja (x 748)
static u8 lvl31WaveCap(s16 i) { return (i == LVL31_WAVE_GATE) ? 2 : 0; }

// ---------------------------------------------------------------------------
// MISILES DEL AGUA (29/09)
// ---------------------------------------------------------------------------
// Si una tortuga se queda en el CANAL (pies >= LVL31_LEDGE_BOT) unos 4
// segundos, sale un misil del agua. Uno cada 4 segundos mientras siga en el
// agua; subirse a la vereda reinicia la cuenta.
//   - (29/09) EMERGE: aparece del lado de la pantalla MAS LEJANO a la
//     tortuga (SW_MIS_EDGE px adentro del borde), por su lane, saliendo del
//     agua desde abajo (SW_MIS_Z0) y sube hasta SW_MIS_Z. Recien ahi sale
//     derecho en X hacia la tortuga hasta dejar la camara. Mientras sube
//     no pega.
//   - Pega a las TORTUGAS (1 barra); a los foot soldiers no les hace nada.
//   - Saltando por encima (pies a mas de SW_MIS_CLEAR) se lo esquiva.
//   - Al pegar desaparece y en su lugar queda la explosion (7 frames, una
//     vez); al terminar se suelta el sprite.
// El arte (el de Traag, ver tools/gen_sewer_missile.py) va en PAL2: el misil
// mira a la DERECHA y la explosion impacta de derecha a izquierda, asi que
// el misil se espeja si va a la izquierda y la explosion si iba a la derecha.
// VRAM: 32 tiles por misil y 16 por explosion; a lo sumo uno de cada por
// tortuga (el misil cruza la pantalla en ~1,5 s y sale otro cada 4 s).
#define SW_WATER_SECS       4
#define SW_MIS_MAX          MAX_PLAYERS
#define SW_MIS_SPEED        4       // px/frame
#define SW_MIS_Z           28       // altura de vuelo sobre los pies (antes 18)
#define SW_MIS_Z0         (-10)     // arranca por debajo de la linea del agua
#define SW_MIS_RISE         2       // px/frame que sube al emerger
#define SW_MIS_EDGE        40       // px adentro del borde donde emerge
#define SW_MIS_HALF_X      14       // |dx| con el centro de la tortuga para pegar
#define SW_MIS_TOL_Y       12       // |dy| de lane para pegar
#define SW_MIS_CLEAR       40       // con los pies mas alto que esto, pasa por abajo
#define SW_MIS_DMG          1
#define SW_EXPL_FRAMES      7
#define SW_EXPL_TICKS       4       // frames de juego por frame de la explosion

// ---------------------------------------------------------------------------
// AGUA ANIMADA (29/09): como en el arcade, los dos colores del agua que no son
// el violeta se intercambian cada SW_WATER_CYCLE frames. El agua tiene sus
// propios indices en PAL0 (14 y 15 desde el fondo nuevo del 09/12, ver
// tools/gen_level3_1_bg.py): los azules originales (2 y 4) siguen siendo de
// los caños y las escaleras, que no se tocan. Son 2 palabras de CRAM por
// cambio, por la cola de DMA.
// ---------------------------------------------------------------------------
#define SW_WATER_A         14
#define SW_WATER_B         15
#define SW_WATER_CYCLE      8

static u16 swWaterTick;
static u8  swWaterPhase;

static void swWaterUpdate(void) {
    if (++swWaterTick < SW_WATER_CYCLE) return;
    swWaterTick = 0;
    swWaterPhase ^= 1;
    // Por la cola de DMA (en el VBlank): escribir la CRAM en pleno cuadro
    // deja puntitos en la imagen en un Mega Drive real. static: la cola lee
    // el buffer recien en el VBlank.
    static u16 ca, cb;
    const u16* c = pal_sewer.data;
    ca = swWaterPhase ? c[SW_WATER_B] : c[SW_WATER_A];
    cb = swWaterPhase ? c[SW_WATER_A] : c[SW_WATER_B];
    PAL_setColors(SW_WATER_A, &ca, 1, DMA_QUEUE);
    PAL_setColors(SW_WATER_B, &cb, 1, DMA_QUEUE);
}

static u16 swWater[MAX_PLAYERS];
// (29/09) Con el jefe no salen misiles nuevos (los que ya estan terminan):
// ademas de no meterse en la pelea, la VRAM de sprites no da para las dos
// cosas desde que la camara vertical agrando el cache del fondo.
static bool swBoss;
static struct { Sprite* spr; s16 x, lane, z; s8 dir; bool rising; } swMis[SW_MIS_MAX];
static struct { Sprite* spr; s16 x, lane; u8 frame, tick; } swBoom[SW_MIS_MAX];
// (16/10) Salpicon del misil al salir del agua (sewer_mis_splash, 5 frames de
// 64x64 en PAL3, gen_robot_enemies.py): una pasada en el punto donde emerge.
#define SW_SPLASH_FRAMES    5
#define SW_SPLASH_TICKS     5
static struct { Sprite* spr; s16 x, lane; u8 frame, tick; } swSplash[SW_MIS_MAX];

// ---------------------------------------------------------------------------
// MOUSERS DE LOS HUECOS (13/10)
// ---------------------------------------------------------------------------
// Los huecos rotos de la pared (pintados en el fondo, centro de la boca en
// coordenadas de mundo). Cada SP_MOUSERS abre uno: salta un Mouser cada
// SW_HOLE_GAP frames (con a lo sumo SW_HOLE_ALIVE vivos), cae al piso y
// ataca como los de Baxter (misma IA, baxter.c). Arte: la rata de Baxter en
// la paleta del foot blanco (PAL3 durante el nivel, gen_sewer_mouser.py).
#define SW_HOLES_N       5
#define SW_HOLE_MAX      2      // huecos soltando a la vez
#define SW_HOLE_GAP     60      // frames entre un Mouser y el siguiente (arcade: 0x3C)
#define SW_HOLE_FIRST   44      // del hueco ya abierto al primer Mouser (arcade: 0x10 = 16 cuadros)
#define SW_HOLE_ALIVE    3
static const s16 swHoles[SW_HOLES_N][2] = {
    { 449, 79 },    // bajo, a la derecha del primer caño redondo
    { 531, 45 },    // alto, al lado del parche claro
    { 692, 45 },    // alto, antes del caño de las rejas
    { 861, 71 },    // bajo, despues de las rejas (5 Mousers; 30/11: llega sano y se raja como los demas)
    { 1045, 45 },   // alto, en la sala de Baxter
};
static struct { u8 on, hole, left; u16 t; } swHole[SW_HOLE_MAX];
static u8 swHoleUsed;       // (03/11) bit por hueco ya usado: no vuelve a soltar

// ---------------------------------------------------------------------------
// RATAS DECORATIVAS (18/10)
// ---------------------------------------------------------------------------
// Tres ratitas (sewer_rat, 32x16, PAL0) cruzan la primera parte del nivel por
// la BASE DE LA PARED (la linea de pasto, y = 124 del fondo), detras de todo
// lo que camina: dos entran por la derecha y una por la izquierda. Corren,
// frenan una o dos veces (anim [0]) y siguen hasta salir por el lado
// contrario. Puramente esteticas: no chocan ni se golpean.
// La hoja mira a la IZQUIERDA: corriendo a la derecha se espeja.
#define SW_RAT_N          3
#define SW_RAT_W         32
#define SW_RAT_TOP       85     // borde de arriba del sprite (mundo) = 124 - 15 - 32, +8 (18/10:
                                // mas abajo, sobre la vereda; ver LVL31_WALK_MIN)
#define SW_RAT_SPEED_Q  400     // 1,56 px/f (8.8)
#define SW_RAT_ANIM_T     4     // frames de juego por cuadro de la corrida
#define SW_RAT_MAX_LIFE 1800    // red de seguridad: se suelta igual a los 30 s
enum { RAT_WAIT = 0, RAT_RUN, RAT_STOP, RAT_DONE };
// (27/11) Chillido (little_mouse_sfx): suena cada tanto mientras haya una ratita a la vista. La primera vez
// ~0,5 s despues de aparecer y despues cada 2 a 4 s. CH2 con prioridad 4 (la mas baja): cualquier golpe, voz
// o explosion lo corta, y si CH2 esta ocupado con algo mas fuerte no suena (se reintenta a los 0,5 s).
#define SW_RAT_SQ_FIRST    30
#define SW_RAT_SQ_MIN     120
#define SW_RAT_SQ_RAND    120
#define SW_RAT_SQ_RETRY    30
#define SW_RAT_SQ_PRIO      4
static u16 swRatSq;
// camX: la camara que la hace entrar; dir: -1 entra por la derecha y corre a
// la izquierda, +1 al reves; stops: cuantas veces frena (1 o 2).
static const struct { s16 camX; s8 dir; u8 stops; } swRatDef[SW_RAT_N] = {
    {  40, -1, 1 },
    { 170, +1, 2 },
    { 320, -1, 2 },
};
static struct {
    Sprite* spr; u8 st, stops, frame, tick; s16 x; u8 acc; u16 t, life;
} swRat[SW_RAT_N];

static void swRatRelease(u16 i) {
    if (swRat[i].spr) { SPR_releaseSprite(swRat[i].spr); swRat[i].spr = NULL; }
}

static void swRatsUpdate(s16 camX) {
    bool seen = FALSE;                       // hay una ratita a la vista (para el chillido)
    for (u16 i = 0; i < SW_RAT_N; i++) {
        s8 dir = swRatDef[i].dir;
        if (swRat[i].st == RAT_DONE) continue;
        if (swRat[i].st == RAT_WAIT) {
            if (swBoss || camX < swRatDef[i].camX) continue;
            if (!sprVramFits(sewer_rat.maxNumTile)) continue;
            Sprite* s = SPR_addSprite(&sewer_rat, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!s) continue;
            SPR_setAutoAnimation(s, FALSE);
            SPR_setAnimAndFrame(s, 1, 0);
            SPR_setHFlip(s, dir > 0);
            // Detras de los personajes, delante de los parches de la pared.
            SPR_setDepth(s, SPR_MAX_DEPTH - 1);
            swRat[i].spr = s;
            swRat[i].st = RAT_RUN;
            swRat[i].stops = swRatDef[i].stops;
            swRat[i].x = (dir < 0) ? (s16)(camX + SCREEN_W) : (s16)(camX - SW_RAT_W);
            swRat[i].acc = 0; swRat[i].frame = 0; swRat[i].tick = 0; swRat[i].life = 0;
            swRat[i].t = (u16)(50 + (random() % 50));   // corrida hasta el 1er freno
        }
        if (++swRat[i].life >= SW_RAT_MAX_LIFE) { swRatRelease(i); swRat[i].st = RAT_DONE; continue; }
        if (swRat[i].st == RAT_RUN) {
            u16 q = (u16)(swRat[i].acc + SW_RAT_SPEED_Q);
            swRat[i].acc = (u8)(q & 0xFF);
            swRat[i].x = (s16)(swRat[i].x + dir * (s16)(q >> 8));
            if (++swRat[i].tick >= SW_RAT_ANIM_T) {
                swRat[i].tick = 0;
                if (++swRat[i].frame >= 3) swRat[i].frame = 0;
                SPR_setAnimAndFrame(swRat[i].spr, 1, swRat[i].frame);
            }
            // Solo frena con la rata entera en pantalla.
            s16 sx = (s16)(swRat[i].x - camX);
            bool inView = (bool)(sx >= 8 && sx <= SCREEN_W - SW_RAT_W - 8);
            if (swRat[i].stops && swRat[i].t) swRat[i].t--;
            if (swRat[i].stops && !swRat[i].t && inView) {
                swRat[i].stops--;
                swRat[i].st = RAT_STOP;
                swRat[i].t = (u16)(30 + (random() % 45));   // cuanto se queda quieta
                SPR_setAnimAndFrame(swRat[i].spr, 0, 0);
            }
            // Salio por el lado contrario.
            if ((dir < 0 && sx < -SW_RAT_W) || (dir > 0 && sx > SCREEN_W)) {
                swRatRelease(i); swRat[i].st = RAT_DONE; continue;
            }
        } else if (swRat[i].st == RAT_STOP) {
            if (--swRat[i].t == 0) {
                swRat[i].st = RAT_RUN;
                swRat[i].t = (u16)(40 + (random() % 50));
                swRat[i].frame = 0; swRat[i].tick = 0;
                SPR_setAnimAndFrame(swRat[i].spr, 1, 0);
            }
        }
        SPR_setPosition(swRat[i].spr, (s16)(swRat[i].x - camX), (s16)(SW_RAT_TOP - stageCamY));
        { s16 rx = (s16)(swRat[i].x - camX); if (rx > -SW_RAT_W && rx < SCREEN_W) seen = TRUE; }
    }
    if (!seen) { swRatSq = SW_RAT_SQ_FIRST; return; }     // sin ratas a la vista: la proxima aparece y chilla pronto
    if (swRatSq) { swRatSq--; return; }
    if (XGM2_playPCMEx(little_mouse_sfx, sizeof(little_mouse_sfx), SOUND_PCM_CH2, SW_RAT_SQ_PRIO, TRUE, FALSE))
        swRatSq = (u16)(SW_RAT_SQ_MIN + (random() % SW_RAT_SQ_RAND));
    else
        swRatSq = SW_RAT_SQ_RETRY;
}

// ---------------------------------------------------------------------------
// EL CAIMAN (01/11)
// ---------------------------------------------------------------------------
// El caiman del arcade que quedo SIN usar en el juego original (sewer_gator,
// 128x32, 2 cuadros: [0] boca abierta, [1] boca cerrada; tools/gen_sewer_gator.py
// pal0). Va en PAL0 (la del fondo): ocre/ladrillo sobre el agua violeta. Cruza
// el canal de DERECHA A IZQUIERDA (la hoja mira a la izquierda: no se espeja),
// tres veces a lo largo del nivel, como el tractor del nivel de nieve o el auto
// de la carretera: es un PELIGRO del escenario, no un enemigo; no se lo puede
// golpear ni matar.
//   - Alterna boca cerrada / boca abierta. Con la boca ABIERTA muerde a la
//     tortuga que tiene delante (la cabeza esta en el lado izquierdo del
//     sprite): le saca SW_GATOR_BARS barras y la derriba, una vez por pasada
//     y por tortuga.
//   - Saltando no pega (playerCanBeHit). Solo alcanza a las tortugas del
//     CANAL: su carril es SW_GATOR_LANE (+- SW_GATOR_TOL_Y).
//   - Sale cuando la camara llega a swGatorCam[i] y no hay jefe; si la VRAM
//     no da (2+ jugadores) espera SW_GATOR_WAIT_MAX frames y se saltea esa
//     pasada. Necesita 64 tiles de sprite.
//   - El Y del sprite sale del fondo: la fila 222 del fondo = Y de mundo 190
//     (ver el escalon, mas arriba); el cuerpo cae en 192..210.
// Visibilidad A MANO, como el tractor: la X de los sprites de la VDP es de 9
// bits y uno de 128 px recien creado a la derecha daba la vuelta.
// ---------------------------------------------------------------------------
#define SW_GATOR_N          3
#define SW_GATOR_W        128
#define SW_GATOR_TOP      190       // Y de mundo del borde de arriba del sprite
#define SW_GATOR_LANE     206       // carril (pies) del caiman: profundidad y golpe
#define SW_GATOR_TOL_Y     12
#define SW_GATOR_SPEED_Q  400       // 1,56 px/f (8.8)
#define SW_GATOR_SHUT_T    30       // frames con la boca cerrada
#define SW_GATOR_OPEN_T    18       // frames con la boca abierta (y mordiendo)
#define SW_GATOR_BITE_X0   (-8)     // zona de la mordida, desde el borde izquierdo del sprite
#define SW_GATOR_BITE_X1    44
#define SW_GATOR_BARS        2
#define SW_GATOR_SHOW_AGE    2
#define SW_GATOR_WAIT_MAX  360
static const s16 swGatorCam[SW_GATOR_N] = { 200, 480, 760 };
static struct {
    Sprite* spr; s16 x; u8 acc, hitMask, open; u16 t; bool vis;
} swGator;
static u8  swGatorNext;             // proxima pasada
static u16 swGatorWait;             // frames esperando VRAM

static void swGatorRelease(void) {
    if (swGator.spr) { SPR_releaseSprite(swGator.spr); swGator.spr = NULL; }
}

static void swGatorUpdate(Player** pls, u8 nPl, s16 camX) {
    if (!swGator.spr) {
        if (swGatorNext >= SW_GATOR_N || swBoss || camX < swGatorCam[swGatorNext]) return;
        if (++swGatorWait > SW_GATOR_WAIT_MAX) { swGatorNext++; swGatorWait = 0; return; }
        if (!sprVramFits(sewer_gator.maxNumTile)) return;
        Sprite* s = SPR_addSprite(&sewer_gator, -SW_GATOR_W, -SW_GATOR_W, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        if (!s) return;
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, 0, 1);               // boca cerrada
        SPR_setDepth(s, (s16)-SW_GATOR_LANE);
        SPR_setVisibility(s, HIDDEN);
        swGator.spr = s;
        swGator.x = (s16)(camX + SCREEN_W + 8);
        swGator.acc = 0; swGator.hitMask = 0; swGator.open = FALSE; swGator.t = 0; swGator.vis = FALSE;
        swGatorNext++;
        swGatorWait = 0;
        return;
    }
    u16 q = (u16)(swGator.acc + SW_GATOR_SPEED_Q);
    swGator.acc = (u8)(q & 0xFF);
    swGator.x = (s16)(swGator.x - (s16)(q >> 8));
    swGator.t++;
    s16 sx = (s16)(swGator.x - camX);
    if (sx + SW_GATOR_W < -8) { swGatorRelease(); return; }     // salio por la izquierda

    // Boca: cerrada SHUT_T, abierta OPEN_T, y asi.
    u8 open = (u8)((swGator.t % (SW_GATOR_SHUT_T + SW_GATOR_OPEN_T)) >= SW_GATOR_SHUT_T);
    if (open != swGator.open) {
        swGator.open = open;
        SPR_setFrame(swGator.spr, open ? 0 : 1);
    }
    bool v = (swGator.t >= SW_GATOR_SHOW_AGE) && (sx < SCREEN_W) && (sx + SW_GATOR_W > 0);
    if (v != swGator.vis) {
        swGator.vis = v;
        SPR_setVisibility(swGator.spr, v ? VISIBLE : HIDDEN);
    }
    if (v) SPR_setPosition(swGator.spr, sx, (s16)(SW_GATOR_TOP - stageCamY));

    if (!open) return;
    for (u8 k = 0; k < nPl; k++) {
        if (swGator.hitMask & (1 << k)) continue;
        Player* p = pls[k];
        if (!playerCanBeHit(p)) continue;
        s16 dy = (s16)(getPlayerY(p) - SW_GATOR_LANE);
        if (dy < -SW_GATOR_TOL_Y || dy > SW_GATOR_TOL_Y) continue;
        s16 pcx = getPlayerHurtCX(p);
        if (pcx + PLAYER_BODY_HALF_W < swGator.x + SW_GATOR_BITE_X0 ||
            pcx - PLAYER_BODY_HALF_W > swGator.x + SW_GATOR_BITE_X1) continue;
        XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
        // viene de la derecha (cruza hacia la izquierda): la empuja a la izquierda
        playerHitBarsKnockdown(p, (s16)(pcx + 16), SW_GATOR_BARS);
        swGator.hitMask |= (u8)(1 << k);
    }
}

// ---------------------------------------------------------------------------
// LOS POSTES CON PINCHOS (03/11): la pared de 6 postes del arcade que SUBE Y BAJA
// (sewer_pole, 16x176, PAL3 = la del foot blanco: es la unica con blancos;
// tools/gen_sewer_poles.py). Cuelgan del techo y estan escalonados en diagonal:
// de izquierda a derecha cada punta cae ~10 px mas abajo, asi cubren varios
// carriles. Posicion medida sobre la captura del arcade (el fondo del puerto es el
// mismo): centros X de mundo 746..805, puntas en las filas de fondo 134..185
// (mundo Y = fila - 32), sobre el desague redondo.
//   ARRIBA (esperando) -> CAE (rapido, con gravedad) -> ABAJO (clavados, PARED) -> SUBE (lento)
// "Arriba" NO es fuera de pantalla: sube hasta que la punta del poste mas corto (el de la
// izquierda) toca el borde de arriba de la camara; los otros asoman por debajo.
// Al CAER pegan a las tortugas que estan bajo una punta (golpe duro: playerHitBarsKnockdown,
// SW_POLE_BARS barras y las tira), una vez por caida y por tortuga; al tocar el piso suena
// la explosion del foot soldier (sfxBoom; 27/11, antes la bola de hierro).
// No tocan a los enemigos.
// PARED: mientras estan ABAJO, nadie (tortugas ni soldiers) los atraviesa. Se hace con el
// tope caminable por columna (stage_level.c, clampWalk): cada columna de 8 px bajo un poste
// pasa a tener de tope la Y de la punta de ese poste (+3): no se puede pisar "detras" de la
// punta. Es una escalera igual a la de las puntas; el ultimo poste cierra hasta el borde de
// la vereda (SW_POLE_WALL_LAST), asi no hay hueco por abajo (queda el canal, mas abajo).
// swWalkTop es una copia modificable de lvl31WalkTop (se arma en showScene31).
// VRAM: un solo juego de tiles (44) para los 6: el poste 0 (el de mas a la izquierda, el
// primero que entra en pantalla) tiene los tiles y esta SIEMPRE visible (asi SGDK los sube
// apenas se crea); los otros 5 apuntan a sus tiles (mismo truco que fw_valla, level5_1.c).
// Existen solo mientras la camara los tiene cerca.
// ---------------------------------------------------------------------------
#define SW_POLE_N          6
#define SW_POLE_H        176        // alto del sprite (la punta es la ultima fila)
#define SW_POLE_HALF       8
#define SW_POLE_CAM0     410        // la camara los crea desde aca (x de pantalla del primero = 328)
#define SW_POLE_CAM1     812        // y los suelta pasando esto (el ultimo, centro 805 + 8, ya salio por la izquierda: sus 44 tiles de VRAM quedan libres)
                                    // (04/12) antes 830 y la camara se trababa en 800 con la reja (el ultimo poste) asomando en el borde izquierdo
#define SW_POLE_UP_T     110        // frames arriba, esperando
#define SW_POLE_GRAV_Q     5        // cuartos de px/f^2 de la caida (~14 frames desde arriba)
#define SW_POLE_DOWN_T    70        // frames clavados en el piso
#define SW_POLE_RISE_Q    12        // cuartos de px/frame al subir (3 px/f)
#define SW_POLE_HIT_OFF   40        // toca si la punta esta a menos de esto del piso (mas el salto de la tortuga)
// (30/11) ya no hay ventana: clavados (POLE_DOWN) pegan todo el tiempo que estan abajo
#define SW_POLE_HIT_DX    14        // |dx| centro de la tortuga a eje del poste
#define SW_POLE_HIT_DY    10        // |dy| de carril (pies) a la punta
#define SW_POLE_BARS       3        // barras que saca (golpe duro, derriba)
#define SW_POLE_SFX_PRIO  15
#define SW_POLE_WALL_DY    3        // el tope de la columna: punta + esto
#define SW_POLE_WALL_LAST (LVL31_LEDGE_TOP + 1)   // el ultimo poste cierra toda la vereda
static const s16 swPoleX[SW_POLE_N] = { 746, 757, 769, 780, 791, 805 };   // centro (mundo)
static const s16 swPoleB[SW_POLE_N] = { 102, 112, 122, 131, 141, 153 };   // Y de mundo de la punta
enum { POLE_UP, POLE_FALL, POLE_DOWN, POLE_RISE };
static Sprite* swPole[SW_POLE_N];
static struct { u8 st, hitMask; s16 offq, vq; u16 t; } swPoleS;    // offq: cuanto subio, en cuartos de px
static u8   swWalkTop[LVL31_COLS];          // tope caminable del nivel (copia de lvl31WalkTop + la pared)
static bool swPoleWallOn;

// Cuanto sube (cuartos de px): hasta que la punta del poste mas corto toca el borde de arriba.
static s16 swPoleUpQ(void) {
    s16 u = (s16)(swPoleB[0] - stageCamY);
    return (s16)((u > 0 ? u : 0) << 2);
}

// Pared de los postes: las columnas bajo ellos suben su tope (on) o vuelven al original.
static void swPoleWall(bool on) {
    if (on == swPoleWallOn) return;
    swPoleWallOn = on;
    s16 c0 = (s16)((swPoleX[0] - SW_POLE_HALF) >> 3);
    s16 c1 = (s16)((swPoleX[SW_POLE_N - 1] + SW_POLE_HALF) >> 3);
    for (s16 c = c0; c <= c1 && c < LVL31_COLS; c++) {
        u8 base = lvl31WalkTop[c];
        if (!on) { swWalkTop[c] = base; continue; }
        s16 cx = (s16)((c << 3) + 4);
        u16 m = 0; s16 best = 32000;
        for (u16 k = 0; k < SW_POLE_N; k++) {       // el poste mas cercano a la columna
            s16 d = (s16)(cx - swPoleX[k]); if (d < 0) d = (s16)-d;
            if (d < best) { best = d; m = k; }
        }
        s16 t = (m == SW_POLE_N - 1) ? (s16)SW_POLE_WALL_LAST : (s16)(swPoleB[m] + SW_POLE_WALL_DY);
        swWalkTop[c] = (u8)(t > base ? t : base);
    }
}

static void swPoleRelease(void) {
    swPoleWall(FALSE);
    for (u16 k = SW_POLE_N; k-- > 0; )      // primero los que apuntan, al final el dueño de los tiles
        if (swPole[k]) { SPR_releaseSprite(swPole[k]); swPole[k] = NULL; }
}

static void swPoleUpdate(Player** pls, u8 nPl, s16 camX) {
    if (camX < SW_POLE_CAM0 || camX > SW_POLE_CAM1) {
        if (swPole[0]) { swPoleRelease(); }
        return;
    }
    if (!swPole[0]) {
        if (swBoss || !sprVramFits(sewer_pole.maxNumTile)) return;
        Sprite* s = SPR_addSprite(&sewer_pole, -16, -16, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!s) return;
        SPR_setAutoAnimation(s, FALSE);
        SPR_setVisibility(s, VISIBLE);              // siempre: sube los tiles ya
        // PAL3 = foot blanco (como el salpicon de stage_level.c): sin Baxter en pantalla es suya.
        PAL_setPalette(PAL3, foot_soldier_white_mega.palette->data, DMA_QUEUE);
        swPole[0] = s;
        swPoleS.st = POLE_UP; swPoleS.offq = swPoleUpQ(); swPoleS.vq = 0; swPoleS.t = 0; swPoleS.hitMask = 0;
    }
    u16 idx = swPole[0]->attribut & TILE_INDEX_MASK;
    for (u16 k = 1; k < SW_POLE_N; k++) {
        if (!swPole[k]) {
            swPole[k] = SPR_addSpriteEx(&sewer_pole, -16, -16, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, idx),
                                        SPR_FLAG_AUTO_VISIBILITY);
            if (swPole[k]) SPR_setAutoAnimation(swPole[k], FALSE);
        } else if ((swPole[k]->attribut & TILE_INDEX_MASK) != idx) {
            SPR_setVRAMTileIndex(swPole[k], idx);    // SPR_defragVRAM mudo al dueño
        }
    }

    // --- Ciclo ---
    bool landed = FALSE;
    switch (swPoleS.st) {
    case POLE_UP:
        swPoleS.offq = swPoleUpQ();                  // sigue al borde de arriba de la camara
        if (++swPoleS.t >= SW_POLE_UP_T) { swPoleS.st = POLE_FALL; swPoleS.vq = 0; swPoleS.hitMask = 0; }
        break;
    case POLE_FALL:
        swPoleS.vq = (s16)(swPoleS.vq + SW_POLE_GRAV_Q);
        swPoleS.offq = (s16)(swPoleS.offq - swPoleS.vq);
        if (swPoleS.offq <= 0) { swPoleS.offq = 0; swPoleS.st = POLE_DOWN; swPoleS.t = 0; landed = TRUE; }
        break;
    case POLE_DOWN:
        if (++swPoleS.t >= SW_POLE_DOWN_T) { swPoleS.st = POLE_RISE; swPoleWall(FALSE); }
        break;
    default: {  // POLE_RISE
        s16 up = swPoleUpQ();
        swPoleS.offq = (s16)(swPoleS.offq + SW_POLE_RISE_Q);
        if (swPoleS.offq >= up) { swPoleS.offq = up; swPoleS.st = POLE_UP; swPoleS.t = 0; }
        break;
    }
    }
    if (landed) {
        swPoleWall(TRUE);                            // clavados: pared
        sfxBoom(SW_POLE_SFX_PRIO);                   // (27/11) mismo SFX que explota un soldier
    }

    // --- Posiciones ---
    s16 off = (s16)(swPoleS.offq >> 2);
    for (u16 k = 0; k < SW_POLE_N; k++) {
        if (!swPole[k]) continue;
        SPR_setPosition(swPole[k], (s16)(swPoleX[k] - SW_POLE_HALF - camX),
                        (s16)(swPoleB[k] - SW_POLE_H - off - stageCamY));
        SPR_setDepth(swPole[k], (s16)-swPoleB[k]);
    }

    // --- Golpe: solo mientras caen cerca del piso y un instante despues de clavarse ---
    // (30/11) Arcade: la reja NO se puede tocar sin lastimarse, en ningun momento (cayendo, clavada o
    // subiendo). Toca si la punta esta a la altura del cuerpo de la tortuga (SW_POLE_HIT_OFF + su salto):
    // arriba, esperando, pasa por encima. Sin hitMask: la protege la invulnerabilidad de playerCanBeHit.
    for (u8 i = 0; i < nPl; i++) {
        Player* p = pls[i];
        if (!playerCanBeHit(p)) continue;
        if (off > (s16)(SW_POLE_HIT_OFF + getPlayerJumpZ(p))) continue;
        s16 fy  = getPlayerY(p);
        s16 pcx = getPlayerHurtCX(p);
        for (u16 k = 0; k < SW_POLE_N; k++) {
            s16 dx = (s16)(pcx - swPoleX[k]);  if (dx < 0) dx = (s16)-dx;
            s16 dy = (s16)(fy - swPoleB[k]);   if (dy < 0) dy = (s16)-dy;
            if (dx > SW_POLE_HIT_DX || dy > SW_POLE_HIT_DY) continue;
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH2, 12, TRUE, FALSE);
            playerHitBarsKnockdown(p, swPoleX[k], SW_POLE_BARS);
            swPoleS.hitMask |= (u8)(1 << i);
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// LA PIZZA despues de los postes (03/11): una caja tirada en el piso (sewer_pizza, 4 cuadros
// de 40x48: cerrada, abriendo, abierta, con "ENERGY"; PAL3, tools/gen_sewer_pizza.py). Mismo
// molde que la del 5-1 (level5_1.c): el globo "Pizza time!" (pizza_time_bubble, PAL1) y su voz
// salen cuando la camara deja la caja a ~240 px del borde izquierdo; la tortuga que la toca
// recupera toda la vida y suena get_pizza_sfx. Queda justo pasando el ultimo poste (x 813).
// ---------------------------------------------------------------------------
#define SW_PZ_X          836        // borde izquierdo de la celda (mundo)
#define SW_PZ_FEET       140        // pies (carril) de la caja
#define SW_PZ_FEET_DY     46
#define SW_PZ_BOX_X0       4
#define SW_PZ_BOX_X1      35
#define SW_PZ_PICK_DX     14
#define SW_PZ_PICK_DY     14
#define SW_PZ_OPEN_T       8
#define SW_PZ_SHOW_T      68
// (27/11) 264 y no 240: la oleada que traba la camara en x=576 dejaba la camara en 576 < 596 y el globo
// (con su voz) no salia hasta despejarla; con 264 el globo (sx-56 .. sx+8) entra entero en los 320 px.
// (20/12) 264 -> 312: voz y globo apenas la caja entra en camara (el globo, sx-56..sx+8, ya entra entero con sx = 312).
#define SW_PZ_BUB_CAM   (SW_PZ_X - 312)
#define SW_PZ_RESERVE_T   90        // cuadros que se aparta VRAM para el globo antes de resignarse
#define SW_PZ_BUB_DX    (-56)
#define SW_PZ_BUB_DY    (-10)
#define SW_PZ_BUB_T       64
enum { SWPZ_WAIT = 0, SWPZ_OPEN, SWPZ_DONE };
static u8 swPzSt; static u16 swPzT; static Sprite* swPzSpr;
static u8 swPzBubSt; static u16 swPzBubT; static Sprite* swPzBub;
static u8 swPzVo; static u16 swPzWantT;   // (27/11) la voz ya sono / cuadros esperando VRAM para el globo

static void swPizzaRelease(void) {
    if (swPzSpr) SPR_releaseSprite(swPzSpr);
    if (swPzBub) SPR_releaseSprite(swPzBub);
    swPzSpr = swPzBub = NULL;
    sprVramReserve = 0;
}

static void swPizzaUpdate(Player** pls, u8 nPl, s16 camX) {
    if (swPzSt == SWPZ_DONE) return;
    s16 sx = (s16)(SW_PZ_X - camX);
    bool near = (bool)(sx > -48 && sx < SCREEN_W + 8);
    if (!near) {
        if (swPzSpr) { SPR_releaseSprite(swPzSpr); swPzSpr = NULL; }
        sprVramReserve = 0;
        if (swPzSt == SWPZ_OPEN) { swPizzaRelease(); swPzSt = SWPZ_DONE; }
        return;
    }
    if (!swPzSpr) {
        if (!sprVramFits(pizza_box.maxNumTile)) return;
        swPzSpr = SPR_addSprite(&pizza_box, -128, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        if (!swPzSpr) return;
        SPR_setAutoAnimation(swPzSpr, FALSE);
    }
    if (swPzSt == SWPZ_WAIT) {
        if (swPzBubSt == 0 && camX >= SW_PZ_BUB_CAM) {
            // (27/11) La voz ya no depende del globo: antes iba dentro del "si hay VRAM" y en el sewer
            // (VRAM justa) no sonaba ni salia nada. Se reintenta hasta que arranque de verdad.
            if (!swPzVo) { bossVoPizzaTime(); if (bossVoPizzaBusy()) swPzVo = 1; }
            // El globo pide su lugar sin la reserva propia; si no entra, se aparta VRAM (los spawns esperan)
            // durante SW_PZ_RESERVE_T cuadros y despues se sigue intentando sin trabar a nadie.
            u16 rsv = sprVramReserve; sprVramReserve = 0;
            bool fits = sprVramFits(LRES(pizza_time_bubble)->maxNumTile);
            sprVramReserve = rsv;
            if (fits) {
                swPzBub = SPR_addSprite(LRES(pizza_time_bubble), -128, -128, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
                if (swPzBub) { SPR_setDepth(swPzBub, SPR_MIN_DEPTH); swPzBubSt = 1; swPzBubT = 0; }
            }
            if (swPzBubSt == 0 && swPzWantT < SW_PZ_RESERVE_T) { swPzWantT++; sprVramReserve = LRES(pizza_time_bubble)->maxNumTile; }
            else sprVramReserve = 0;
        }
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || p->state == STATE_KO) continue;
            if (!cpuAllyMayEat(p)) continue;   // (03/12) co-op CPU: solo con la barra baja
            s16 fx = (s16)(p->x + PLAYER_SPRITE_W / 2);
            if (fx < SW_PZ_X + SW_PZ_BOX_X0 - SW_PZ_PICK_DX || fx > SW_PZ_X + SW_PZ_BOX_X1 + SW_PZ_PICK_DX) continue;
            s16 dy = (s16)(p->y - SW_PZ_FEET); if (dy < 0) dy = (s16)-dy;
            if (dy > SW_PZ_PICK_DY) continue;
            p->health = PLAYER_MAX_HEALTH;
            XGM2_playPCMEx(get_pizza_sfx, sizeof(get_pizza_sfx), SOUND_PCM_CH3, 15, TRUE, FALSE);
            swPzSt = SWPZ_OPEN; swPzT = 0;
            sprVramReserve = 0;
            break;
        }
    } else if (++swPzT >= 2 * SW_PZ_OPEN_T + SW_PZ_SHOW_T) {
        swPizzaRelease();
        swPzSt = SWPZ_DONE;
        return;
    }
    if (swPzBubSt == 1) {
        if (++swPzBubT >= SW_PZ_BUB_T) { SPR_releaseSprite(swPzBub); swPzBub = NULL; swPzBubSt = 2; }
        else SPR_setPosition(swPzBub, (s16)(sx + SW_PZ_BUB_DX),
                             (s16)(SW_PZ_FEET - SW_PZ_FEET_DY + SW_PZ_BUB_DY - stageCamY));
    }
    s16 f = (swPzSt == SWPZ_OPEN) ? ((swPzT < SW_PZ_OPEN_T) ? 1 : (swPzT < 2 * SW_PZ_OPEN_T) ? 2 : 3) : 0;
    SPR_setAnimAndFrame(swPzSpr, 0, f);
    SPR_setPosition(swPzSpr, sx, (s16)(SW_PZ_FEET - SW_PZ_FEET_DY - stageCamY));
    SPR_setDepth(swPzSpr, (s16)-SW_PZ_FEET);
}

// ---------------------------------------------------------------------------
// LA PARED SE RAJA (13/10): como en el arcade, los huecos con Mousers estan
// SANOS hasta que llegan. El fondo ya los trae rotos, asi que se tapan con un
// sprite de pared (PAL0, prioridad baja: los caños del primer plano quedan
// adelante) que al abrirse pasa por dos rajaduras y se suelta
// (tools/gen_sewer_holes.py: sewer_hole_N, 3 frames). El sprite existe solo
// mientras el hueco esta en pantalla (30 tiles cada uno).
// ---------------------------------------------------------------------------
#define SW_CRACK_T       6      // frames por paso de la rajadura
#define SW_PATCH_N       5
enum { PATCH_CLOSED = 0, PATCH_CRACKING, PATCH_OPEN };
static const struct { s16 x, y, w; u8 hole; const SpriteDefinition* def; } swPatchDef[SW_PATCH_N] = {
    {  424,  58, 48, 0, &sewer_hole_0 },   // y de mundo = y del fondo - 32
    {  508,  29, 48, 1, &sewer_hole_1 },
    {  669,  29, 48, 2, &sewer_hole_2 },
    { 1022,  29, 48, 4, &sewer_hole_3 },
    {  848,  56, 48, 3, &sewer_hole_4 },   // (30/11) el hueco bajo de despues de las rejas: tambien llega sano
};
static struct { u8 st, frame, tick; Sprite* spr; } swPatch[SW_PATCH_N];

static s8 swPatchOf(u8 hole) {
    for (u16 k = 0; k < SW_PATCH_N; k++) if (swPatchDef[k].hole == hole) return (s8)k;
    return -1;
}

static bool swHoleIsOpen(u8 hole) {
    s8 k = swPatchOf(hole);
    return (k < 0) || swPatch[(u8)k].st == PATCH_OPEN;
}

static void swPatchesUpdate(s16 camX) {
    for (u16 k = 0; k < SW_PATCH_N; k++) {
        if (swPatch[k].st == PATCH_OPEN) continue;
        if (swPatch[k].st == PATCH_CRACKING && ++swPatch[k].tick >= SW_CRACK_T) {
            swPatch[k].tick = 0;
            if (++swPatch[k].frame >= 3) {
                swPatch[k].st = PATCH_OPEN;
                if (swPatch[k].spr) { SPR_releaseSprite(swPatch[k].spr); swPatch[k].spr = NULL; }
                continue;
            }
            if (swPatch[k].spr) SPR_setFrame(swPatch[k].spr, swPatch[k].frame);
        }
        s16 sx = (s16)(swPatchDef[k].x - camX);
        bool inView = (bool)(sx < SCREEN_W && sx + swPatchDef[k].w > 0);
        if (!inView) {
            if (swPatch[k].spr) { SPR_releaseSprite(swPatch[k].spr); swPatch[k].spr = NULL; }
            continue;
        }
        if (!swPatch[k].spr) {
            if (!sprVramFits(swPatchDef[k].def->maxNumTile)) continue;
            swPatch[k].spr = SPR_addSprite(swPatchDef[k].def, -64, -64,
                                           TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!swPatch[k].spr) continue;
            SPR_setAutoAnimation(swPatch[k].spr, FALSE);
            SPR_setFrame(swPatch[k].spr, swPatch[k].frame);
            SPR_setDepth(swPatch[k].spr, SPR_MAX_DEPTH);   // detras de todos
        }
        SPR_setPosition(swPatch[k].spr, sx, (s16)(swPatchDef[k].y - stageCamY));
    }
}

static bool swHoleStart(u8 hole, u8 count) {
    if (hole >= SW_HOLES_N || !count) return TRUE;
    if (swHoleUsed & (u8)(1 << hole)) return TRUE;     // (03/11) una sola vez
    for (u16 i = 0; i < SW_HOLE_MAX; i++) {
        if (swHole[i].on) continue;
        swHoleUsed |= (u8)(1 << hole);
        swHole[i].on = 1; swHole[i].hole = hole; swHole[i].left = count;
        swHole[i].t = SW_HOLE_GAP - SW_HOLE_FIRST;
        s8 k = swPatchOf(hole);             // se raja (si estaba sano)
        if (k >= 0 && swPatch[(u8)k].st == PATCH_CLOSED) {
            swPatch[(u8)k].st = PATCH_CRACKING; swPatch[(u8)k].tick = 0;
            // (27/11) Los "tic tic tic" de la pared que se raja (provisorio, sintetico); antes sfxBoom(10).
            if (!XGM2_playPCMEx(wall_crack_sfx, sizeof(wall_crack_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE))
                XGM2_playPCMEx(wall_crack_sfx, sizeof(wall_crack_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
        }
        return TRUE;
    }
    return FALSE;                           // se reintenta
}

static void swHolesUpdate(void) {
    for (u16 i = 0; i < SW_HOLE_MAX; i++) {
        if (!swHole[i].on) continue;
        if (!swHoleIsOpen(swHole[i].hole)) continue;   // todavia se esta rajando
        if (++swHole[i].t < SW_HOLE_GAP) continue;
        if (baxterRatAliveCount() >= SW_HOLE_ALIVE) continue;
        s16 hx = swHoles[swHole[i].hole][0], hy = swHoles[swHole[i].hole][1];
        // Cae a una lane de la vereda, cerca de la pared.
        s16 top = stageWalkTopAt(hx);
        if (top < LVL31_WALK_MIN) top = LVL31_WALK_MIN;
        s16 land = (s16)(top + 4 + (s16)(random() % 24));
        if (land > LVL31_LEDGE_TOP) land = LVL31_LEDGE_TOP;
        s16 x = (s16)(hx - 8 + (s16)(random() % 16));
        // Los pies arrancan en la boca del hueco (+10: la rata mide 40).
        if (!baxterRatSpawnAt(&sewer_mouser, &sewer_mouser_boom, x, land, (s16)(land - (hy + 10)), TRUE))
            continue;                       // sin lugar/VRAM: el frame siguiente
        swHole[i].t = 0;
        if (--swHole[i].left == 0) swHole[i].on = 0;
    }
}

static bool swSpecial(u8 type, s8 side, s16 x, s16 camX) {
    (void)camX;
    if (type == SP_MOUSERS) return swHoleStart((u8)x, (u8)side);
    return TRUE;
}

static u16 swSpecialAlive(void) {
    u16 n = 0;
    for (u16 i = 0; i < SW_HOLE_MAX; i++) if (swHole[i].on) n++;
    if (!swBoss) n = (u16)(n + baxterRatAliveCount());
    return n;
}

static void swInit(void) {
    swBoss       = FALSE;
    swWaterTick  = 0;
    swWaterPhase = 0;
    for (u16 i = 0; i < MAX_PLAYERS; i++) swWater[i] = 0;
    for (u16 i = 0; i < SW_MIS_MAX; i++) { swMis[i].spr = NULL; swBoom[i].spr = NULL; swSplash[i].spr = NULL; }
    for (u16 i = 0; i < SW_HOLE_MAX; i++) swHole[i].on = 0;
    swHoleUsed = 0;
    for (u16 k = 0; k < SW_PATCH_N; k++) {
        swPatch[k].st = PATCH_CLOSED; swPatch[k].frame = 0; swPatch[k].tick = 0; swPatch[k].spr = NULL;
    }
    for (u16 i = 0; i < SW_RAT_N; i++) { swRat[i].spr = NULL; swRat[i].st = RAT_WAIT; }
    swRatSq = SW_RAT_SQ_FIRST;
    swGator.spr = NULL; swGatorNext = 0; swGatorWait = 0;      // (01/11) caiman
    for (u16 k = 0; k < SW_POLE_N; k++) swPole[k] = NULL;      // (03/11) postes
    swPoleS.st = POLE_UP; swPoleS.offq = 0; swPoleS.vq = 0; swPoleS.t = 0; swPoleS.hitMask = 0;
    swPoleWallOn = FALSE;
    swPzSt = SWPZ_WAIT; swPzT = 0; swPzSpr = NULL; swPzBubSt = 0; swPzBubT = 0; swPzBub = NULL;   // la pizza
    swPzVo = 0; swPzWantT = 0; sprVramReserve = 0;
}

static void swRelease(void) {
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (swMis[i].spr)  { SPR_releaseSprite(swMis[i].spr);  swMis[i].spr  = NULL; }
        if (swBoom[i].spr) { SPR_releaseSprite(swBoom[i].spr); swBoom[i].spr = NULL; }
        if (swSplash[i].spr) { SPR_releaseSprite(swSplash[i].spr); swSplash[i].spr = NULL; }
    }
    baxterRatReleaseAll();
    for (u16 i = 0; i < SW_RAT_N; i++) swRatRelease(i);
    swGatorRelease();
    swPoleRelease();
    swPizzaRelease();
    for (u16 k = 0; k < SW_PATCH_N; k++)
        if (swPatch[k].spr) { SPR_releaseSprite(swPatch[k].spr); swPatch[k].spr = NULL; }
}

static void swFire(const Player* p, s16 camX) {
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (swMis[i].spr) continue;
        s16 px = (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2);
        // Emerge del lado mas LEJANO a la tortuga y va hacia ella.
        s8  dir = (px - camX < SCREEN_W / 2) ? -1 : 1;
        s16 x   = (dir < 0) ? (s16)(camX + SCREEN_W - SW_MIS_EDGE)
                            : (s16)(camX + SW_MIS_EDGE);
        // (16/10) Arte nuevo en la paleta del foot blanco: PAL3 (con Baxter, que
        // carga la suya en PAL3, no salen misiles: ver swBoss en swUpdate).
        Sprite* s = SPR_addSprite(&sewer_missil, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (!s) return;                     // sin VRAM: este no sale
        SPR_setAnimationLoop(s, TRUE);
        SPR_setHFlip(s, dir < 0);           // el arte mira a la derecha
        swMis[i].spr  = s;
        swMis[i].x    = x;
        swMis[i].lane = getPlayerY(p);
        swMis[i].dir  = dir;
        swMis[i].z    = SW_MIS_Z0;
        swMis[i].rising = TRUE;
        // (27/11) Al salir del agua suena lo mismo que cuando salen los foot soldiers.
        if (!XGM2_playPCMEx(hydrant_water_sfx, sizeof(hydrant_water_sfx), SOUND_PCM_CH2, 10, TRUE, FALSE))
            XGM2_playPCMEx(hydrant_water_sfx, sizeof(hydrant_water_sfx), SOUND_PCM_CH3, 10, TRUE, FALSE);
        SPR_setPosition(s, (s16)(x - camX - 32), (s16)(swMis[i].lane - SW_MIS_Z0 - 16 - stageCamY));
        // El salpicon donde sale (si no hay VRAM, sale sin salpicon).
        if (!swSplash[i].spr) {
            Sprite* w = SPR_addSprite(&sewer_mis_splash, -64, -64, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
            if (w) {
                SPR_setAutoAnimation(w, FALSE);
                SPR_setAnimAndFrame(w, 0, 0);
                swSplash[i].spr   = w;
                swSplash[i].x     = x;
                swSplash[i].lane  = swMis[i].lane;
                swSplash[i].frame = 0;
                swSplash[i].tick  = 0;
            }
        }
        return;
    }
}

static void swBoomAt(s16 x, s16 lane, s8 dir) {
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (swBoom[i].spr) continue;
        Sprite* s = SPR_addSprite(&sewer_explosao, -32, -32, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        if (!s) return;
        SPR_setAutoAnimation(s, FALSE);
        SPR_setAnimAndFrame(s, 0, 0);
        SPR_setHFlip(s, dir > 0);           // el arte impacta de derecha a izquierda
        swBoom[i].spr   = s;
        swBoom[i].x     = x;
        swBoom[i].lane  = lane;
        swBoom[i].frame = 0;
        swBoom[i].tick  = 0;
        sfxBoom(13);
        return;
    }
}

static void swUpdate(Player** pls, u8 nPl, s16 camX) {
    const u16 period = (u16)((IS_PAL_SYSTEM ? 50 : 60) * SW_WATER_SECS);

    swWaterUpdate();
    swPatchesUpdate(camX);
    swRatsUpdate(camX);         // (18/10) decorativas
    swGatorUpdate(pls, nPl, camX);   // (01/11) el caiman del canal
    swPoleUpdate(pls, nPl, camX);    // (03/11) la pared de postes
    swPizzaUpdate(pls, nPl, camX);   // (03/11) y la pizza de despues

    // (13/10) Mousers de los huecos (con Baxter los mueve bossUpdate31).
    if (!swBoss) {
        baxterRatSetArena(camX, (s16)(camX + SCREEN_W), LVL31_WALK_MIN, 216);   // como con Baxter
        baxterRatSetLedge(LVL31_LEDGE_TOP, LVL31_LEDGE_BOT);                      // (16/12) los Mousers saltan el escalon
        swHolesUpdate();
        baxterRatUpdateAll(pls, nPl, camX, stageWalkTopAt);
        baxterRatPlayerHits(pls, nPl);
    }

    // Cuenta del agua por tortuga.
    for (u8 k = 0; k < nPl; k++) {
        const Player* p = pls[k];
        if (isPlayerGameOver(p) || !p->sprite) { swWater[k] = 0; continue; }
        s16 y = getPlayerY(p);
        if (y >= LVL31_LEDGE_BOT && !swBoss) {
            if (++swWater[k] >= period) { swWater[k] = 0; swFire(p, camX); }
        } else if (y <= LVL31_LEDGE_TOP) {
            swWater[k] = 0;                 // arriba de la vereda: se corta
        }
    }

    // Misiles.
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (!swMis[i].spr) continue;
        if (swMis[i].rising) {                      // saliendo del agua
            swMis[i].z += SW_MIS_RISE;
            if (swMis[i].z >= SW_MIS_Z) { swMis[i].z = SW_MIS_Z; swMis[i].rising = FALSE; }
            SPR_setPosition(swMis[i].spr, (s16)(swMis[i].x - camX - 32),
                            (s16)(swMis[i].lane - swMis[i].z - 16 - stageCamY));
            SPR_setDepth(swMis[i].spr, (s16)(-(swMis[i].lane) - 1));
            continue;
        }
        swMis[i].x += swMis[i].dir * SW_MIS_SPEED;
        if (swMis[i].x < camX - 48 || swMis[i].x > camX + SCREEN_W + 48) {
            SPR_releaseSprite(swMis[i].spr);
            swMis[i].spr = NULL;
            continue;
        }
        // (30/11) Arcade: al misil se lo destruye a golpes (+1 punto, explota).
        bool shot = FALSE;
        for (u8 k = 0; k < nPl && !shot; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p) || !p->sprite) continue;
            s16 dl = (s16)(getPlayerY(p) - swMis[i].lane);
            if (dl < 0) dl = (s16)-dl;
            if (dl > SW_MIS_TOL_Y) continue;
            s16 my = (s16)(swMis[i].lane - swMis[i].z);
            if (!playerAttackHitsFlying(p, swMis[i].x, (s16)(my - 8), (s16)(my + 8), SW_MIS_HALF_X)) continue;
            addPlayerScore(p, 1);
            shot = TRUE;
        }
        if (shot) {
            swBoomAt(swMis[i].x, swMis[i].lane, swMis[i].dir);
            SPR_releaseSprite(swMis[i].spr);
            swMis[i].spr = NULL;
            continue;
        }
        bool hit = FALSE;
        for (u8 k = 0; k < nPl && !hit; k++) {
            Player* p = pls[k];
            if (!playerCanBeHitAir(p)) continue;
            if (getPlayerJumpZ(p) > SW_MIS_CLEAR) continue;         // lo salto
            s16 px = (s16)(getPlayerWorldX(p) + PLAYER_SPRITE_W / 2);
            s16 dx = (s16)(px - swMis[i].x), dy = (s16)(getPlayerY(p) - swMis[i].lane);
            if (dx < 0) dx = (s16)-dx;
            if (dy < 0) dy = (s16)-dy;
            if (dx >= SW_MIS_HALF_X || dy >= SW_MIS_TOL_Y) continue;
            XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
            playerHitProjectile(p, swMis[i].x, SW_MIS_DMG);
            hit = TRUE;
        }
        if (hit) {
            swBoomAt(swMis[i].x, swMis[i].lane, swMis[i].dir);
            SPR_releaseSprite(swMis[i].spr);
            swMis[i].spr = NULL;
            continue;
        }
        SPR_setPosition(swMis[i].spr, (s16)(swMis[i].x - camX - 32),
                        (s16)(swMis[i].lane - swMis[i].z - 16 - stageCamY));
        SPR_setDepth(swMis[i].spr, (s16)(-(swMis[i].lane) - 1));
    }

    // Salpicones: una pasada de los 5 frames y se sueltan.
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (!swSplash[i].spr) continue;
        if (++swSplash[i].tick >= SW_SPLASH_TICKS) {
            swSplash[i].tick = 0;
            if (++swSplash[i].frame >= SW_SPLASH_FRAMES) {
                SPR_releaseSprite(swSplash[i].spr);
                swSplash[i].spr = NULL;
                continue;
            }
            SPR_setFrame(swSplash[i].spr, swSplash[i].frame);
        }
        // El centro del agua del arte esta en la fila 59 de la celda de 64.
        SPR_setPosition(swSplash[i].spr, (s16)(swSplash[i].x - camX - 32),
                        (s16)(swSplash[i].lane - 59 - stageCamY));
        SPR_setDepth(swSplash[i].spr, (s16)(-(swSplash[i].lane)));
    }

    // Explosiones: una pasada de los 7 frames y se sueltan.
    for (u16 i = 0; i < SW_MIS_MAX; i++) {
        if (!swBoom[i].spr) continue;
        if (++swBoom[i].tick >= SW_EXPL_TICKS) {
            swBoom[i].tick = 0;
            if (++swBoom[i].frame >= SW_EXPL_FRAMES) {
                SPR_releaseSprite(swBoom[i].spr);
                swBoom[i].spr = NULL;
                continue;
            }
            SPR_setFrame(swBoom[i].spr, swBoom[i].frame);
        }
        SPR_setPosition(swBoom[i].spr, (s16)(swBoom[i].x - camX - 16),
                        (s16)(swBoom[i].lane - SW_MIS_Z - 16 - stageCamY));
        SPR_setDepth(swBoom[i].spr, (s16)(-(swBoom[i].lane) - 2));
    }
}

// ---------------------------------------------------------------------------
// Ganchos del jefe: Baxter y sus ratas
// ---------------------------------------------------------------------------
static Baxter baxter;

// (27/10) "Yippee-I-Ay!": voice over + globo cuando aparece Baxter. El globo
// (tools/gen_yippee.py, PAL1 como los demas) acompana a la nave mientras dura
// la voz y se suelta cuando termina.
static Sprite* yipSay;

static void yipRelease(void) {
    if (yipSay) { SPR_releaseSprite(yipSay); yipSay = NULL; }
}

static void yipUpdate(s16 camX) {
    if (!yipSay) return;
    if (!bossVoActive() || baxter.state == BAXTER_DEAD || baxter.state == BAXTER_GONE) {
        yipRelease();
        return;
    }
    // Encima de la nave; si entra por fuera de pantalla queda pegado al borde.
    s16 bx = (s16)(baxter.x - camX - 32);
    s16 by = (s16)(baxter.y - stageCamY - 32);
    if (bx < 4) bx = 4;
    if (bx > 320 - 64 - 4) bx = (s16)(320 - 64 - 4);
    if (by < 4) by = 4;
    SPR_setPosition(yipSay, bx, by);
}

// ---------------------------------------------------------------------------
// FINAL: LAS RATAS DEL CANAL Y EL REY RATA (03/12)
// ---------------------------------------------------------------------------
// Cuando las ultimas tortugas saltaron fuera de pantalla, por el AGUA del fondo (la franja violeta
// de abajo) empiezan a cruzar de derecha a izquierda muchas ratas -las mismas sewer_rat de la
// primera parte-, por 4 carriles superpuestos, a distintas velocidades. Al rato entra por la
// derecha el REY RATA (sewer_ratking, 80x96 con el arte de 74x90, PAL3), avanza despacio y se queda en el lado derecho
// subiendo y bajando unos pixeles, como si flotara en el agua. Despues se corta la escena como
// siempre (XT_HOLD). Puramente estetico: nada choca ni se golpea.
//   - La camara vertical se fuerza a 0 (stageCamYForce): sin eso, si una tortuga termino arriba
//     en la vereda la camara queda subida y el agua se sale de la pantalla.
//   - Pool de XR_RAT_N sprites que se reciclan (cada uno gasta VRAM y los 320 px por linea del VDP
//     alcanzan para ~8 ratas de 32 px). El Rey Rata se pide primero (es el grande); si no entra
//     en VRAM la escena sigue solo con las ratas.
#define XR_RAT_N        8
#define XR_LANES        4
#define XR_RATS_T     300      // cuadros en los que siguen saliendo ratas nuevas (sin rey; con rey, hasta el final)
#define XR_KING_AT    240      // cuadro en que entra el Rey Rata (todavia pasan ratas)
#define XR_KING_W      80      // lienzo (el arte son 74 px + 6 vacios a la derecha)
#define XR_KING_H      96
#define XR_KING_BOT   227      // borde de abajo del sprite (mundo): 3 px por debajo de la pantalla, asi el
                               // vaiven (hasta -3) nunca deja un hueco bajo el
#define XR_KING_STOP    6      // queda a esta distancia del borde derecho (+6 vacios: el arte a ~12 px)
#define XR_KING_HOLD  180      // cuadros que se queda quieto (flotando) antes de cortar
#define XR_SPAWN_MIN    8
#define XR_SPAWN_RAND   9
#define XR_SPD_MIN    640      // 2,5 px/f (8.8)
#define XR_SPD_RAND   256      // hasta 3,5 px/f
#define XR_ANIM_T       3
// Chillidos del final (04/12): cada vez mas seguidos hasta quedar CONSTANTES. El intervalo (cuadros entre
// disparos) baja linealmente de XR_SQ_START en xrT=0 a XR_SQ_END en xrT=XR_SQ_CONST_T y de ahi queda fijo
// (el chillido dura ~9 cuadros: a 10 se encadenan uno tras otro). Suena hasta el corte, haya ratas o no.
#define XR_SQ_START    80
#define XR_SQ_END      10
#define XR_SQ_CONST_T 380      // cuadro desde el que es constante (la escena corta ~500: ~2 s de sonido continuo)
#define XR_SQ_JIT       3      // +/- de azar mientras acelera
// Y de mundo del borde de abajo de la rata en cada carril (la pantalla llega a 223 con la camara en 0;
// el agua empieza en la fila 214).
static const s16 xrLaneBot[XR_LANES] = { 212, 216, 220, 224 };
// Vaiven del rey (px, solo hacia arriba), un paso cada 2 cuadros.
static const s8 xrBob[16] = { 0, -1, -1, -2, -2, -3, -3, -3, -3, -2, -2, -1, -1, 0, 0, 0 };
static struct { Sprite* spr; u8 on, lane, frame, tick, acc; s16 x; u16 spd; } xrRat[XR_RAT_N];
static Sprite* xrKing;
static u8  xrKingSt;           // 0 afuera, 1 entrando, 2 quieto
static s16 xrKingX;
static u16 xrT, xrSpawnT, xrSq, xrArriveT;

static void xrRelease(void) {
    for (u16 i = 0; i < XR_RAT_N; i++) {
        if (xrRat[i].spr) { SPR_releaseSprite(xrRat[i].spr); xrRat[i].spr = NULL; }
        xrRat[i].on = 0;
    }
    if (xrKing) { SPR_releaseSprite(xrKing); xrKing = NULL; }
    xrKingSt = 0;
}

static void xrBegin(void) {
    xrT = 0; xrSpawnT = 0; xrSq = 0; xrKingSt = 0; xrArriveT = 0;
    stageCamYForce = 0;
    if (!xrKing && sprVramFits(sewer_ratking.maxNumTile)) {
        PAL_setPalette(PAL3, sewer_ratking.palette->data, DMA);     // Baxter ya no esta: PAL3 es libre
        xrKing = SPR_addSprite(&sewer_ratking, SCREEN_W, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
        if (xrKing) SPR_setDepth(xrKing, -(XR_KING_BOT + 4));      // delante de las ratas
    }
}

// TRUE cuando termino la escena (el rey se quedo flotando XR_KING_HOLD cuadros).
static bool xrUpdate(s16 camX) {
    xrT++;
    // Ratas nuevas.
    if (xrSpawnT) xrSpawnT--;
    if (!xrSpawnT && (xrKing || xrT < XR_RATS_T)) {   // (04/12) con el rey siguen saliendo hasta que corta la escena
        for (u16 i = 0; i < XR_RAT_N; i++) {
            if (xrRat[i].on) continue;
            if (!xrRat[i].spr) {
                if (!sprVramFits(sewer_rat.maxNumTile)) break;
                xrRat[i].spr = SPR_addSprite(&sewer_rat, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                if (!xrRat[i].spr) break;
                SPR_setAutoAnimation(xrRat[i].spr, FALSE);
            }
            u8 lane = (u8)(random() % XR_LANES);
            xrRat[i].on = 1;
            xrRat[i].lane = lane;
            xrRat[i].x = (s16)(camX + SCREEN_W + (random() & 15));
            xrRat[i].spd = (u16)(XR_SPD_MIN + (random() % XR_SPD_RAND));
            xrRat[i].acc = 0;
            xrRat[i].frame = (u8)(random() % 3);
            xrRat[i].tick = 0;
            SPR_setDepth(xrRat[i].spr, -xrLaneBot[lane]);          // el carril de abajo tapa al de arriba
            SPR_setAnimAndFrame(xrRat[i].spr, 1, xrRat[i].frame);
            SPR_setVisibility(xrRat[i].spr, VISIBLE);
            break;
        }
        xrSpawnT = (u16)(XR_SPAWN_MIN + (random() % XR_SPAWN_RAND));
    }
    // Ratas en camino (la hoja mira a la izquierda: no se espeja).
    bool anyRat = FALSE;
    for (u16 i = 0; i < XR_RAT_N; i++) {
        if (!xrRat[i].on) continue;
        u16 q = (u16)(xrRat[i].acc + xrRat[i].spd);
        xrRat[i].acc = (u8)(q & 0xFF);
        xrRat[i].x = (s16)(xrRat[i].x - (s16)(q >> 8));
        if (++xrRat[i].tick >= XR_ANIM_T) {
            xrRat[i].tick = 0;
            if (++xrRat[i].frame >= 3) xrRat[i].frame = 0;
            SPR_setAnimAndFrame(xrRat[i].spr, 1, xrRat[i].frame);
        }
        s16 sx = (s16)(xrRat[i].x - camX);
        if (sx < -SW_RAT_W) {
            xrRat[i].on = 0;
            SPR_setVisibility(xrRat[i].spr, HIDDEN);
            continue;
        }
        SPR_setPosition(xrRat[i].spr, sx, (s16)(xrLaneBot[xrRat[i].lane] - 16 - stageCamY));
        anyRat = TRUE;
    }
    // Chillidos: el intervalo se acorta con el tiempo hasta quedar constante (ver XR_SQ_*).
    if (xrSq) xrSq--;
    else if (XGM2_playPCMEx(little_mouse_sfx, sizeof(little_mouse_sfx), SOUND_PCM_CH2, SW_RAT_SQ_PRIO, TRUE, FALSE)) {
        u16 t = (xrT < XR_SQ_CONST_T) ? xrT : XR_SQ_CONST_T;
        u16 iv = (u16)(XR_SQ_START - (u16)(((u32)(XR_SQ_START - XR_SQ_END) * t) / XR_SQ_CONST_T));
        if (xrT < XR_SQ_CONST_T) {
            iv = (u16)(iv + (random() % (2 * XR_SQ_JIT + 1)));
            iv = (iv > XR_SQ_JIT) ? (u16)(iv - XR_SQ_JIT) : 1;
            if (iv < XR_SQ_END) iv = XR_SQ_END;
        }
        xrSq = iv;
    } else
        xrSq = 2;                                                   // canal ocupado: reintenta enseguida
    // El Rey Rata: entra a 1 px/f y se queda flotando.
    if (xrKing) {
        if (xrKingSt == 0 && xrT >= XR_KING_AT) { xrKingSt = 1; xrKingX = (s16)(camX + SCREEN_W); }
        if (xrKingSt == 1) {
            xrKingX--;
            if (xrKingX <= camX + SCREEN_W - XR_KING_W - XR_KING_STOP) { xrKingSt = 2; xrArriveT = xrT; }
        }
        if (xrKingSt)
            SPR_setPosition(xrKing, (s16)(xrKingX - camX),
                            (s16)(XR_KING_BOT - XR_KING_H - stageCamY + xrBob[(xrT >> 1) & 15]));
        return xrKingSt == 2 && (u16)(xrT - xrArriveT) >= XR_KING_HOLD;
    }
    // Sin rey (no entro en VRAM): termina cuando se fue la ultima rata.
    return xrT >= XR_RATS_T && !anyRat;
}

enum { XT_OFF, XT_SETTLE, XT_WALK, XT_CHEER, XT_JUMP, XT_RATS, XT_HOLD };   // (17/11) XT_CHEER: salto de alegria antes de salir
#define FOOT_DX  (PLAYER_SPRITE_W / 2)   // de x (borde del frame) al eje de los pies
#define XT_STAND_X      24     // el centro de la tortuga, desde el borde izquierdo (3 tiles)
#define XT_OUT_X       112     // y el salto la deja a esta distancia fuera del borde
#define XT_OUT_UP       72     // pies por encima del tope de la camara
#define XT_JUMP_F       80     // cuadros del salto
#define XT_SETTLE_MAX  120
#define XT_WALK_MAX    300
#define XT_HOLD_T       30     // pantalla vacia antes de cortar
static u8  xtSt;
static u16 xtT;
static u8  xtDone;             // bit k: la tortuga k ya salio
static u8  xtCheerDone;        // (17/11) bit k: la tortuga k ya termino su salto de alegria
// (04/12) Fases del jefe: 0 Baxter (y sus Mousers), 1 esperando VRAM para Slash, 2 Slash, 3 escena final (bossExit31)
static u8  slPhase;
static u16 slWaitT;
#define SL31_PLAT_L       972      // hasta donde camina Slash (X de mundo): la camara del jefe esta en 928 y la plataforma
#define SL31_PLAT_R      1128      //   llena hasta ~1130; despues viene la diagonal (el tope sube a 192 desde x 1184)
#define SL31_WATER_LANE   204      // carril por donde nada Slash al entrar (el canal: 190..216)
#define SL31_WAIT_MAX     240      // sin VRAM despues de esto: se salta la pelea (no se cuelga el nivel)

static void bossInit31(void) {
    yipSay = NULL;
    xtSt = XT_OFF; xtT = 0; xtDone = 0; xtCheerDone = 0;
    slPhase = 0; slWaitT = 0; slInit();
    xrRelease(); stageCamYForce = STAGE_CAMY_FREE;
    baxterRatNoRetreat(FALSE);
    baxterInit(&baxter);
    baxterRatInitAll();
}

static void bossStart31(s16 camX, s16 levelW) {
    (void)levelW;
    swBoss = TRUE;
    baxterRatNoRetreat(TRUE);   // (03/12) los Mousers siguen a la tortuga aunque salte
    baxterSpawn(&baxter, (s16)(camX + 16), (s16)(camX + SCREEN_W - 16), LVL31_WALK_MIN, 216);
    // (14/10) El "I'm invincible!" es de Krang, no de Baxter.
    // (27/10) Baxter si tiene voz propia: "Yippee-I-Ay!" (yeepi_a_yey.wav) con
    // su globo. El tema entra cuando termina (bossMusicByVo = TRUE).
    bossVoStart(yippee_vo, sizeof(yippee_vo), music_boss, 80);
    if (!yipSay)
        yipSay = SPR_addSprite(LRES(baxter_yippee_bubble), -128, -128,
                               TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    if (yipSay) SPR_setDepth(yipSay, SPR_MIN_DEPTH);
    yipUpdate(camX);
}

// (28/10) Final: al ganarle a Baxter las tortugas caminan hasta quedar a 3 tiles
// del borde izquierdo de la pantalla y saltan todas juntas hasta salir por
// arriba a la izquierda de la camara (playerExitJump, como la salida del 2-1).
static bool xtSettled(Player* p) {
    if (isPlayerGameOver(p) || !p->sprite) return TRUE;
    return (p->state == STATE_IDLE || p->state == STATE_WALKING) && !isPlayerJumping(p);
}

// TRUE cuando termino todo.
static bool bossExit31(Player** pls, u8 nPl, s16 camX) {
    xtT++;
    switch (xtSt) {
    case XT_OFF:
        stageLedgeOff();                 // (03/12) Baxter cayo: la escena de salida va sobre una franja sola, como antes
        xtSt = XT_SETTLE; xtT = 0; xtDone = 0;
        break;
    case XT_SETTLE: {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) if (!xtSettled(pls[k])) all = FALSE;
        if (!all && xtT < XT_SETTLE_MAX) break;
        for (u8 k = 0; k < nPl; k++) {
            pls[k]->state = STATE_IDLE;
            pls[k]->jumpZ = 0; pls[k]->jumpZq = 0;
        }
        stageScriptMask = 0x0F;
        xtSt = XT_WALK; xtT = 0;
        break;
    }
    case XT_WALK: {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            Player* p = pls[k];
            if (isPlayerGameOver(p)) continue;
            if (!playerCutsceneWalkTo(p, (s16)(camX + XT_STAND_X - FOOT_DX), p->y)) all = FALSE;
        }
        if (all || xtT >= XT_WALK_MAX) {
            // (17/11) Gano: primero el salto de alegria con el Cowabunga y despues salen saltando.
            playerCheerVictory = TRUE;   // (28/11) el Cowabunga arranca music_scene_clear2 (solo The Sewer)
            xtCheerDone = 0;
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (isPlayerGameOver(p) || !p->sprite) { xtDone |= (u8)(1 << k); xtCheerDone |= (u8)(1 << k); continue; }
                playerCheerStart(p);
            }
            xtSt = XT_CHEER; xtT = 0;
        }
        break;
    }
    case XT_CHEER: {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            if (xtCheerDone & (1 << k)) continue;
            if (playerCheerStep(pls[k])) xtCheerDone |= (u8)(1 << k);
            else all = FALSE;
        }
        if (all) {
            for (u8 k = 0; k < nPl; k++) {
                Player* p = pls[k];
                if (xtDone & (1 << k)) continue;
                playerExitJumpStart(p, (s16)(camX - XT_OUT_X), (s16)(stageCamY - XT_OUT_UP),
                                    XT_JUMP_F, PLAYER_EXIT_JUMP_PEAK);
            }
            xtSt = XT_JUMP; xtT = 0;
        }
        break;
    }
    case XT_JUMP: {
        bool all = TRUE;
        for (u8 k = 0; k < nPl; k++) {
            if (xtDone & (1 << k)) continue;
            if (playerExitJumpStep(pls[k])) {
                if (pls[k]->sprite) SPR_setVisibility(pls[k]->sprite, HIDDEN);
                xtDone |= (u8)(1 << k);
            } else {
                all = FALSE;
            }
        }
        if (all) {
            // (03/12) las ratas y el Rey Rata antes de cortar. (20/12) Solo en Mega Mode: en ARCADE se corta apenas saltan.
            if (gameMode == GAME_MODE_ARCADE) { xtSt = XT_HOLD; xtT = 0; }
            else { xtSt = XT_RATS; xtT = 0; xrBegin(); }
        }
        break;
    }
    case XT_RATS:
        if (xrUpdate(camX)) { xtSt = XT_HOLD; xtT = 0; }
        break;
    default:
        return xtT >= XT_HOLD_T;
    }
    return FALSE;
}

static bool bossUpdate31(Player** pls, u8 nPl, s16 camX) {
    baxterUpdate(&baxter, pls, nPl, camX);
    yipUpdate(camX);
    baxterRatSetLedge(LVL31_LEDGE_TOP, LVL31_LEDGE_BOT);   // (16/12) como en el resto del nivel (ledgeInBoss)
    baxterRatUpdateAll(pls, nPl, camX, stageWalkTopAt);
    s8 killer = -1;
    if (baxterPlayerHits(&baxter, pls, nPl, &killer) && killer >= 0)
        addPlayerScore(pls[(u8)killer], 5);
    baxterRatPlayerHits(pls, nPl);
    if (slPhase == 0) {
        if (!(baxterIsGone(&baxter) && baxterRatBusyCount() == 0)) return FALSE;
        // (20/12) Slash es exclusivo de Mega Mode: en ARCADE, tras Baxter, las tortugas salen con el salto y listo.
        slPhase = (gameMode == GAME_MODE_ARCADE) ? 3 : 1; slWaitT = 0;
    }
    // (04/12) Baxter cayo: una sombra entra nadando desde la derecha, emerge y salta a la plataforma: Slash.
    if (slPhase == 1) {
        if (slVramFits()) {
            slSpawn(camX, LVL31_WALK_MIN, LVL31_LEDGE_TOP, SL31_PLAT_L, SL31_PLAT_R, SL31_WATER_LANE, LVL31_LEDGE_BOT, music_boss, 80);
            slPhase = 2;
        } else if (++slWaitT > SL31_WAIT_MAX) {
            slPhase = 3;
        }
        return FALSE;
    }
    if (slPhase == 2) {
        slUpdate(pls, nPl, camX);
        if (slIsGone()) slPhase = 3;
        return FALSE;
    }
    slUpdate(pls, nPl, camX);        // las ultimas explosiones del agua
    return bossExit31(pls, nPl, camX);
}

static bool bossDying31(void) {
    if (slPhase == 0) return baxter.state == BAXTER_DEAD || baxter.state == BAXTER_GONE;
    if (slPhase == 2) return slIsDying();      // (04/12) peleando con Slash los continues andan; muriendo, no
    return slPhase == 3;
}

static void bossRelease31(void) {
    yipRelease();
    slRelease();
    xrRelease();
    stageCamYForce = STAGE_CAMY_FREE;
    baxterRatNoRetreat(FALSE);
    baxterRelease(&baxter);
}

static const PlayerWallSpan lvl31FlipSpans[1] = { { 1127, 1187 } };

static const StageLevel level31 = {
    .bgRaw        = &sewer31,
    .fg           = &bg_sewer_fg,
    .fgTop        = &sewer_fg_top,  // los caños siguen en la franja del HUD
    .fgTopX       = lvl31FgTopX,
    .fgTopN       = LVL31_FGTOP_N,
    .fgTopF       = lvl31FgTopF,    // frames compartidos (6 columnas distintas)
    .fgTopFrames  = LVL31_FGTOP_FRAMES,
    .camYMin      = -32,            // (29/09) la camara sube 32 px: se ve el techo
    .waveBgY      = 214,            // (02/12) el agua (morada) empieza en la fila 214 de la imagen: oleaje por fila de tile
    .waveAmp      = 2,
    .bgSlots      = 770,            // >= 767, el peor caso medido (fondo de 32 filas, con los tiles casi iguales unificados: gen_level3_1_bg.py, DEVLOG 465; era 864)
    .levelW       = LVL31_W,
    .flipSpans    = lvl31FlipSpans,  // (14/11) voltereta: la diagonal del fondo del canal
    .flipN        = 1,
    .walkTop      = swWalkTop,      // (03/11) copia de lvl31WalkTop + la pared de postes
    .walkCols     = LVL31_COLS,
    .walkYMin     = LVL31_WALK_MIN, // tope de la vereda (pies)
    .walkYMax     = 216,            // piso del canal
    .ledgeTop     = LVL31_LEDGE_TOP,
    .ledgeBot     = LVL31_LEDGE_BOT,
    .ledgeInBoss  = TRUE,           // (03/12) como en el arcade: los dos pisos siguen durante la pelea con Baxter
    // (18/12) HUD compacto: -28 tiles de sprites; sin esto, con CPU/2P entraba UN solo enemigo (DEVLOG 464).
    // (20/12) Solo el marco del P1 (HUDC_P1: -14 tiles en vez de -28): los tres compactos usan 22-26 sprites de hardware en vez de
    // 12 y en la reja de los postes (6 postes de 6 sprites cada uno) se llegaba al tope de 80 del VDP: el parche de la pared del
    // hueco de los Mousers (sewer_hole_4, el ultimo de la lista porque va detras de todo) se quedaba sin dibujar y parpadeaba
    // (reporte de un tester; medido en el emulador: 106 de 1500 cuadros sin el parche, 0 con HUDC_P1).
    .compactHud   = HUDC_P1,
    .waveCap      = lvl31WaveCap,   // (20/12) la reja: 2 foots de espada en total
    .maxAlive2P   = 3,              // (04/12) 3 foots a la vez con 2 jugadores (antes el 2 de STAGE_MAX_ALIVE_2P); con 3-4 sigue en 2
    .waves        = waves31,
    .nWaves       = sizeof(waves31) / sizeof(waves31[0]),
    .bossFeetX    = 1000,
    .music        = music_level3,        // Arcade Mode: "10 - The Sewers"
    .musicMega    = music_level3_mega,   // (03/12) Mega Mode: "30 - The Sewers (Mega Mode)"
    .musicVol     = 80,
    .bossMusic    = music_boss,
    .bossMusicVol = 80,
    .bossMusicByVo = TRUE,      // (27/10) lo arranca la voz de Baxter (bossVoStart)
    .bossInit     = bossInit31,
    .bossStart    = bossStart31,
    .bossUpdate   = bossUpdate31,
    .bossDying    = bossDying31,
    .bossRelease  = bossRelease31,
    .levelInit    = swInit,
    .levelUpdate  = swUpdate,
    .levelRelease = swRelease,
    .specialSpawn = swSpecial,
    .specialAlive = swSpecialAlive,
    .nextScene    = SCENE_CUT_SHREDDER_APRIL,   // (18/10) fin de la SCENE 2
};

SceneId showScene31() {
    for (u16 c = 0; c < LVL31_COLS; c++) swWalkTop[c] = lvl31WalkTop[c];   // (03/11)
    return stageLevelRun(&level31);
}
