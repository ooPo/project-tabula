// What's left of one program for the next: the program writes marks into every unit of the
// EE's hardware that it can in user mode, starts itself again with ExecPS2, and reads the
// registers probes/hardware.c reads. A kernel that sets a start state gives the same answers
// whatever the marks were (docs/start-state.md).
//
// ExecPS2 ends whatever else runs on the EE, a loader's own threads among them: on a console
// it's run last, with a hand near the reset button. The marks stop no unit for good: no
// channel is started, no interrupt is let through that has no end, and the GIF is left part
// through a packet of writes to the GS's register that does nothing.

#include "probe.h"
#include "registers.h"

enum { K_ExecPS2 = 0x07, K_EnableIntc = 0x14, K_EnableDmac = 0x16 };

extern void* _gp;
extern void __start(void);

int run = 1; // Kept from the first run to the second: ExecPS2 leaves memory as it is
char argument_0[] = "probe:leftover";
char* arguments[2] = {argument_0, 0};

#define REGISTER(address) (*(volatile u32*)(address))

static void give(u32 fifo, const u32* quadword) {
    __asm__ volatile("lq $8, 0(%0)\nsq $8, 0(%1)" : : "r"(quadword), "r"(fifo) : "$8", "memory");
}

// Built with MARKS as a sum of these, it leaves only those, and with NO_RESTART it doesn't
// start itself again: for finding which mark does what.
enum { TIMERS = 1, CHANNELS = 2, CONTROLLER = 4, VIFS = 8, GIF = 16, MASKS = 32, FPU = 64 };
#ifndef MARKS
#define MARKS 127
#endif

static void leave_marks(void) {
    static const u32 channels[] = {0x10008000, 0x10009000, 0x1000A000, 0x1000B000,
                                   0x1000B400, 0x1000D000, 0x1000D400};
    // VIF codes: a cycle, a mask, a mode, a row, a column, and for VIF1 a base and an offset
    static const u32 vif[16] __attribute__((aligned(16))) = {
        0x01000102, 0x20000000, 0x12345678, 0x05000001,  // STCYCL, STMASK and its word, STMOD
        0x30000000, 0x00011111, 0x00022222, 0x00033333,  // STROW and three of its words
        0x00044444, 0x31000000, 0x00055555, 0x00066666,  // its fourth, STCOL and two
        0x00077777, 0x00088888, 0x04000005, 0x07001234}; // two more, ITOP, MARK
    static const u32 vif1_more[4] __attribute__((aligned(16))) = {0x03000010, 0x02000020, 0, 0};
    // A GIF packet of three writes to the GS's register that does nothing, and one of them
    static const u32 gif[8] __attribute__((aligned(16))) = {3, 0x10000000, 0xE, 0, 0, 0, 0x7F, 0};
    unsigned i;
    u32 fcr31;

    for (i = 0; i < 2 && (MARKS & TIMERS); ++i) { // The first two: a program can't write the others
        REGISTER(0x10000020 + i * 0x800) = 0x1234 + i;
        REGISTER(0x10000010 + i * 0x800) = 0x083; // Counting lines, no interrupt
    }
    for (i = 0; i < sizeof channels / sizeof channels[0] && (MARKS & CHANNELS); ++i) {
        REGISTER(channels[i] + 0x10) = 0x00100000 + i * 0x1000;
        REGISTER(channels[i] + 0x20) = 0x1230 + i;
        REGISTER(channels[i] + 0x30) = 0x00180000 + i * 0x1000;
    }
    if (MARKS & CONTROLLER) {
        REGISTER(0x1000E020) = 0x00030003;
        REGISTER(0x1000E030) = 0x00040004;
        REGISTER(0x1000E040) = 0x00000FF0;
        REGISTER(0x1000E050) = 0x00100000;
        REGISTER(0x1000E060) = 0x00200000;
    }
    for (i = 0; i < 16 && (MARKS & VIFS); i += 4) {
        give(0x10004000, vif + i);
        give(0x10005000, vif + i);
    }
    if (MARKS & VIFS) {
        give(0x10005000, vif1_more);
    }
    if (MARKS & GIF) {
        give(0x10006000, gif);
        give(0x10006000, gif + 4);
    }
    if (MARKS & MASKS) {
        SYS1(K_EnableIntc, 3);
        SYS1(K_EnableDmac, 2);
    }
    if (MARKS & FPU) {
        __asm__ volatile("cfc1 %0, $31" : "=r"(fcr31));
        fcr31 |= 0x78; // The four flags that stay
        __asm__ volatile("ctc1 %0, $31" : : "r"(fcr31));
    }
}

int main(void) {
    static s32 values[sizeof registers / sizeof registers[0]];
    u32 fcr31, stat_mask;
    unsigned i;

    if (run == 1) {
        run = 2;
        leave_marks();
#ifndef NO_RESTART
        sys(K_ExecPS2, (u32)__start, (u32)&_gp, 1, (u32)arguments);
        run = 3; // ExecPS2 came back
#endif
    }
    for (i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        values[i] = (s32)REGISTER(registers[i].address);
    }
    stat_mask = REGISTER(0x1000E010) & 0xFFFF0000;
    __asm__ volatile("cfc1 %0, $31" : "=r"(fcr31));

    note("exec-returned", run == 3);
    for (i = 0; i < sizeof registers / sizeof registers[0]; ++i) {
        note(registers[i].name, values[i]);
    }
    note("d-stat-masks", (s32)stat_mask);
    note("fcr31", (s32)fcr31);

    report("leftover");
    for (;;) {
        SleepThread();
    }
    return 0;
}
