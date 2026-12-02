#ifndef SCENE_PLAYERS_H
#define SCENE_PLAYERS_H

// (01/12) Pool COMPARTIDO de los 4 Player de las escenas pesadas (2-1, 8-1, 9-1).
//
// Antes cada una los tenia como locales de showSceneXX: 4 Player = 672 B de los 2,5 KB de pila (STACK_SIZE 0xA00).
// showScene91 gastaba 1044 B de locales, showScene81 988 B y showScene21 912 B; sumando el bucle, SPR_update y la
// descompresion de tiles la pila rozaba el limite, pisaba el centinela del heap (0xFFF5FE) y el siguiente MEM_alloc
// (descompresion de un cuadro de sprite) caia en un "ADDRESS ERROR" o entregaba un bloque encima de la pila (reportes
// de testers: 23/11, 24/11, 30/11 y 01/12, pelea con Shredder en modo Mega, Everdrive, volcado en MEM_alloc).
// Como las escenas nunca corren a la vez, comparten UN solo juego de 4 Player en RAM fija (672 B de heap, no 2 KB).
// Cada escena lo pone en 0 al arrancar e initPlayer inicializa los que juegan, igual que antes.
#include <genesis.h>
#include "player.h"

extern Player scenePlayers[MAX_PLAYERS];

#endif
