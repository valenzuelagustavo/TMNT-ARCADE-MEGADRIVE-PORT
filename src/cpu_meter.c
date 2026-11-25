#include "cpu_meter.h"

#if TMNT_TESTER
static u16 cpuPeak, cpuTick;

void cpuMeterReset(void) { cpuPeak = 0; cpuTick = 0; }

void cpuMeterTick(VDPPlane pl) {
    const u16 l = SYS_getCPULoad();
    if (l > cpuPeak) cpuPeak = l;
    if (++cpuTick < 30) return;
    char b[16], n[8];
    u16 i = 0;
    b[i++] = 'C';
    uintToStr(l > 999 ? 999 : l, n, 3);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    b[i++] = ' '; b[i++] = 'P';
    uintToStr(cpuPeak > 999 ? 999 : cpuPeak, n, 3);
    for (u16 k = 0; n[k]; k++) b[i++] = n[k];
    b[i] = 0;
    VDP_drawTextBG(pl, b, 0, 0);
    cpuPeak = 0; cpuTick = 0;
}
#endif
