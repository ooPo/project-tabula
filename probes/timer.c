// Eight calls for interrupts and the processor's timer that Tabula's kernel hadn't got
// (docs/ee-kernel/calls.md), asked of Sony's: EnableIntcHandler and DisableIntcHandler,
// EnableDmacHandler and DisableDmacHandler, SetCPUTimerHandler and SetCPUTimer,
// SetPgifHandler and SetVInterruptHandler.
//
// The last gives the kernel a function of the program's in place of its own for one of the
// processor's interrupt lines, and nothing brings the kernel's back: so it's asked last, of
// the lines for the DMA channels and for every other interrupt, and the probe prints by the
// EE's serial port, which needs neither.
//
// Built with PROBE_CONSOLE (build/probes/console) it asks the first four alone and prints
// through the IOP: the rest ends with the kernel's interrupts gone.

#if !defined(PROBE_SERIAL) && !defined(PROBE_CONSOLE)
#define PROBE_SERIAL 1
#endif
#include "probe.h"

enum {
    K_SetVInterruptHandler = 0x0F, K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11,
    K_AddDmacHandler = 0x12, K_RemoveDmacHandler = 0x13, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_EnableDmac = 0x16, K_DisableDmac = 0x17, K_FlushCache = 0x64,
    K_EnableIntcHandler = 0x5C, K_DisableIntcHandler = 0x5D, K_EnableDmacHandler = 0x5E,
    K_DisableDmacHandler = 0x5F, K_SetCPUTimerHandler = 0x6C, K_SetCPUTimer = 0x6D,
    K_SetPgifHandler = 0x72,
};
enum { VBLANK_END = 3, TO_SCRATCHPAD = 9, LINE_INTC = 2, LINE_DMAC = 3 };

#define I_MASK (*(volatile u32*)0x1000F010)
#define D9_CHCR (*(volatile u32*)0x1000D400)
#define D9_MADR (*(volatile u32*)0x1000D410)
#define D9_QWC (*(volatile u32*)0x1000D420)
#define D9_SADR (*(volatile u32*)0x1000D480)
#define GS_CSR (*(volatile u64*)0x12001000)

static u32 status_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $12" : "=r"(value));
    return value;
}
static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}
static u32 compare_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $11" : "=r"(value));
    return value;
}

static volatile int calls_a, calls_c, calls_d, rang;
volatile int took_intc, took_dmac;
static int counts_a(int cause) {
    (void)cause;
    ++calls_a;
    return 0;
}
static int counts_c(int cause) {
    (void)cause;
    ++calls_c;
    return 0;
}
static int counts_d(int cause) {
    (void)cause;
    ++calls_d;
    return 0;
}
static void rings(void) {
    ++rang;
}

// A program's own for one of the processor's lines: entered as the processor left things,
// with $k0 and $k1 to use. Each counts, tells the hardware it has seen what waits, and
// returns with `eret`.
void takes_intc(void);
void takes_dmac(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n.globl takes_intc\ntakes_intc:\n"
    "lui $26, %hi(took_intc)\nlw $27, %lo(took_intc)($26)\naddiu $27, $27, 1\n"
    "sw $27, %lo(took_intc)($26)\n"
    "lui $26, 0x1000\nori $26, $26, 0xF000\nlw $27, 0($26)\nsw $27, 0($26)\n"
    "sync.p\neret\n"
    ".align 3\n.globl takes_dmac\ntakes_dmac:\n"
    "lui $26, %hi(took_dmac)\nlw $27, %lo(took_dmac)($26)\naddiu $27, $27, 1\n"
    "sw $27, %lo(took_dmac)($26)\n"
    "lui $26, 0x1000\nori $26, $26, 0xE010\nlw $27, 0($26)\nandi $27, $27, 0x3FF\nsw $27, 0($26)\n"
    "sync.p\neret\n.set pop\n");

// Waits for the vertical blank's start so many times over, by the GS's own register
static void frames(int count) {
    int i;
    for (i = 0; i < count; ++i) {
        GS_CSR = 8;
        while (!(GS_CSR & 8)) {
        }
    }
}

static u32 source[16] __attribute__((aligned(64)));
static void transfer(void) {
    volatile int wait;
    SYS1(K_FlushCache, 0);
    D9_MADR = (u32)source;
    D9_SADR = 0;
    D9_QWC = 4;
    D9_CHCR = 0x100;
    for (wait = 0; wait < 2000000; ++wait) {
    }
}

// Which of the three handlers were called over a few frames and a transfer: a digit each, the
// interrupt's and then the channel's two
static s32 called(void) {
    calls_a = calls_c = calls_d = 0;
    frames(3);
    transfer();
    return (calls_a != 0) * 100 + (calls_c != 0) * 10 + (calls_d != 0);
}

