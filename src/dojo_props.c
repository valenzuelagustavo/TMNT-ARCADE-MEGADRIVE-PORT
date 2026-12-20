#include <genesis.h>
#include "lang_res.h"      // (16/12) LRES: imagenes / fuentes por idioma (FULL con selector)
#include "build_config.h"
#if TMNT_FULL   // (07/12) LITE no lleva este nivel (tools/gen_lite_res.py): ver DEVLOG 296
#include "dojo_props.h"
#include "level_dojo.h"        // dojo_candle, dojo_cane, dojo_hole (rescomp)
#include "level_dojo_bg.h"     // LVLDOJO_WALK_Y_MAX
#include "stage_level.h"
#include "enemy.h"
#include "audio.h"
#include "level1.h"            // light_out_bubble (el globo del pozo)
#include "level1_far.h"      // (30/11) sprites mudados a FAR
#include "sfx_mix.h"
#include "dojo_tiger.h"       // (07/11) los tigres de las puertas
#include "dojo_scorpion.h"    // (27/11) los escorpiones (oleada despues de los soldiers del 2do tigre)

// ===========================================================================
// UTILERIA DEL DOJO -- ver dojo_props.h
// ===========================================================================
#define DP_SCREEN_W     320
#define DP_MARGIN        64            // crear sprites a esta distancia de pantalla
#define DP_FOOT_DX      (PLAYER_SPRITE_W / 2)

static s16 a16(s16 v) { return (v < 0) ? (s16)-v : v; }

// Pies del que va adelante (mundo). -32000 si no hay ninguno en juego.
static s16 leadFeetX(Player** pls, u8 nPl) {
    s16 lead = -32000;
    for (u8 k = 0; k < nPl; k++) {
        if (isPlayerGameOver(pls[k])) continue;
        s16 f = (s16)(pls[k]->x + DP_FOOT_DX);
        if (f > lead) lead = f;
    }
    return lead;
}

// (11/12) Reporte de testers: las puertas que se abren y los huecos de los que saltan los soldiers no tenian sonido.
// Huecos: suena lo mismo que cuando un soldier rompe la puerta en el 1-1 (sfxBoom = foot_soldier_explode); al aterrizar NO suena nada.
// Puertas: dojo_door_sfx, corrediza japonesa de madera (sintetizada, tools/gen_sfx_tester.py).
// dpSfx2: CH2 con prioridad 10 (las explosiones, 12, no se pisan).
static void dpSfx2(const u8* wav, u32 size) {
    if (!XGM2_playPCMEx(wav, size, SOUND_PCM_CH2, 10, TRUE, FALSE))
        XGM2_playPCMEx(wav, size, SOUND_PCM_CH3, 10, TRUE, FALSE);
}

static void hitSfx(void) {
    XGM2_playPCMEx(hit_turtles, sizeof(hit_turtles), SOUND_PCM_CH3, 15, TRUE, FALSE);
}

// ===========================================================================
// HUECOS en el piso
// ===========================================================================
#define HOLE_N         12
#define HOLE_W         40              // celda de dojo_hole
#define HOLE_H         24
#define HOLE_DIG_TICKS 24              // 8 grietas + 8 rotura + 8 hueco, y sale el morado
#define HOLE_HALF_W    11              // la trampa (pies de la tortuga)
#define HOLE_HALF_H     7
#define HOLE_OUT_DY    22              // donde reaparece la tortuga, debajo del hueco
#define HOLE_BUBBLE_W  96
#define HOLE_BUBBLE_DY (-40)

typedef struct { s16 x, y, trigX; } DojoHole;
// x = centro, y = lane (pies del soldier que sale). La tortuga que se cae sale HOLE_OUT_DY mas
// abajo, con tope en el borde del piso (walkYMax 216).
// (10/11) Los 7 nuevos (724, 748, 1646, 1695, 1704, 1843, 1962) son las X que marco Gustavo en 3
// capturas: se ubicaron en el fondo por comparacion con bg_dojo_md.png (camara x = 635, 1440 y 1727;
// los huecos de antes caen en el mismo lugar con ese calculo). trigX = x - 160, como los de antes.
static const DojoHole holes[HOLE_N] = {
    //  x     y   trigX
    {  430, 185,  270 },
    {  724, 202,  564 },
    {  748, 166,  588 },
    {  860, 175,  700 },
    { 1330, 190, 1170 },
    { 1646, 181, 1486 },
    { 1695, 200, 1535 },
    { 1704, 160, 1544 },
    { 1780, 180, 1620 },
    { 1843, 159, 1683 },
    { 1962, 202, 1802 },
    { 2150, 190, 1990 },
};
// (12/11) PARADAS OBLIGATORIAS (ver dojoStopStart). A que parada pertenece cada hueco (-1 = ninguna:
// sigue saliendo por posicion, como el de x 1330 que cae en la pelea del primer tigre). Las paradas
// van en el orden de x del nivel; las 6 puertas (mas abajo) y los 12 huecos quedan repartidos asi:
//   0 puerta 375 | 1 hueco 430 + puerta 457 | 2 puerta 704 | 3 huecos 724, 748 y 860 | 4 puerta 786
//   (aca van las 2 oleadas de lanceros de las canas y los 2 tigres) | 5 huecos 1646, 1695 y 1704 (al
//   morir el 2do tigre) | 6 huecos 1780, 1843 y 1962 | 7 puertas 2100 y 2182 + hueco 2150.
// (19/12) NUNCA_ARMA (99): el hueco de x 1330 (tramo de las canas) y los de la parada 5 (1646, 1695, 1704) ya no sacan
// soldiers: Gustavo saco los foots de las canas y, al morir el 2do tigre, entran 3 oleadas de lanceros / boomerang
// (level_dojo.c, AFTER_TIGER_*). Ninguna oleada arma la parada 5 ni la 99, asi que esos huecos quedan dormidos.
#define HOLE_NEVER 99
static const s8 holeStop[HOLE_N] = { 1, 3, 3, 3, HOLE_NEVER, HOLE_NEVER, HOLE_NEVER, HOLE_NEVER, 6, 6, 6, 7 };
enum { HS_DORMANT = 0, HS_DIG, HS_PENDING, HS_DONE };
static u8      hArm[HOLE_N];           // (12/11) su parada ya empezo
static u8      hSt[HOLE_N];
static u8      hT[HOLE_N];
static Sprite* hSpr[HOLE_N];
static u8      hLook[HOLE_N];          // cuadro dibujado + 1 (0 = sin sprite)
static Sprite* hBubble;

