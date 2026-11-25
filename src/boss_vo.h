#ifndef _BOSS_VO_H_
#define _BOSS_VO_H_

#include <genesis.h>

// ===========================================================================
// VOICE OVER DE ENTRADA DE LOS JEFES (01/10)
// ===========================================================================
// Cuando un jefe con voice over entra a escena: primero se escucha la frase
// COMPLETA y recien despues arranca el tema del jefe. Asi la voz no queda
// tapada por los canales FM del tema (antes arrancaban juntos y el grito se
// perdia).
//
// La voz tiene prioridad sobre cualquier otro sonido: va en el canal PCM 1
// (SOUND_PCM_CH1, el que usa la musica para sus samples) con prioridad 15. La
// musica esta parada mientras habla, y todos los efectos del juego van por
// CH2/CH3, asi que nada la corta.
//
// Uso: bossVoStart(...) en el instante en que aparece el jefe, y bossVoUpdate()
// UNA vez por frame en el bucle del nivel (cuenta los frames que dura el wav y
// al terminar arranca el tema, con loop infinito). bossVoReset() al iniciar el
// nivel, para no heredar un tema pendiente.
// ---------------------------------------------------------------------------
void bossVoStart(const u8* vo, u32 len, const u8* music, u16 musicVol);
void bossVoUpdate(void);
bool bossVoActive(void);    // TRUE mientras habla (el tema todavia no entro)
void bossVoReset(void);

// (25/11) "Pizza time!": TODAS las cajas de pizza pasan por aca. La frase va en el mismo canal PCM
// (CH2, prio 15) que la voz de entrada de los jefes, asi que se cortaban entre si. Ahora, si
// el jefe aparece mientras suena "Pizza time!", su voz (y el corte del tema) espera a que
// termine la frase; y si la voz del jefe ya esta sonando, el "Pizza time!" no la pisa.
void bossVoPizzaTime(void);
bool bossVoPizzaBusy(void);   // TRUE mientras suena "Pizza time!"

// (13/11) Muerte de un jefe: se corta el tema en el instante del golpe final (antes seguia
// sonando hasta el jingle de fin de nivel y se pisaban). Llamar ANTES del grito / sonido de
// muerte (el stop va primero, como en Krang y Shredder). Con dos jefes a la vez (4-1: Bebop +
// Rocksteady) el nivel avisa con bossMusicSetBosses(2) y el tema se corta con el ultimo.
void bossMusicSetBosses(u8 n);
void bossMusicDeath(void);

#endif
