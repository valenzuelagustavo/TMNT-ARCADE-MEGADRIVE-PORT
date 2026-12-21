#ifndef _DEMO_H_
#define _DEMO_H_

#include <genesis.h>
#include "scenes.h"
#include "player.h"

// ===========================================================================
// DEMO DEL MODO ATRACTO (10/12)
// ===========================================================================
// Si nadie toca nada en la seleccion de cantidad de jugadores, en lugar de ir directo a los
// perfiles se juega una DEMO: un nivel al azar (de demoScenes, demo.c), 1 jugador, la tortuga
// al azar, sin musica (10/12: como MUSIC OFF; efectos y voces si), con el cartel de GAME OVER
// delante de todo como en el arcade (10/12: gameover_sign_demo, en PAL1), y la maneja la CPU (la misma IA del CO-OP CPU, cpu_ally.c, sin P1 al que seguir: va
// para la derecha y pelea con lo que aparezca). A los DEMO_SECS segundos de juego pasa a los
// perfiles; cualquier boton de cualquiera de los dos mandos vuelve a la seleccion de jugadores.
//
// Como engancha (lo minimo en cada nivel):
//   - showPlayerSelect devuelve SCENE_DEMO en lugar de SCENE_PROFILES; showDemo arma la partida
//     (guarda lo que habia elegido el menu y lo repone al salir) y devuelve la escena del nivel.
//   - initPlayer: con demoMode, el P1 es de la CPU (p->cpu) y cpuAllyRegister lo deja SIN lider.
//   - pausePoll (que todos los niveles llaman al principio de cada cuadro) llama a demoPoll: el
//     reloj, los botones y el game over del P1. Si devuelve una escena, el nivel corta su bucle y
//     sale por el mismo camino que el selector de niveles de la pausa (limpia y devuelve esa escena).
// ===========================================================================

#define DEMO_SECS   15

extern bool demoMode;               // TRUE mientras se juega la demo

SceneId showDemo(void);             // SCENE_DEMO: arma la partida y devuelve el nivel
SceneId demoPoll(Player** pls, u8 nPl);   // desde pausePoll: PAUSE_NO_JUMP o la escena a la que salir

#endif