static void holeRelease(u16 i) {
    if (hSpr[i]) { SPR_releaseSprite(hSpr[i]); hSpr[i] = NULL; }
    hLook[i] = 0;
}

static s16 propsCamX;                  // (10/11) la camara del cuadro (para level_dojo.c)
s16 dojoPropsCamX(void) { return propsCamX; }

// (11/11b) Cola de espera: puertas abiertas y huecos cavados esperan, con el sprite quieto, a que
// haya lugar (tope de vivos 3). Si el jugador corre, se acumulaban muchas a la vez (sprites de
// puerta/hueco + soldiers entrando) y en consola real el sprite engine perdia subidas de tiles
// (BG y puertas corruptos). Ahora una puerta/hueco nuevo arranca solo si lo que ya debe salir
// (vivos + pendientes) mas lo suyo entra en el tope + DP_QUEUE_EXTRA.
static u16 dpOwed(void);                        // soldiers que deben salir de puertas y huecos ya abiertos

// (12/11) Los HUECOS no hacen cola: no se ve ninguno hasta que su soldier puede salir. Antes valian
// 2 lugares de mas y se abrian hasta 5 huecos a la vez con el tope en 3 vivos; los 2 de mas se
// quedaban abiertos, vacios, hasta que mataban a alguien. Las PUERTAS usan la misma regla: una puerta
// no se abre hasta que hay lugar para su primer soldier.
static bool dpRoomNow(u16 n) {
    return (bool)(stageAliveEnemies() + dpOwed() + n <= stageMaxAlive());
}

