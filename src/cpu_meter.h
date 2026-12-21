#ifndef CPU_METER_H
#define CPU_METER_H

// (25/11) Medidor de CPU de la build de testers (TMNT_TESTER, ver build_config.h): "C123 P187" en la
// fila 0 del plano indicado (y "D04 Q02" en la fila 1; desde el 08/12 en el hueco entre los dos HUD, columna 16, para que
// no se pisen con los marcos) = carga de CPU promedio (8 cuadros, SYS_getCPULoad) y pico de
// los ultimos 30 cuadros, en %. Mas de 100 = la logica no entra en un cuadro (camara lenta).
// Llamar una vez por cuadro del bucle principal de cada nivel, antes de SYS_doVBlankProcess.
// Con TMNT_TESTER = 0 las dos llamadas desaparecen.
#include <genesis.h>
#include "build_config.h"

// Columna del medidor: el hueco entre los marcos del HUD (columnas 14-25). Otros marcadores de la build de testers que quieran
// ir en el mismo hueco (level6_1.c: camioneta) usan filas 2 en adelante.
#define CPU_METER_COL   16

#if TMNT_TESTER
void cpuMeterReset(void);
void cpuMeterTick(VDPPlane pl);
#else
#define cpuMeterReset()    ((void)0)
#define cpuMeterTick(pl)   ((void)0)
#endif

#endif
