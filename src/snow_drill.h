// ===========================================================================
// snow_drill.h - la PERFORADORA del nivel de nieve (Scene 3-1) (11/12)
// ===========================================================================
// Sale del piso a la derecha del disco flotante, temblando la pantalla (los tiempos del arcade, igual que la capsula
// de la Factory, factory_fx.c) y se abre: de adentro sale el jefe (Tora, level_snow.c). Arte del artista
// (PERFURADORA.png; la punta del taladro la dibuja tools/gen_snow_drill.py, que tambien corta los cuadros).
// Sprites (level_snow_far.res, FAR + FAST: solo los carga el motor), todos en PAL0 (pal_snow, la del fondo):
//   snow_drill        10x24 tiles (80x192): anim 0-2 = 30 cuadros de la subida (el ultimo es la capsula cerrada entera);
//                     anim 3 cuadro 0 = la capsula SIN puerta (el hueco transparente)
//   snow_drill_door   5x10: 13 cuadros de la puerta bajando (6 px por cuadro, dentro del hueco)
//   snow_drill_inner  5x10: el interior oscuro (detras de todo)
// ===========================================================================
#ifndef _SNOW_DRILL_H_
#define _SNOW_DRILL_H_

#include <genesis.h>

void sdrInit(void);
// Arranca con el eje de la maquina en axisX y el piso (donde apoya) en baseY (mundo). FALSE si no hay VRAM (se reintenta).
bool sdrStart(s16 axisX, s16 baseY);
void sdrUpdate(s16 camX);
// TRUE desde que la puerta termino de abrirse (y queda en TRUE hasta sdrRelease).
bool sdrOpened(void);
// Piso del hueco (de ahi sale el jefe): X centro y Y de los pies (mundo).
s16  sdrDoorX(void);
s16  sdrDoorY(void);
// Con TRUE el cuerpo tapa a lo que salga del hueco (el jefe asoma por la puerta); con FALSE vuelve a quedar detras de
// todos los personajes (el jefe ya salio).
void sdrCover(bool on);
bool sdrActive(void);
// (11/12) Huella en el piso (X de mundo, de lado a lado del cuerpo; columnas 7..69 de la celda) y si ya es solida: desde que
// empieza a subir (con la subida ya se ve) hasta que se libera. level_snow.c la vuelve un obstaculo (stageSolidSet).
s16  sdrBodyL(void);
s16  sdrBodyR(void);
bool sdrSolid(void);
void sdrRelease(void);

#endif
