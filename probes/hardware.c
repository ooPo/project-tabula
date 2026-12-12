// What the kernel leaves the EE's hardware as, for a program to find: registers a program can
// read in user mode, read once each before the program has touched anything. Nothing is
// written. Where a loader has been at work its doing shows too, so the record is held beside
// the same read under another loader before anything is made of it.

#include "probe.h"

struct Register {
    const char* name;
    u32 address;
};

static const struct Register registers[] = {
    {"t0-mode", 0x10000010}, {"t0-comp", 0x10000020}, {"t0-hold", 0x10000030},
    {"t1-mode", 0x10000810}, {"t1-comp", 0x10000820}, {"t1-hold", 0x10000830},
    {"t2-mode", 0x10001010}, {"t2-comp", 0x10001020},
    {"t3-mode", 0x10001810}, {"t3-comp", 0x10001820},
    {"ipu-ctrl", 0x10002010}, {"ipu-bp", 0x10002020},
    {"gif-stat", 0x10003020}, {"gif-tag0", 0x10003040}, {"gif-cnt", 0x10003080},
    {"gif-p3cnt", 0x10003090}, {"gif-p3tag", 0x100030A0},
    {"vif0-stat", 0x10003800}, {"vif0-err", 0x10003820}, {"vif0-mark", 0x10003830},
    {"vif0-cycle", 0x10003840}, {"vif0-mode", 0x10003850}, {"vif0-num", 0x10003860},
    {"vif0-mask", 0x10003870}, {"vif0-code", 0x10003880}, {"vif0-itops", 0x10003890},
    {"vif0-itop", 0x100038D0},
    {"vif0-r0", 0x10003900}, {"vif0-r1", 0x10003910}, {"vif0-r2", 0x10003920},
    {"vif0-r3", 0x10003930}, {"vif0-c0", 0x10003940}, {"vif0-c1", 0x10003950},
    {"vif0-c2", 0x10003960}, {"vif0-c3", 0x10003970},
    {"vif1-stat", 0x10003C00}, {"vif1-err", 0x10003C20}, {"vif1-mark", 0x10003C30},
    {"vif1-cycle", 0x10003C40}, {"vif1-mode", 0x10003C50}, {"vif1-num", 0x10003C60},
    {"vif1-mask", 0x10003C70}, {"vif1-code", 0x10003C80}, {"vif1-itops", 0x10003C90},
    {"vif1-base", 0x10003CA0}, {"vif1-ofst", 0x10003CB0}, {"vif1-tops", 0x10003CC0},
    {"vif1-itop", 0x10003CD0}, {"vif1-top", 0x10003CE0},
    {"vif1-r0", 0x10003D00}, {"vif1-r1", 0x10003D10}, {"vif1-r2", 0x10003D20},
    {"vif1-r3", 0x10003D30}, {"vif1-c0", 0x10003D40}, {"vif1-c1", 0x10003D50},
    {"vif1-c2", 0x10003D60}, {"vif1-c3", 0x10003D70},
    {"d0-chcr", 0x10008000}, {"d0-madr", 0x10008010}, {"d0-qwc", 0x10008020},
    {"d0-tadr", 0x10008030}, {"d0-asr0", 0x10008040}, {"d0-asr1", 0x10008050},
    {"d1-chcr", 0x10009000}, {"d1-madr", 0x10009010}, {"d1-qwc", 0x10009020},
    {"d1-tadr", 0x10009030}, {"d1-asr0", 0x10009040}, {"d1-asr1", 0x10009050},
    {"d2-chcr", 0x1000A000}, {"d2-madr", 0x1000A010}, {"d2-qwc", 0x1000A020},
    {"d2-tadr", 0x1000A030}, {"d2-asr0", 0x1000A040}, {"d2-asr1", 0x1000A050},
    {"d3-chcr", 0x1000B000}, {"d3-madr", 0x1000B010}, {"d3-qwc", 0x1000B020},
    {"d4-chcr", 0x1000B400}, {"d4-madr", 0x1000B410}, {"d4-qwc", 0x1000B420},
    {"d4-tadr", 0x1000B430},
    {"d8-chcr", 0x1000D000}, {"d8-madr", 0x1000D010}, {"d8-qwc", 0x1000D020},
    {"d8-sadr", 0x1000D080},
    {"d9-chcr", 0x1000D400}, {"d9-madr", 0x1000D410}, {"d9-qwc", 0x1000D420},
    {"d9-tadr", 0x1000D430}, {"d9-sadr", 0x1000D480},
    {"d-ctrl", 0x1000E000}, {"d-pcr", 0x1000E020}, {"d-sqwc", 0x1000E030},
    {"d-rbsr", 0x1000E040}, {"d-rbor", 0x1000E050}, {"d-stadr", 0x1000E060},
    {"d-enabler", 0x1000F520},
    {"intc-mask", 0x1000F010},
};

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
