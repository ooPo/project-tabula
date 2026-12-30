// What GetGsDxDyOffset writes and returns for every display number from 0 to 0x7F, and what
// GetGsHParam writes after a change of display. `run` builds it and runs it under Sony's BIOS
// 2.00 in the emulator. Not for a console. Watched, not measured.
#include "probe.h"
static s32 offset(s32 mode, s32* d) {
    register s32 v1 __asm__("$3") = 0x80;
    register u32 a0 __asm__("$4") = (u32)mode;
    register u32 a1 __asm__("$5") = (u32)&d[0];
    register u32 a2 __asm__("$6") = (u32)&d[1];
    register u32 a3 __asm__("$7") = (u32)&d[2];
    register u32 t0 __asm__("$8") = (u32)&d[3];
    register s32 v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(t0)
                     : "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "$31", "memory");
    return v0;
}
int main(void) {
    static s32 d[4], h[4];
    int mode;
    for (mode = 0; mode < 0x80; ++mode) {
        d[0] = d[1] = d[2] = d[3] = -99;
        s32 r = offset(mode, d);
        printf("small: mode %02x returns %d: %d %d %d %d\n", mode, (int)r, (int)d[0], (int)d[1], (int)d[2], (int)d[3]);
    }
    sys(0x02, 0, 3, 1, 0); /* PAL, not interlaced */
    h[0] = h[1] = h[2] = h[3] = -99;
    printf("small: h after PAL returns %d: %d %d %d %d\n", (int)sys(0x4C, (u32)&h[0], (u32)&h[1], (u32)&h[2], (u32)&h[3]), (int)h[0], (int)h[1], (int)h[2], (int)h[3]);
    sys(0x02, 1, 2, 0, 0);
    printf("small: finished\n");
    for (;;) SleepThread();
}