int main(void) {
    s32 a, c, d;
    u32 now, before;

    // --- The four that turn one handler on and off, by the number it was added as
    a = sys(K_AddIntcHandler, VBLANK_END, (u32)counts_a, 0, 0);
    c = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)counts_c, 0, 0);
    d = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)counts_d, 0, 0);
    SYS1(K_EnableIntc, VBLANK_END);
    SYS1(K_EnableDmac, TO_SCRATCHPAD);
    note("called-to-begin-with", called());
    note("disable-dmac-handler-returns-the-number-given", SYS1(K_DisableDmacHandler, c) == c);
    note("called-with-one-of-the-channel's-off", called());
    note("disable-dmac-handler-of-the-interrupt's-returns-the-number-given", SYS1(K_DisableDmacHandler, a) == a);
    note("called-with-the-interrupt's-off-by-the-channel's-call", called());
    note("the-interrupt-itself-still-on", (I_MASK >> VBLANK_END) & 1);
    note("disable-intc-handler-of-the-channel's-other-returns-the-number-given", SYS1(K_DisableIntcHandler, d) == d);
    note("called-with-all-three-off", called());
    note("disable-intc-handler-again-returns-the-number-given", SYS1(K_DisableIntcHandler, d) == d);
    note("enable-dmac-handler-returns-the-number-given", SYS1(K_EnableDmacHandler, c) == c);
    note("called-with-one-on-again", called());
    note("enable-intc-handler-returns-the-number-given", SYS1(K_EnableIntcHandler, a) == a);
    SYS1(K_EnableIntcHandler, d);
    note("enable-intc-handler-again-returns-the-number-given", SYS1(K_EnableIntcHandler, a) == a);
    note("called-with-all-on-again", called());
    note("disable-intc-handler-1000-returns", SYS1(K_DisableIntcHandler, 1000));
    // The line is on with no handler between these two, and an interrupt that came then would
    // stop Sony's kernel (docs/discoveries.md): they're made at the blank's start, a
    // thousandth of a second before its end's interrupt can come
    frames(1);
    SYS1(K_DisableIntcHandler, a);
    SYS2(K_RemoveIntcHandler, VBLANK_END, a);
    a = sys(K_AddIntcHandler, VBLANK_END, (u32)counts_a, 0, 0);
    note("called-with-one-removed-while-off-and-added-again", called());
    SYS1(K_DisableIntc, VBLANK_END);
    SYS1(K_DisableDmac, TO_SCRATCHPAD);
    SYS2(K_RemoveIntcHandler, VBLANK_END, a);
    SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, c);
    SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, d);
#ifdef PROBE_CONSOLE
    (void)now, (void)before;
    report("timer");
    SleepThread();
#endif

    // --- The processor's timer
    SYS1(K_SetCPUTimerHandler, rings);
    note("timer's-interrupt-allowed-with-a-handler", (status_now() >> 15) & 1);
    now = count_now() + 3000000;
    SYS1(K_SetCPUTimer, now);
    note("set-cpu-timer-puts-the-time-in-compare", compare_now() == now);
    note("timer's-interrupt-allowed-once-set", (status_now() >> 15) & 1);
    while ((s32)(count_now() - now) < 3000000) {
    }
    note("the-handler's-calls-once-the-time-passed", rang);
    before = compare_now();
    SYS1(K_SetCPUTimer, 0);
    note("set-cpu-timer-0-leaves-compare", compare_now() == before);
    SYS1(K_SetCPUTimer, 1);
    note("set-cpu-timer-1-compare", (s32)compare_now());
    SYS1(K_SetCPUTimerHandler, 0);
    SYS1(K_SetPgifHandler, rings);
    SYS1(K_SetPgifHandler, 0);
    note("status-after-all-that", (s32)status_now());

    // --- A function of the program's for a line of the processor's, which ends the kernel's
    a = sys(K_AddIntcHandler, VBLANK_END, (u32)counts_a, 0, 0);
    c = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)counts_c, 0, 0);
    SYS1(K_EnableIntc, VBLANK_END);
    SYS1(K_EnableDmac, TO_SCRATCHPAD);
    sys(K_SetVInterruptHandler, 7, (u32)takes_dmac, 0, 0);
    sys(K_SetVInterruptHandler, 0, (u32)takes_dmac, 0, 0);
    took_dmac = 0;
    note("called-with-functions-given-for-lines-0-and-7", called());
    note("those-functions'-calls", took_dmac);
    sys(K_SetVInterruptHandler, LINE_DMAC, (u32)takes_dmac, 0, 0);
    note("called-with-a-function-for-the-channels'-line", called());
    note("the-function-was-called", took_dmac != 0);
    sys(K_SetVInterruptHandler, LINE_INTC, (u32)takes_intc, 0, 0);
    note("called-with-a-function-for-the-interrupts'-line-too", called());
    note("that-function-was-called", took_intc != 0);

    report("timer");
    for (;;) {
    }
    return 0;
}
