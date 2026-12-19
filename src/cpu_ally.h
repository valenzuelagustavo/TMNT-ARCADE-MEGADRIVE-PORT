#ifndef _CPU_ALLY_H_
#define _CPU_ALLY_H_

#include <genesis.h>
#include "player.h"

// ===========================================================================
// CO-OP CPU (03/12) -- la tortuga del jugador 2 la maneja la consola
// ===========================================================================
// Se elige en el menu de cantidad de jugadores: sobre "2 TURTLES", DERECHA cambia el texto a
// "CO-OP CPU" (IZQUIERDA lo vuelve). La partida es de 2 jugadores de punta a punta (HUD,
// vidas, puntaje, enemigos con 2 objetivos): lo unico distinto es DE DONDE sale la entrada
// del P2. La IA es un JOYPAD VIRTUAL: devuelve una mascara BUTTON_* (ya en los botones LOGICOS
// del TYPE A, o sea sin pasar por playerRemapJoy) y updatePlayer la lee en lugar del mando.
// Asi la caminata, el combo, el salto, el escalon y la voltereta de pared son exactamente los
// mismos que con una persona.
//
// Que hace (contra soldiers del pool y todo lo que los modulos registren con cpuAllyTarget: jefes, Mousers, ...):
//   - PATADA VOLADORA: a 58..110 px y alineada salta hacia el objetivo y patea (una de cada ~3 veces, cada 2,5 s).
//   - SEGUIR: sin enemigos a la vista se mantiene a 56..90 px del P1 y a su altura de carril.
//   - (19/12) Menos agresiva: solo va por enemigos DENTRO de la pantalla y a 150 px o menos del P1 (o ya encima de ella); si hay uno
//     esperando fuera de la camara y ella esta pegada a ese borde, retrocede para que vuelva a entrar.
//   - ADQUIRIR: elige el soldier mas cercano (penaliza los que el P1 esta golpeando) y se
//     acomoda en su carril.
//   - ATACAR: a distancia de golpe, lo mira y apreta B (suelta entre golpes: combo).
//   - Atrapada por un soldier: machaca B para zafarse.
//   - Atascada (sin avanzar): salta (con ARRIBA si el P1 esta en el piso de arriba) y, a los 2 s,
//     se TELETRANSPORTA junto al P1 (parpadeando e intocable unos cuadros).
//   - Pizza: solo la agarra con la barra en 3 o menos (cpuAllyMayEat).
//   - Continue: si el P1 sigue en juego, vuelve sola (gasta un continue como cualquiera).
//   - No carga iniciales en la tabla de puntajes.
extern bool coopCpu;                 // elegido en el menu (showPlayerSelect)

// Objetivos que no son soldiers del pool (jefes, Mousers, ...): cada modulo llama a esto desde su update, una vez por
// cuadro por cada uno que este vivo y se pueda golpear. cx = centro (mundo), feetY = carril (pies).
#define CPU_T_AIR   1   // volador (nave de Baxter): no se le pega en el suelo, se salta debajo y se patea
#define CPU_T_LANE  2   // (18/12) con CPU_T_AIR: el volador SI se pega solo en su carril (helicopteros del skate): se acomoda al carril, salta y patea, y en el aire lo sigue
void cpuAllyTarget(s16 cx, s16 feetY, u8 flags);

bool cpuAllyActive(void);            // coopCpu y partida de 2 jugadores
void cpuAllyRegister(Player* p);     // initPlayer: anota quien es la CPU y quien el P1
u16  cpuAllyJoy(Player* p);          // la "entrada" de la CPU para este cuadro (0 si 'p' no es la CPU). UNA vez por cuadro (updatePlayer)
u16  cpuAllyHeld(const Player* p);   // la ultima entrada, SIN avanzar la IA (para leerla desde otro lado, ej. level2_1)
bool cpuAllyMayEat(const Player* p); // FALSE: la CPU no agarra la pizza (barra alta); las personas siempre TRUE
u16  cpuAllyContJoy(bool humanIn);   // START virtual para el continue de la CPU (humanIn = el P1 sigue en juego)
u8   cpuAllyPickChar(u8 taken);      // tortuga que elige sola (distinta de 'taken')

#endif
