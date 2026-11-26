#include "cpu_meter.h"
#include "enemy.h"       // sprDefragCount

#if TMNT_TESTER
static u16 cpuPeak, cpuTick, dmaPeak;   // dmaPeak: bytes de DMA en cola de un cuadro (maximo de 30)

void cpuMeterReset(void) { cpuPeak = 0; cpuTick = 0; dmaPeak = 0; }

void cpuMeterTick(VDPPlane pl) {
    const u16 l = SYS_getCPULoad();
    if (l > cpuPeak) cpuPeak = l;
    const u16 q = DMA_getQueueTransferSize();     // lo encolado en ESTE cuadro (se vacia en el vblank)
    if (q > dmaPeak) dmaPeak = q;
    if (++cpuTick < 30) return;
    char b[24], n[8];
    u16 i = 0;
    b[i++] = 'C';
    uintToStr(l > 999 ? 999 : l, n, 3);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    b[i++] = ' '; b[i++] = 'P';
    uintToStr(cpuPeak > 999 ? 999 : cpuPeak, n, 3);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    // (25/11) D = desfragmentaciones de VRAM de sprites desde que arranco el juego (cada una sube todos los
    // sprites de golpe); Q = pico de DMA en cola en un cuadro, en cientos de bytes (el tope NTSC es 60).
    b[i++] = ' '; b[i++] = 'D';
    uintToStr(sprDefragCount > 99 ? 99 : sprDefragCount, n, 2);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    b[i++] = ' '; b[i++] = 'Q';
    uintToStr(dmaPeak / 100 > 99 ? 99 : dmaPeak / 100, n, 2);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    b[i] = 0;
    VDP_drawTextBG(pl, b, 0, 0);
    cpuPeak = 0; cpuTick = 0; dmaPeak = 0;
}
#endif
