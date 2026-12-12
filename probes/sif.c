// What the kernel's SIF calls return when nothing is sent: the numbers SifGetReg gives, what
// SifSetReg does to those that are the kernel's alone, and what SifDmaStat says of ids that
// were never given. It needs nothing of a program's library, and so nothing of an IOP.
// probes/sifdma.c makes a transfer.
//
// Not asked: SifStopDma, SifSetDChain, and writing the numbers both processors read. Each
// could end the session with whatever loaded the probe. They're watched in the emulator
// (experiments/2026-12-12/sif).

#include "probe.h"

enum { K_SifDmaStat = 0x76, K_SifSetReg = 0x79, K_SifGetReg = 0x7A };

static char names[16][32];

int main(void) {
    static const u32 numbers[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x80000000, 0x80000001, 0x80000002,
                                    0x80000003, 0x8000001F, 0x80000020, 0x7FFFFFFF};
    static const char digits[] = "0123456789abcdef";
    s32 kept;
    int i;

    for (i = 0; i < 16; ++i) {
        // Each as the loader left it: "get-<number>-as-started"
        char* to = names[i];
        const char* start = "get-";
        int shift;
        while (*start) {
            *to++ = *start++;
        }
        for (shift = 28; shift >= 0; shift -= 4) {
            *to++ = digits[(numbers[i] >> shift) & 15];
        }
        start = "-as-started";
        while (*start) {
            *to++ = *start++;
        }
        *to = 0;
        note(names[i], SYS1(K_SifGetReg, numbers[i]));
    }

    // --- SifSetReg, on a number above the two that the processors' libraries use
    kept = SYS1(K_SifGetReg, 0x8000001F);
    note("set-8000001f-returns", SYS2(K_SifSetReg, 0x8000001F, 0x1234));
    note("get-8000001f-after-set", SYS1(K_SifGetReg, 0x8000001F));
    SYS2(K_SifSetReg, 0x8000001F, kept);
    note("set-80000020-returns", SYS2(K_SifSetReg, 0x80000020, 0x1234));
    note("get-80000020-after-set", SYS1(K_SifGetReg, 0x80000020));
    note("set-8-returns", SYS2(K_SifSetReg, 8, 0x1234));
    note("get-8-after-set", SYS1(K_SifGetReg, 8));

    // --- SifDmaStat of ids nothing was given
    note("stat-of-0", SYS1(K_SifDmaStat, 0));
    note("stat-of-minus-1", SYS1(K_SifDmaStat, -1));
    note("stat-of-0x12345678", SYS1(K_SifDmaStat, 0x12345678));

    report("sif");
    for (;;) {
        SleepThread();
    }
    return 0;
}
