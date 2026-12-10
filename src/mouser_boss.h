#ifndef _MOUSER_BOSS_H_
#define _MOUSER_BOSS_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// JEFE MOUSER (22/11) -- fin de la AUTOPISTA (5-1) en MEGA MODE
// ===========================================================================
// (09/12) Ahora es el MOUSER MADRE: hoja "mother_mouser.png" de Gustavo (tools/gen_mother_mouser.py, celdas de 112x112).
// Antes era el mech Mouser con piloto (tools/gen_mouser_boss.py, ya no se usa). En Arcade Mode la autopista sigue
// terminando sin jefe, con la barricada. En Mega Mode, al llegar al final sale este jefe. Con 2 jugadores salen DOS
// a la vez si hay VRAM (mbVramFits). Patron de ataques (libre, para ajustar despues):
//   - CAMINA hacia su tortuga y la mira.
//   - MORDISCO (fila 1): si la tortuga esta cerca, abre la cupula y muerde; si la toca queda golpeada (playerHitBars).
//   - EMBESTIDA (filas 3 y 2): se alinea con la tortuga, se agacha juntando fuerza y galopa en linea recta con la
//     cupula abierta; si la lleva por delante la manda a volar (playerHitBarsFly). Despues queda parado un rato.
//   - MOUSERS (fila 1, la cupula abierta): abre la cupula y de ella salen SALTANDO 4 Mousers, uno cada 8 cuadros
//     (baxterRatSpawnLeap); despues siguen la IA de siempre de los Mousers.
//   - SALTO (fila 4): se agacha y salta hacia la tortuga; si la toca en el aire la manda a volar (playerHitBarsFly).
//   - Al golpearlo (fila 5) suena el golpe de la nave de Baxter (baxter_hit_sfx).
//   - Al morir (fila 6) la hoja trae la secuencia entera: chispas, se abre la cupula, se prende fuego y explota.
// Todo lo que daña y todo lo que recibe golpes pasa por mbUpdate: el nivel solo lo crea, lo actualiza y
// pregunta si ya se fue. La paleta (PAL2: el jefe; PAL3: los Mousers) la carga mbPaletteLoad.
// ===========================================================================

#define MB_HP            50
#define MB_MOUSERS        4        // Mousers por apertura de boca (23/11: 6 -> 4)
#define MB_VRAM_RESERVE  64        // tiles que tienen que quedar libres, ademas de la hoja del jefe

typedef enum {
    MB_INACTIVE, MB_ENTER, MB_WALK, MB_BITE, MB_CHARGE, MB_SPAWN, MB_LEAP, MB_HURT, MB_DEAD, MB_GONE
} MbState;

typedef struct {
    MbState state;
    Sprite* spr;
    Sprite* shSpr[2];        // sombra en el piso mientras salta
    s16     x, gy, z;        // X del centro (mundo), lane, altura
    s8      dir;             // +1 mira a la derecha (la hoja del Mouser Madre mira a la derecha; se espeja con -1)
    s16     hp, maxHp;
    s16     tx, tgy, x0, gy0;
    u16     timer, atkT;
    u8      phase, step, id;
    u8      invuln, hitT, blink, kickLock, hitMask, lastAtk;
    s8      target;
    u8      anim, frame;
} MouserBoss;

void mbInit(MouserBoss* b, u8 id);
bool mbVramFits(void);
// side: +1 entra por la derecha, -1 por la izquierda
void mbSpawn(MouserBoss* b, s16 camX, s16 laneMin, s16 laneMax, s8 side, s16 lane);
void mbUpdate(MouserBoss* b, Player** pls, u8 nPl, s16 camX);
bool mbIsDying(const MouserBoss* b);   // DEAD o GONE
bool mbIsGone(const MouserBoss* b);
void mbRelease(MouserBoss* b);
// Paletas: PAL2 (jefe) y PAL3 (Mousers). Una sola vez al aparecer el primero.
void mbPaletteLoad(void);
// Parpadeo con poca vida (la paleta es de los dos): una vez por cuadro con la lista de jefes
void mbFlashUpdate(const MouserBoss* b, u8 n);

#endif
