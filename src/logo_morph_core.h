// logo_morph_core.h (19/12) -- la cuenta del efecto GENESIS <-> MD (src/logo_morph.c): para un casillero y un cuadro de la transicion,
// donde esta el fragmento y cual es. Solo enteros y tablas (src/logo_morph_data.h); sin SGDK, asi se prueba tambien en la PC.
//
// Transicion de LM_T_END cuadros (60 por segundo), de la palabra `from` a la palabra `to` (0 = GENESIS, 1 = MD):
//    0..9    se agrieta: tiembla y se abre un poco
//   10..33   estalla hacia afuera y se enrosca en un remolino (elipse de ~52 x 22 px, cada fragmento con su fase / radio / giro)
//   34..51   gira en el remolino; entre tsw (40..45, cada casillero el suyo) el fragmento pasa a ser el de la palabra nueva
//   52..     se arma la palabra nueva, de izquierda a derecha (dly) y frenando (lmEase)
//   96       fin: la palabra nueva queda quieta (posiciones de lmSlot[].x / y)
#ifndef LOGO_MORPH_CORE_H
#define LOGO_MORPH_CORE_H

#include "logo_morph_data.h"

#define LM_T_SHAKE   10
#define LM_T_COLL    34
#define LM_T_HOLD    52
#define LM_T_END     96
#define LM_T_RISE    24      // largo de las curvas lmSmooth / lmSinPi / lmEase

// Devuelve 0 si el casillero no se ve en ese cuadro; si no, deja el cuadro de la hoja en *fr y la posicion en (*px, *py).
// Los productos son de 16 x 16 bits (muls.w en el 68000).
static inline u8 lmCalc(const LMSlot *s, u8 from, u8 to, u8 t, s16 *px, s16 *py, u8 *fr)
{
    const u8 w = (t < s->tsw) ? from : to;
    if (s->f[w] == LM_NONE) return 0;
    *fr = s->f[w];

    const s16 ox = s->x[from], oy = s->y[from];
    const u8  a  = (u8)((((u16)s->ph << 4) + (u16)s->spin * t) >> 4);
    const s16 cx = (s16)(LM_CX + (((s16)s->rx * lmSin[(u8)(a + 64)]) >> 8));      // remolino
    const s16 cy = (s16)(LM_CY + (((s16)s->ry * lmSin[a]) >> 8));

    if (t < LM_T_SHAKE) {
        const s16 j = (t & 2) ? 1 : -1;
        const s16 k = (s16)t * 10;                                                 // 0.10 * t / 10, en 1/1024
        *px = (s16)(ox + (((s16)(ox - LM_CX) * k) >> 10) + j * (s16)(s->jt & 3));
        *py = (s16)(oy + (((s16)(oy - LM_CY) * k) >> 10) - j * (s16)(s->jt >> 2));
    } else if (t < LM_T_COLL) {
        const u8  i = (u8)(t - LM_T_SHAKE);
        const s16 e = lmSmooth[i], b = lmSinPi[i];
        *px = (s16)(ox + (((s16)(cx - ox) * e) >> 8) + (((s16)s->bx[from] * b) >> 8));
        *py = (s16)(oy + (((s16)(cy - oy) * e) >> 8) + (((s16)s->by[from] * b) >> 8));
    } else if (t < LM_T_HOLD) {
        *px = cx;
        *py = cy;
    } else {
        const s16 u = (s16)t - LM_T_HOLD - s->dly[to];
        const s16 e = (u <= 0) ? 0 : (u >= LM_T_RISE) ? 256 : lmEase[u];
        const s16 dx = s->x[to], dy = s->y[to], r = (s16)(256 - e);
        *px = (s16)(dx + (((s16)(cx - dx) * r) >> 8));
        *py = (s16)(dy + (((s16)(cy - dy) * r) >> 8));
    }
    return 1;
}

#endif
