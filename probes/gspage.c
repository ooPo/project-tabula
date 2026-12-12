// What a program sees of the GS's first page of registers, 0x12000000, which the kernel's TLB
// entry for it marks as not valid (tests/results/tlb.txt, entry 11) and which every program
// writes all the same: the entry before and after a write in user mode, and how long such
// writes take beside writes to the page after it, which is valid.
//
// The register written is BGCOLOR, with 0: the display's background, black as it is. The
// other is CSR, with 0, which changes nothing. The entry is read in kernel mode with
// interrupts off, as probes/tlb.c reads it.

#include "probe.h"

#define BGCOLOR (*(volatile u64*)0x120000E0)
#define CSR (*(volatile u64*)0x12001000)
#define T0_COUNT (*(volatile u32*)0x10000000)
#define T0_MODE (*(volatile u32*)0x10000010)

static void entry(u32 index, u32 out[4]) {
    u32 kept_hi, kept_index;
    DI();
    ee_kmode_enter();
    __asm__ volatile("mfc0 %0, $10" : "=r"(kept_hi));
    __asm__ volatile("mfc0 %0, $0" : "=r"(kept_index));
    __asm__ volatile("mtc0 %0, $0\nsync.p\ntlbr\nsync.p" : : "r"(index));
    __asm__ volatile("mfc0 %0, $5" : "=r"(out[0]));
    __asm__ volatile("mfc0 %0, $10" : "=r"(out[1]));
    __asm__ volatile("mfc0 %0, $2" : "=r"(out[2]));
    __asm__ volatile("mfc0 %0, $3" : "=r"(out[3]));
    __asm__ volatile("mtc0 %0, $10\nmtc0 %1, $0\nsync.p" : : "r"(kept_hi), "r"(kept_index));
    ee_kmode_exit();
    EI();
}

int main(void) {
    u32 before[4], after[4], first, second;
    u32 status;
    int i;

    entry(11, before);
    note("entry-11-hi", (s32)before[1]);
    note("entry-11-lo0-before", (s32)before[2]);
    note("entry-11-lo1-before", (s32)before[3]);
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    note("status-mode-bits-in-main", (s32)(status & 0x1F));

    BGCOLOR = 0;
    note("a-write-returns", 1);
    entry(11, after);
    note("entry-11-lo0-after", (s32)after[2]);
    note("entry-11-lo1-after", (s32)after[3]);

    // 256 writes to each page, by the bus clock
    T0_MODE = 0x80;
    T0_COUNT = 0;
    for (i = 0; i < 256; ++i) {
        CSR = 0;
    }
    first = T0_COUNT;
    T0_COUNT = 0;
    for (i = 0; i < 256; ++i) {
        BGCOLOR = 0;
    }
    second = T0_COUNT;
    T0_MODE = 0;
    note("first-page-writes-take-over-4-times-the-second's", second > first * 4);
    note("first-page-ticks-id", (s32)second);
    note("second-page-ticks-id", (s32)first);

    report("gspage");
    for (;;) {
        SleepThread();
    }
    return 0;
}
