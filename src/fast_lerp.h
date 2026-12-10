#ifndef _FAST_LERP_H_
#define _FAST_LERP_H_
// (10/12) Ralentizaciones: (s16)(range * t / den) con den > 0, con EXACTAMENTE el resultado de esa cuenta en C (32 bits, cociente
// truncado hacia 0), pero con las instrucciones del 68000 muls.w (16x16 = 32) y divs.w (32 / 16) cuando los valores entran: la
// cuenta en C de 32 bits llama a __mulsi3 y __divsi3 de libgcc, varias veces mas lentas. La usan las paredes diagonales (1-1, 1-2),
// que se calculan para cada soldier y cada tortuga en cada cuadro. Si algo no entra en 16 bits (o el cociente desbordaria divs.w),
// hace la cuenta de siempre.
#include <genesis.h>

static inline s16 lerpDiv16(s32 range, s32 t, s16 den) {
    if (den > 0 && range >= -32768 && range <= 32767 && t >= -32768 && t <= 32767) {
        s32 p = (s16) range;
        __asm__ ("muls.w %1,%0" : "+d" (p) : "dmi" ((s16) t) : "cc");
        const s32 lim = (s32) den << 15;
        if (p > -lim && p < lim) {                   // |cociente| <= 32767: divs.w no desborda
            __asm__ ("divs.w %1,%0" : "+d" (p) : "dmi" (den) : "cc");
            return (s16) p;                          // la palabra baja es el cociente (truncado hacia 0, como en C)
        }
        return (s16) (p / den);
    }
    return (s16) (range * t / den);
}

#endif // _FAST_LERP_H_