static void holesUpdate(Player** pls, u8 nPl, s16 camX, s16 lead) {
    // (10/11) En el tramo del SEGUNDO tigre (desde que se dispara su oleada hasta que muere) no
    // sale ningun soldier del piso: los huecos esperan (siguen dormidos / pendientes) y salen al
    // morir el tigre. El resto del nivel queda igual.
    const bool tigerSeg = (lead >= (s16)(TG_DOOR1_X - TG_TRIG_DX)) && !dojoTigerGone(1);
    for (u16 i = 0; i < HOLE_N; i++) {
        const DojoHole* h = &holes[i];
        // (12/11) solo si sale ya; los de una parada, cuando esta empieza (hArm); el resto, por posicion
        const bool go = (holeStop[i] < 0) ? (lead >= h->trigX) : (hArm[i] != 0);
        if (hSt[i] == HS_DORMANT && go && !tigerSeg && dpRoomNow(1)) {
            hSt[i] = HS_DIG; hT[i] = 0;
            s16 hsx = (s16)(h->x - camX);
            if (hsx > 0 && hsx < DP_SCREEN_W) sfxBoom(10);   // (11/12) el piso revienta: el mismo sonido que la puerta que rompe un soldier en el 1-1
        }
        if (hSt[i] == HS_DIG) {
            if (++hT[i] >= HOLE_DIG_TICKS) hSt[i] = HS_PENDING;
        }
        if (hSt[i] == HS_PENDING && !tigerSeg) {
            s8 dir = (lead < h->x) ? -1 : 1;
            if (stageSpawnHole(h->x, h->y, dir)) hSt[i] = HS_DONE;   // si no, se reintenta
        }

        s16 sx = (s16)(h->x - camX);
        bool near = (sx > -DP_MARGIN && sx < DP_SCREEN_W + DP_MARGIN);
        u8 frame = (hSt[i] != HS_DIG) ? 2 : (u8)(hT[i] / (HOLE_DIG_TICKS / 3));
        if (hSt[i] == HS_DORMANT || !near) { holeRelease(i); continue; }
        if (!hSpr[i]) {
            if (!sprVramFits(dojo_hole.maxNumTile)) continue;
            hSpr[i] = SPR_addSprite(&dojo_hole, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            if (!hSpr[i]) continue;
            SPR_setAutoAnimation(hSpr[i], FALSE);
            SPR_setDepth(hSpr[i], SPR_MAX_DEPTH);          // en el piso, detras de todo
            hLook[i] = 0;
        }
        if (hLook[i] != frame + 1) { SPR_setFrame(hSpr[i], frame); hLook[i] = (u8)(frame + 1); }
        SPR_setPosition(hSpr[i], (s16)(sx - HOLE_W / 2), (s16)(h->y - HOLE_H / 2 - stageCamY));
    }

    // Caerse en un hueco abierto (saltando no: playerManholeFall se apoya en
    // playerCanBeHit, igual que en el 2-1).
    for (u8 k = 0; k < nPl; k++) {
        if (playerInManhole(pls[k])) continue;
        s16 fx = (s16)(pls[k]->x + DP_FOOT_DX), fy = pls[k]->y;
        for (u16 i = 0; i < HOLE_N; i++) {
            if (hSt[i] < HS_PENDING) continue;       // abierto = ya salio (o esta por salir)
            if (a16((s16)(fx - holes[i].x)) > HOLE_HALF_W) continue;
            if (a16((s16)(fy - holes[i].y)) > HOLE_HALF_H) continue;
            s16 outY = (s16)(holes[i].y + HOLE_OUT_DY);
            if (outY > LVLDOJO_WALK_Y_MAX) outY = LVLDOJO_WALK_Y_MAX;     // (10/11) huecos de abajo del piso
            playerManholeFallAt(pls[k], (s16)(holes[i].x - DP_FOOT_DX), holes[i].y,    // (20/11) se centra en el agujero
                                (s16)(holes[i].x - DP_FOOT_DX), outY);
            break;
        }
    }

    // Globo "Duuuh, who put the light out" mientras alguna esta en el fondo.
    s8 talking = -1;
    for (u8 k = 0; k < nPl; k++) if (playerManholeSpeaking(pls[k])) { talking = (s8)k; break; }
    if (talking < 0) {
        if (hBubble) { SPR_releaseSprite(hBubble); hBubble = NULL; }
    } else {
        if (!hBubble && sprVramFits(LRES(light_out_bubble)->maxNumTile)) {
            hBubble = SPR_addSprite(LRES(light_out_bubble), -128, -128, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
            XGM2_playPCMEx(who_put_light_vo, sizeof(who_put_light_vo), SOUND_PCM_CH2, 15, TRUE, FALSE);
        }
        if (hBubble) {
            s16 bx = (s16)(pls[(u8)talking]->x + DP_FOOT_DX - HOLE_BUBBLE_W / 2 - camX);
            if (bx < 4) bx = 4;
            if (bx > DP_SCREEN_W - HOLE_BUBBLE_W - 4) bx = DP_SCREEN_W - HOLE_BUBBLE_W - 4;
            s16 by = (s16)(pls[(u8)talking]->y + HOLE_BUBBLE_DY - stageCamY);
            if (by < 36) by = 36;
            SPR_setPosition(hBubble, bx, by);
            SPR_setDepth(hBubble, SPR_MIN_DEPTH);
        }
    }
}

// ===========================================================================
// CANDELABROS
// ===========================================================================
#define CND_N            6
#define CND_W           32              // celda de dojo_candle (32x64, pies abajo)
#define CND_H           64
#define CND_HALF_W       7              // lo que se le puede pegar
#define CND_BODY_H      56
#define CND_HIT_TICKS    6              // "recibe el golpe" antes de salir
#define CND_SPEED        5              // px/f volando (= parquimetro)
#define CND_FLY_HALF_W  20              // caja del que vuela contra los soldiers
#define CND_TOL_Y       20
#define CND_MARGIN      40

typedef struct { s16 x, y; } DojoCandle;
static const DojoCandle candles[CND_N] = {
    //  x    y (pies)
    {  360, 160 },
    {  700, 166 },
    { 1040, 160 },
    { 1480, 166 },
    { 1960, 160 },
    { 2330, 166 },
};
enum { CS_STAND = 0, CS_HIT, CS_FLY, CS_GONE, CS_FALL };
static struct {
    Sprite* s;
    s16     x;
    s16     fy;                 // (15/12) CS_FALL: cuanto bajo desde sus pies
    s8      vy;
    s8      dir, owner;
    u8      st, t, hitMask;
} cnd[CND_N];

// (15/12) El hueco secreto del final (level_dojo.c) se abre: el candelabro que quedo parado encima (el 6to, x 2330, no lo
// golpearon antes de matar al jefe) se caia a mitad de camino -- quedaba flotando sobre el hueco. Ahora, pasados `delay`
// cuadros (cuando el hueco ya esta casi negro) se inclina hacia el centro del hueco y cae adentro. y1 = borde de abajo del hueco.
static s16 candleHoleY1;
void dojoPropsHoleOpen(s16 x0, s16 x1, s16 y0, s16 y1, u8 delay) {
    candleHoleY1 = y1;
    for (u16 i = 0; i < CND_N; i++) {
        if (cnd[i].st != CS_STAND && cnd[i].st != CS_HIT) continue;
        if (cnd[i].x < x0 || cnd[i].x > x1 || candles[i].y < y0 || candles[i].y > y1) continue;
        if (!cnd[i].s) { cnd[i].st = CS_GONE; continue; }           // sin sprite (lejos de la camara): ya no se ve
        cnd[i].dir = (cnd[i].x < (s16)((x0 + x1) / 2)) ? 1 : -1;     // se inclina hacia el centro del hueco
        cnd[i].fy = 0; cnd[i].vy = 0;
        cnd[i].t = delay;
        cnd[i].st = CS_FALL;
    }
}

static void candleRelease(u16 i) {
    if (cnd[i].s) { SPR_releaseSprite(cnd[i].s); cnd[i].s = NULL; }
}

static void candlesUpdate(Player** pls, u8 nPl, s16 camX) {
    Enemy* en = stageEnemies();
    // (10/12) Ralentizaciones: sin un golpe en curso playerAttackHitsBox da FALSE (y no hace nada); se prueba solo a quien golpea.
    u8 atk = 0;
    for (u8 k = 0; k < nPl; k++) if (isPlayerAttackActive(pls[k])) atk |= (u8)(1 << k);
    for (u16 i = 0; i < CND_N; i++) {
        if (cnd[i].st == CS_GONE) continue;
        const s16 y = candles[i].y;
        s16 sx = (s16)(cnd[i].x - camX);
        bool near = (sx > -DP_MARGIN && sx < DP_SCREEN_W + DP_MARGIN);

        if (cnd[i].st == CS_STAND) {
            if (!near) { candleRelease(i); continue; }
            if (!cnd[i].s) {
                if (!sprVramFits(dojo_candle.maxNumTile)) continue;
                cnd[i].s = SPR_addSprite(&dojo_candle, -64, -64, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                if (!cnd[i].s) continue;
                SPR_setAnimAndFrame(cnd[i].s, 0, (u16)(i % 3));    // llamas desfasadas
            }
            for (u8 k = 0; k < nPl; k++) {
                if (!(atk & (1 << k))) continue;
                if (!playerAttackHitsBox(pls[k], cnd[i].x, y, CND_HALF_W, CND_BODY_H)) continue;
                hitSfx();
                // Sale alejandose de la tortuga (por el lado en que esta, no por
                // hacia donde mira), como el parquimetro.
                s16 pcx = (s16)(pls[k]->x + DP_FOOT_DX);
                cnd[i].dir = (cnd[i].x > pcx) ? 1 : (cnd[i].x < pcx ? -1 : (pls[k]->dir >= 0 ? 1 : -1));
                cnd[i].owner = (s8)k;
                addPlayerScore(pls[k], 1);                 // (30/11) arcade: golpear el prop da +1
                cnd[i].hitMask = 0;
                cnd[i].t = CND_HIT_TICKS;
                cnd[i].st = CS_HIT;
                SPR_setAnimAndFrame(cnd[i].s, 1, 0);       // el inclinado con el apagavelas
                SPR_setAutoAnimation(cnd[i].s, FALSE);
                break;
            }
        } else if (cnd[i].st == CS_HIT) {
            if (cnd[i].t) cnd[i].t--;
            if (!cnd[i].t) cnd[i].st = CS_FLY;
        } else if (cnd[i].st == CS_FALL) {
            if (cnd[i].t) {
                cnd[i].t--;
                if (!cnd[i].t && cnd[i].s) {                       // arranca: el cuadro inclinado, cae de costado hacia el hueco
                    SPR_setAnimAndFrame(cnd[i].s, 1, 0);
                    SPR_setAutoAnimation(cnd[i].s, FALSE);
                    SPR_setHFlip(cnd[i].s, cnd[i].dir > 0);
                }
            } else {
                if (cnd[i].vy < 8) cnd[i].vy++;
                cnd[i].fy = (s16)(cnd[i].fy + cnd[i].vy);
                if (y + cnd[i].fy >= candleHoleY1 - 4) {           // ya paso el borde de abajo del hueco: adentro
                    candleRelease(i);
                    cnd[i].st = CS_GONE;
                    continue;
                }
            }
        } else {                                            // CS_FLY
            cnd[i].x = (s16)(cnd[i].x + cnd[i].dir * CND_SPEED);
            sx = (s16)(cnd[i].x - camX);
            for (u16 e = 0; en && e < MAX_ENEMIES && e < 8; e++) {
                if (cnd[i].hitMask & (1 << e)) continue;
                if (!enemyCanBeHit(&en[e])) continue;
                if (a16((s16)(getEnemyCenterX(&en[e]) - cnd[i].x)) > CND_FLY_HALF_W + enemyBodyHalfW(&en[e])) continue;
                if (a16((s16)(getEnemyCenterY(&en[e]) - y)) > CND_TOL_Y) continue;
                cnd[i].hitMask |= (u8)(1 << e);
                damageEnemy(&en[e], (s16)(en[e].hp > 0 ? en[e].hp : ENEMY_HP));
                sfxBoom(15);   // (30/11) arcade: matar con el prop no da puntos
            }
            if (sx < -(CND_W + CND_MARGIN) || sx > DP_SCREEN_W + CND_W + CND_MARGIN) {
                candleRelease(i);
                cnd[i].st = CS_GONE;
                continue;
            }
        }
        if (cnd[i].s) {
            // El arte inclinado mira como un golpe hacia la IZQUIERDA: se espeja
            // cuando sale volando a la derecha (igual que el parquimetro).
            if (cnd[i].st != CS_STAND && cnd[i].st != CS_FALL) SPR_setHFlip(cnd[i].s, cnd[i].dir > 0);   // (CS_FALL lo espeja al arrancar)
            SPR_setPosition(cnd[i].s, (s16)(sx - CND_W / 2), (s16)(y + (cnd[i].st == CS_FALL ? cnd[i].fy : 0) - CND_H - stageCamY));
            SPR_setDepth(cnd[i].s, (s16)(-y));
        }
    }
}

// ===========================================================================
// CAÑAS DE BAMBU del piso (10/11) -- solo en el tramo del fondo marcado por Gustavo
// ===========================================================================
// 5 LINEAS (las rojas de la captura, diagonales "\") con 3 cañas cada una (una por punto: adelante,
// al medio y atras). Las 3 de una linea se sincronizan: aviso (agujerito) -> suben -> arriba ->
// bajan -> descanso. Cada linea arranca en un momento distinto (CANE_DELAY) y despues repite el
// mismo ciclo, asi nunca salen dos lineas a la vez. Al subir, la tortuga parada encima recibe 1
// barra y cae (como el bambu viejo). Solo corre mientras la camara toca el tramo (CANE_X0..X1);
// al salirse se apaga todo y al volver empieza de cero (con aviso). Coordenadas medidas sobre
// la captura (x0 = 914 del fondo): centro de la caña = 917 + (primera columna visible), pies = tope + 64.
#define CANE_LINES       5
#define CANE_PER_LINE    3
#define CANE_X0        914              // tramo (mundo): desde donde empieza la captura
#define CANE_X1       1376
#define CANE_W           8              // celda de dojo_cane (8x72)
#define CANE_CELL_H     72
#define CANE_FOOT_ROW   70              // fila de la celda donde apoya la caña
#define CANE_FRAMES      6              // 0 = agujero, 1..5 = subiendo
#define CANE_STEP        2              // frames por cuadro al subir / bajar
#define CANE_WAIT_T     70              // descanso (oculto)
#define CANE_WARN_T     40              // agujerito de aviso
#define CANE_RISE_T     ((CANE_FRAMES - 1) * CANE_STEP)
#define CANE_UP_T       45              // arriba
#define CANE_FALL_T     ((CANE_FRAMES - 1) * CANE_STEP)
#define CANE_CYCLE      (CANE_WAIT_T + CANE_WARN_T + CANE_RISE_T + CANE_UP_T + CANE_FALL_T)   // 175
#define CANE_HIT_FRAMES  3              // se pega solo en los primeros cuadros de la subida
#define CANE_HALF_W      6              // de la caña (+ medio cuerpo de la tortuga)
#define CANE_HALF_D      9              // tolerancia de lane
#define CANE_KD_BARS     1

typedef struct { s16 x, y; } DojoCane;   // x = centro, y = pies (lane)
static const DojoCane canes[CANE_LINES][CANE_PER_LINE] = {
    { {  952, 158 }, {  976, 182 }, { 1004, 207 } },
    { { 1049, 158 }, { 1073, 182 }, { 1097, 205 } },
    { { 1148, 157 }, { 1176, 182 }, { 1202, 205 } },
    { { 1193, 158 }, { 1219, 181 }, { 1243, 204 } },
    { { 1279, 160 }, { 1302, 182 }, { 1321, 203 } },
};
// Ticks que espera cada linea antes de empezar su primer ciclo (todos distintos; desordenados a
// proposito para que no sea una ola de izquierda a derecha).
static const u16 caneDelay[CANE_LINES] = { 0, 105, 35, 140, 70 };
enum { CN_WAIT = 0, CN_WARN, CN_RISE, CN_UP, CN_FALL };
static Sprite* caneSpr[CANE_LINES][CANE_PER_LINE];
static u8      caneHit[CANE_LINES];     // jugadores ya golpeados en esta subida (bits)
static u16     caneCyc[CANE_LINES];     // numero de ciclo de la ultima vez (para limpiar caneHit)
static u16     caneT;                   // frames desde que el tramo esta activo

static void caneReleaseLine(u16 l) {
    for (u16 k = 0; k < CANE_PER_LINE; k++)
        if (caneSpr[l][k]) { SPR_releaseSprite(caneSpr[l][k]); caneSpr[l][k] = NULL; }
}

static void canesReset(void) {
    for (u16 l = 0; l < CANE_LINES; l++) { caneReleaseLine(l); caneHit[l] = 0; caneCyc[l] = 0xFFFF; }
    caneT = 0;
}

static void canesUpdate(Player** pls, u8 nPl, s16 camX) {
    // Solo mientras la camara toca el tramo.
    if (camX + DP_SCREEN_W < CANE_X0 - DP_MARGIN || camX > CANE_X1 + DP_MARGIN) {
        if (caneT) canesReset();
        return;
    }
    if (caneT < 60000) caneT++;

    for (u16 l = 0; l < CANE_LINES; l++) {
        // Etapa y cuadro de la linea (iguales para sus 3 cañas).
        u8 st = CN_WAIT, frame = 0;
        if (caneT > caneDelay[l]) {
            u16 g   = (u16)(caneT - 1 - caneDelay[l]);
            u16 cyc = (u16)(g / CANE_CYCLE);
            u16 t   = (u16)(g % CANE_CYCLE);
            if (cyc != caneCyc[l]) { caneCyc[l] = cyc; caneHit[l] = 0; }
            if (t < CANE_WAIT_T) { st = CN_WAIT; }
            else if ((t = (u16)(t - CANE_WAIT_T)) < CANE_WARN_T) { st = CN_WARN; frame = 0; }
            else if ((t = (u16)(t - CANE_WARN_T)) < CANE_RISE_T) { st = CN_RISE; frame = (u8)(1 + t / CANE_STEP); }
            else if ((t = (u16)(t - CANE_RISE_T)) < CANE_UP_T)   { st = CN_UP;   frame = CANE_FRAMES - 1; }
            else { t = (u16)(t - CANE_UP_T); st = CN_FALL; frame = (u8)(CANE_FRAMES - 1 - t / CANE_STEP); }
            if (frame >= CANE_FRAMES) frame = CANE_FRAMES - 1;
        }

        if (st == CN_WAIT) { caneReleaseLine(l); continue; }

        for (u16 k = 0; k < CANE_PER_LINE; k++) {
            const DojoCane* c = &canes[l][k];
            s16 sx = (s16)(c->x - camX);
            bool near = (sx > -DP_MARGIN && sx < DP_SCREEN_W + DP_MARGIN);

            // El golpe: al empezar a subir, a quien este parado encima.
            if (st == CN_RISE && frame <= CANE_HIT_FRAMES && caneSpr[l][k]) {   // sin sprite (VRAM) no pega
                for (u8 p = 0; p < nPl; p++) {
                    if (!playerCanBeHit(pls[p])) continue;           // saltando / en el pozo / tirada: no
                    s16 fx = (s16)(pls[p]->x + DP_FOOT_DX);
                    if (a16((s16)(fx - c->x)) > CANE_HALF_W + PLAYER_BODY_HALF_W / 2) continue;
                    if (a16((s16)(pls[p]->y - c->y)) > CANE_HALF_D) continue;
                    if (caneHit[l] & (u8)(1 << p)) continue;
                    caneHit[l] |= (u8)(1 << p);
                    hitSfx();
                    playerHitBarsKnockdown(pls[p], c->x, CANE_KD_BARS);
                }
            }

            // Sprite: del aviso a que terminan de bajar (solo si esta cerca de la pantalla).
            if (!near) {
                if (caneSpr[l][k]) { SPR_releaseSprite(caneSpr[l][k]); caneSpr[l][k] = NULL; }
                continue;
            }
            if (!caneSpr[l][k]) {
                if (!sprVramFits(dojo_cane.maxNumTile)) continue;    // sin lugar: se reintenta
                caneSpr[l][k] = SPR_addSprite(&dojo_cane, -64, -96, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                if (!caneSpr[l][k]) continue;
                SPR_setAutoAnimation(caneSpr[l][k], FALSE);
            }
            SPR_setFrame(caneSpr[l][k], frame);
            SPR_setPosition(caneSpr[l][k], (s16)(sx - CANE_W / 2), (s16)(c->y - CANE_FOOT_ROW - stageCamY));
            // Solo el agujero: en el piso, detras de todo. Con la caña, por lane.
            SPR_setDepth(caneSpr[l][k], frame ? (s16)(-c->y) : SPR_MAX_DEPTH);
        }
    }
}

// ===========================================================================
// PUERTAS que se abren (08/11) -- door_dojo (4 cuadros: cerrada ... abierta)
// ===========================================================================
// Hay 3 grupos de 4 puertas pintadas en el fondo; se abren la 2da y la 4ta de cada grupo (las 6 del
// arte con x = 375, 457, 704, 786, 2100, 2182; y 31). El cuadro 0 es identico a la puerta pintada, asi
// que el sprite solo existe mientras se mueve. Al pasar el lider por trigX se abre, salen DOOR_SOLDIERS
// morados (de a uno, DOOR_GAP frames) y se cierra (los cuadros al reves). En la pelea con el jefe
// (dojoPropsBoss) se abre una puerta visible y salen DOOR_SOLDIERS morados; (10/11) cada 8 s de
// pelea sale otra oleada de 3 (por la otra puerta visible), pero NUNCA se pisan: la siguiente no
// sale hasta que los tres anteriores murieron. Si el jefe muere, los que quedan explotan
// (level_dojo.c).
// Flip: el pomo del arte esta a la derecha; si el de la puerta pintada esta a la izquierda va 'flip'
// (las 6 coinciden con el arte sin espejar).
#define DOOR_N          6
#define DOOR_W          42              // ancho de la puerta pintada
#define DOOR_CELL_W     48              // celda de door_dojo
#define DOOR_Y          31              // arriba de la puerta (mundo)
#define DOOR_FRAMES      4
#define DOOR_STEP        5              // frames por cuadro
#define DOOR_SOLDIERS    3
#define DOOR_FIRST      10              // abierta del todo -> sale el 1ro
#define DOOR_GAP        28
#define DOOR_HOLD       22              // el ultimo salio -> empieza a cerrar
#define DOOR_TRIG_DX   150              // abre cuando el lider esta a esto de la puerta
#define DOOR_BOSS_SECS   8              // (10/11) segundos de pelea entre una oleada y la siguiente
typedef struct { s16 x; bool flip; } DojoDoor;
static const DojoDoor doors[DOOR_N] = {
    {  375, FALSE }, {  457, FALSE },
    {  704, FALSE }, {  786, FALSE },
    { 2100, FALSE }, { 2182, FALSE },
};
// (12/11) Parada de cada puerta (ver holeStop). Ya no se abren por posicion: solo cuando empieza su parada.
static const s8 doorStop[DOOR_N] = { 0, 1, 2, 4, 7, 7 };
enum { DS_IDLE = 0, DS_OPENING, DS_OPEN, DS_CLOSING, DS_DONE };
static u8      dArm[DOOR_N];            // (12/11) su parada ya empezo
static u8      dSt[DOOR_N];
static u8      dFrame[DOOR_N];
static u8      dT[DOOR_N];
static u8      dLeft[DOOR_N];           // soldiers que faltan por salir
static Sprite* dSpr[DOOR_N];
static bool    dBoss;                   // pelea con el jefe en curso
static u16     dBossT;                  // (10/11) cuadros que faltan para la proxima oleada del jefe
static u8      dBossDoor;               // (10/11) por que puerta se empieza a buscar (va rotando)
static bool    dBossDead;               // el jefe murio: no sale nadie mas
static u16     stopStuck;               // (12/11) frames con una parada pendiente y ningun soldier vivo

static void doorRelease(u16 i) {
    if (dSpr[i]) { SPR_releaseSprite(dSpr[i]); dSpr[i] = NULL; }
}

static void doorStart(u16 i, u8 soldiers) {
    dSt[i] = DS_OPENING; dFrame[i] = 0; dT[i] = 0; dLeft[i] = soldiers;
}

void dojoPropsBoss(bool on) {
    if (on) {
        dBoss = TRUE;
        dBossT = 0;                         // la primera sale ya
        dBossDoor = 0;
    } else {                                // el jefe murio: nadie mas sale por ninguna puerta
        dBoss = FALSE;
        dBossDead = TRUE;
        for (u16 i = 0; i < DOOR_N; i++) dLeft[i] = 0;
    }
}

static u16 dpOwed(void) {
    u16 n = 0;
    for (u16 i = 0; i < DOOR_N; i++) n += dLeft[i];
    for (u16 i = 0; i < HOLE_N; i++) if (hSt[i] == HS_DIG || hSt[i] == HS_PENDING) n++;
    return n;
}

// (12/11) PARADAS: arma las puertas y huecos del grupo k. Despues salen solos (de a uno, con lugar).
bool dojoStopStart(u8 k) {
    for (u16 i = 0; i < HOLE_N; i++) if (holeStop[i] == (s8)k) hArm[i] = 1;
    for (u16 i = 0; i < DOOR_N; i++) if (doorStop[i] == (s8)k) dArm[i] = 1;
    stopStuck = 0;
    return TRUE;
}

// TRUE mientras alguna puerta o hueco armado no termino de sacar a sus soldiers.
bool dojoStopPending(void) {
    for (u16 i = 0; i < HOLE_N; i++) if (hArm[i] && hSt[i] != HS_DONE) return TRUE;
    for (u16 i = 0; i < DOOR_N; i++) if (dArm[i] && dSt[i] != DS_DONE) return TRUE;
    return FALSE;
}

// Red de seguridad: si falta salir alguno y no hay NINGUN soldier vivo durante DP_STOP_STUCK frames
// (sin VRAM para el sprite de la puerta con 4 jugadores, tope que nunca libera...), se da por
// terminada la parada para que no quede la camara clavada para siempre.
#define DP_STOP_STUCK   480
static void stopWatchdog(void) {
    if (!dojoStopPending() || stageAliveEnemies() > 0) { stopStuck = 0; return; }
    if (++stopStuck < DP_STOP_STUCK) return;
    stopStuck = 0;
    for (u16 i = 0; i < HOLE_N; i++) if (hArm[i] && hSt[i] != HS_DONE) hSt[i] = HS_DONE;
    for (u16 i = 0; i < DOOR_N; i++) if (dArm[i] && dSt[i] != DS_DONE) {
        doorRelease(i); dSt[i] = DS_DONE; dLeft[i] = 0;
    }
}

static void doorsUpdate(s16 camX, s16 lead) {
    (void)lead;
    for (u16 i = 0; i < DOOR_N; i++) {
        const DojoDoor* d = &doors[i];
        if (!dBoss && dSt[i] == DS_IDLE && dArm[i] && dpRoomNow(1))
            doorStart(i, DOOR_SOLDIERS);
        if (dSt[i] == DS_IDLE || dSt[i] == DS_DONE) continue;

        s16 sx = (s16)(d->x - camX);
        // el sprite (hace falta mientras no esta cerrada)
        if (!dSpr[i]) {
            if (sx > -DOOR_CELL_W && sx < DP_SCREEN_W && sprVramFits(door_dojo.maxNumTile)) {
                dSpr[i] = SPR_addSprite(&door_dojo, -64, -96, TILE_ATTR(PAL0, FALSE, FALSE, d->flip));
                if (dSpr[i]) {
                    SPR_setAutoAnimation(dSpr[i], FALSE);
                    SPR_setDepth(dSpr[i], SPR_MAX_DEPTH);      // en la pared, detras de todo
                    SPR_setFrame(dSpr[i], dFrame[i]);
                }
            }
            if (!dSpr[i]) {                                    // sin sprite no se abre (queda la pintada)
                if (dSt[i] == DS_OPENING && dFrame[i] == 0) { dT[i] = 0; continue; }
            }
        }

        switch (dSt[i]) {
        case DS_OPENING:
            if (++dT[i] >= DOOR_STEP) {
                dT[i] = 0;
                if (dFrame[i] == 0) dpSfx2(dojo_door_sfx, sizeof(dojo_door_sfx));   // (11/12) la puerta (de madera) se abre deslizandose
                if (++dFrame[i] >= DOOR_FRAMES - 1) { dFrame[i] = DOOR_FRAMES - 1; dSt[i] = DS_OPEN; dT[i] = 0; }
                if (dSpr[i]) SPR_setFrame(dSpr[i], dFrame[i]);
            }
            break;
        case DS_OPEN: {
            // dT cuenta hacia el proximo soldier (o el cierre)
            dT[i]++;
            if (dLeft[i]) {
                u8 need = (dLeft[i] == DOOR_SOLDIERS) ? DOOR_FIRST : DOOR_GAP;
                if (dT[i] >= need &&
                    stageSpawnEnemyAt(ENEMY_TYPE_FOOT_SOLDIER, STAGE_FROM_BACK,
                                      (s16)(d->x + DOOR_W / 2), 0)) {
                    dLeft[i]--; dT[i] = 0;
                }
            } else if (dT[i] >= DOOR_HOLD) {
                dSt[i] = DS_CLOSING; dT[i] = 0;
            }
            break;
        }
        case DS_CLOSING:
            if (++dT[i] >= DOOR_STEP) {
                dT[i] = 0;
                if (dFrame[i] > 0) dFrame[i]--;
                if (dSpr[i]) SPR_setFrame(dSpr[i], dFrame[i]);
                if (dFrame[i] == 0) {                          // cerrada: vuelve la pintada
                    doorRelease(i);
                    dSt[i] = DS_DONE;                          // una sola vez (tambien en la pelea)
                }
            }
            break;
        default: break;
        }
        if (dSpr[i]) {
            s16 px = (s16)(sx - (d->flip ? (DOOR_CELL_W - DOOR_W) : 0));
            SPR_setPosition(dSpr[i], px, (s16)(DOOR_Y - stageCamY));
        }
    }

    // Pelea con el jefe (10/11): cada DOOR_BOSS_SECS segundos se abre una puerta que se vea entera
    // y salen 3, pero solo si ya no queda nadie de la oleada anterior (puertas cerradas y ningun
    // soldier vivo). Pasados los 8 s se espera hasta que mueran, y sale en cuanto mueren.
    if (dBoss && !dBossDead) {
        if (dBossT) dBossT--;
        if (dBossT == 0) {
            bool busy = FALSE;
            for (u16 i = 0; i < DOOR_N; i++)
                if ((dSt[i] != DS_IDLE && dSt[i] != DS_DONE) || dLeft[i]) busy = TRUE;
            Enemy* en = stageEnemies();
            for (u16 i = 0; !busy && en && i < MAX_ENEMIES; i++)
                if (en[i].state != ENEMY_STATE_INACTIVE) busy = TRUE;
            for (u16 n = 0; !busy && n < DOOR_N; n++) {
                u16 i = (u16)((dBossDoor + n) % DOOR_N);
                s16 sx = (s16)(doors[i].x - camX);
                if (sx < 0 || sx + DOOR_W > DP_SCREEN_W) continue;     // solo las que se ven enteras
                doorStart(i, DOOR_SOLDIERS);
                dBossDoor = (u8)((i + 1) % DOOR_N);
                dBossT = (u16)(DOOR_BOSS_SECS * (IS_PAL_SYSTEM ? 50 : 60));
                break;
            }
        }
    }
}

// ===========================================================================
// PRUEBA (08/11): animacion de los colores 13 y 14 de la paleta del nivel (PAL0)
// ===========================================================================
// Se intercambian entre si en 4 "tics" que se repiten: 2 LENTOS y 2 RAPIDOS.
// El 13 es el rojo (los banquitos) y el 14 el amarillo (faroles); el 15 (negro) NO entra.
// Para apagarlo: DOJO_PAL_CYCLE 0.
#define DOJO_PAL_CYCLE   0              // (08/11) desactivada
#define PCY_SLOW        30              // frames de un tic lento
#define PCY_FAST         8              // frames de un tic rapido
static const u8 pcyTicks[4] = { PCY_SLOW, PCY_SLOW, PCY_FAST, PCY_FAST };
static u8  pcyIdx, pcyT;
static bool pcySwapped;

static void palCycleReset(void) { pcyIdx = 0; pcyT = 0; pcySwapped = FALSE; }

static void palCycleUpdate(void) {
#if DOJO_PAL_CYCLE
    if (++pcyT < pcyTicks[pcyIdx]) return;
    pcyT = 0;
    pcyIdx = (u8)((pcyIdx + 1) & 3);
    pcySwapped = !pcySwapped;
    PAL_setColor(13, pal_dojo.data[pcySwapped ? 14 : 13]);
    PAL_setColor(14, pal_dojo.data[pcySwapped ? 13 : 14]);
#endif
}

static void palCycleRestore(void) {
#if DOJO_PAL_CYCLE
    if (pcySwapped) { PAL_setColor(13, pal_dojo.data[13]); PAL_setColor(14, pal_dojo.data[14]); }
#endif
    pcySwapped = FALSE;
}

// ===========================================================================
// (29/11) REPARACION despues de desfragmentar la VRAM. El escorpion (dojo_scorpion, 22x14 = 308 tiles) hace que sprVramFits
// desfragmente (SPR_defragVRAM) y la mudanza sube de golpe los tiles de todos los sprites movidos: alguna subida se pierde y
// lo que SGDK no vuelve a subir (un cuadro fijo: los HUECOS abiertos, las PUERTAS abiertas y las canas) queda con los tiles del
// que ocupaba el lugar antes (se veian los huecos rotos, con restos de otro sprite). Mismo remedio que level6_1.c (staticHeal):
// unos cuadros despues de cada desfragmentacion (y otra vez mas tarde, por si la cola de DMA estaba llena) se sueltan esos
// sprites; los bucles de arriba los vuelven a crear en el mismo cuadro con su cuadro actual, y eso los sube de nuevo entero.
// (17/12) REPARACION SIN PARPADEO. Antes (157/158) se soltaban y recreaban todos los sprites fijos (huecos, puertas, canas,
// puerta/silueta del tigre) cada ~2,5 s y despues de cada desfragmentacion. Soltar y recrear pide VRAM de nuevo (puede
// no haber lugar -> el sprite desaparece unos cuadros) y sube TODOS los tiles juntos en un cuadro (hasta ~2,5 KB por hueco:
// sumado a lo que ya sube el cuadro pasaba el tope de DMA y la subida se perdia: el sprite quedaba roto hasta la proxima
// vuelta). Gustavo: "muchos parpadeos de graficos que se rompen y se arreglan, durante todo el nivel".
// Ahora: de a UN sprite fijo por vez (round-robin) se pide volver a subir su cuadro actual (sprReupload), solo si el cuadro
// anterior dejo poco DMA en cola (stageLastDma). Nada se suelta. Cada PHEAL_STEP cuadros uno; tras una desfragmentacion
// (la mudanza si pierde subidas) PHEAL_FAST_T cuadros de a uno por cuadro.
#define PHEAL_STEP      6          // cuadros entre pedidos en regimen normal
#define PHEAL_FAST_T   90          // cuadros de ritmo rapido despues de desfragmentar
#define PHEAL_BUDGET 3000          // si el cuadro anterior encolo mas que esto (bytes), se espera
#define PHEAL_MAXSPR (HOLE_N + DOOR_N + CANE_LINES * CANE_PER_LINE + 8)
static u16 phealSeen;
static u8  phealPer, phealFast, phealRR;

static void propsHeal(void) {
    if (sprDefragCount != phealSeen) { phealSeen = sprDefragCount; phealFast = PHEAL_FAST_T; }
    if (phealFast) phealFast--;
    if (phealPer < 255) phealPer++;
    if (phealPer < (phealFast ? 1 : PHEAL_STEP)) return;
    if (stageLastDma > PHEAL_BUDGET) return;           // cuadro cargado de DMA: se reintenta el que viene
    Sprite* list[PHEAL_MAXSPR];
    u8 n = 0;
    for (u16 i = 0; i < HOLE_N; i++) if (hSpr[i]) list[n++] = hSpr[i];
    for (u16 i = 0; i < DOOR_N; i++) if (dSpr[i]) list[n++] = dSpr[i];
    for (u16 l = 0; l < CANE_LINES; l++)
        for (u16 k = 0; k < CANE_PER_LINE; k++) if (caneSpr[l][k]) list[n++] = caneSpr[l][k];
    n = (u8)(n + dojoTigerFixedSprites(&list[n]));
    phealPer = 0;
    if (!n) return;
    if (++phealRR >= n) phealRR = 0;
    sprReupload(list[phealRR]);
}

// ===========================================================================
void dojoPropsInit(void) {
    phealSeen = sprDefragCount; phealFast = 0; phealRR = 0; phealPer = 0;      // (29/11; 17/12)
    for (u16 i = 0; i < HOLE_N; i++) { hSt[i] = HS_DORMANT; hT[i] = 0; hSpr[i] = NULL; hLook[i] = 0; hArm[i] = 0; }
    hBubble = NULL;
    for (u16 i = 0; i < CND_N; i++) {
        cnd[i].s = NULL; cnd[i].x = candles[i].x; cnd[i].dir = 1; cnd[i].owner = -1;
        cnd[i].st = CS_STAND; cnd[i].t = 0; cnd[i].hitMask = 0;
        cnd[i].fy = 0; cnd[i].vy = 0;
    }
    for (u16 l = 0; l < CANE_LINES; l++) for (u16 k = 0; k < CANE_PER_LINE; k++) caneSpr[l][k] = NULL;
    canesReset();
    for (u16 i = 0; i < DOOR_N; i++) { dSt[i] = DS_IDLE; dSpr[i] = NULL; dArm[i] = 0; }
    stopStuck = 0;
    dBoss = FALSE; dBossT = 0; dBossDoor = 0; dBossDead = FALSE;
    palCycleReset();
    dojoTigerInit();
    dojoScorpionInit();
}

void dojoPropsUpdate(Player** pls, u8 nPl, s16 camX) {
    s16 lead = leadFeetX(pls, nPl);
    propsCamX = camX;
    propsHeal();                        // (29/11) despues de desfragmentar la VRAM
    holesUpdate(pls, nPl, camX, lead);
    dojoTigerUpdate(pls, nPl, camX);
    dojoScorpionUpdate(pls, nPl, camX);
    candlesUpdate(pls, nPl, camX);
    doorsUpdate(camX, lead);
    stopWatchdog();                     // (12/11)
    palCycleUpdate();
    canesUpdate(pls, nPl, camX);        // (10/11) las canas: solo en su tramo
}

void dojoPropsRelease(void) {
    for (u16 i = 0; i < HOLE_N; i++) holeRelease(i);
    if (hBubble) { SPR_releaseSprite(hBubble); hBubble = NULL; }
    for (u16 i = 0; i < CND_N; i++) candleRelease(i);
    for (u16 l = 0; l < CANE_LINES; l++) caneReleaseLine(l);
    for (u16 i = 0; i < DOOR_N; i++) doorRelease(i);
    palCycleRestore();
    dojoTigerRelease();
    dojoScorpionRelease();
}
#endif // TMNT_FULL
