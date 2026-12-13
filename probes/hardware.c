// What the kernel leaves the EE's hardware as, for a program to find: registers a program can
// read in user mode, read once each before the program has touched anything. Nothing is
// written. Where a loader has been at work its doing shows too, so the record is held beside
// the same read under another loader before anything is made of it.

#include "probe.h"

#include "registers.h"

int main(void) {
    static s32 values[sizeof registers / sizeof registers[0]];
    u32 fcr31, stat_mask;
    u64 csr;
    unsigned i;

    for (i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        values[i] = (s32) * (volatile u32*)registers[i].address;
    }
    stat_mask = *(volatile u32*)0x1000E010 & 0xFFFF0000;
    csr = *(volatile u64*)0x12001000;
    __asm__ volatile("cfc1 %0, $31" : "=r"(fcr31));

    for (i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        note(registers[i].name, values[i]);
    }
    note("d-stat-masks", (s32)stat_mask);
    note("gs-csr-without-field-and-fifo", (s32)((u32)csr & ~0x0000F000u & ~0x0000000Fu));
    note("fcr31", (s32)fcr31);

    report("hardware");
    for (;;) {
        SleepThread();
    }
    return 0;
}
