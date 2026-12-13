// What `$gp` an interrupt handler runs with: the register a program's code finds its small
// data by. Asked with the start of the vertical blank. The handler is added while `$gp`
// holds one marker, and called while the program runs with its own `$gp`, while it runs
// with a second marker there, and while it waits on a semaphore so that no thread of its
// own is running. Each time the handler says which of them it found.
//
// Not for a console yet: its record is Sony's kernel run in the emulator (scripts/probe).
// The program is built so that none of its code uses `$gp`, and holds the markers only
// across its own loops and calls made by number.

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_CreateSema = 0x40, K_iSignalSema = -0x43, K_WaitSema = 0x44,
};
enum { VBLANK_START = 2, WHEN_ADDED = 0x00123450, WHILE_RUNNING = 0x00567890 };

static volatile u32 seen;
static volatile int calls, signal_at;
static s32 sema;

static int handler(int cause) {
    u32 gp;
    (void)cause;
    __asm__ volatile("move %0, $28" : "=r"(gp));
    seen = gp;
    ++calls;
    if (calls == signal_at) {
        SYS1(K_iSignalSema, sema);
    }
    return 0;
}

static u32 get_gp(void) {
    u32 gp;
    __asm__ volatile("move %0, $28" : "=r"(gp));
    return gp;
}

static void set_gp(u32 gp) {
    __asm__ volatile("move $28, %0" : : "r"(gp));
}

// 1 the program's own, 2 what it was when the handler was added, 3 what the running thread
// had, 0 nothing, 8 another address in the kernel's memory, 9 anything else.
static s32 which(u32 gp, u32 own) {
    return gp == own ? 1 : gp == WHEN_ADDED ? 2 : gp == WHILE_RUNNING ? 3 : gp == 0 ? 0
           : gp >= 0x80000000 ? 8 : 9;
}

static void next_call(void) {
    const int before = calls;
    while (calls == before) {
    }
}

int main(void) {
    ee_sema_t made = {0};
    const u32 own = get_gp();
    made.max_count = 1;
    sema = SYS1(K_CreateSema, &made);

    set_gp(WHEN_ADDED);
    const s32 id = sys(K_AddIntcHandler, VBLANK_START, (u32)handler, 0, 0);
    set_gp(own);
    const s32 enabled = SYS1(K_EnableIntc, VBLANK_START);

    next_call();
    const u32 running = seen;
    set_gp(WHILE_RUNNING);
    next_call();
    const u32 marked = seen;
    set_gp(own);
    signal_at = calls + 2;
    SYS1(K_WaitSema, sema);
    const u32 waiting = seen;

    if (enabled) {
        SYS1(K_DisableIntc, VBLANK_START);
    }
    SYS2(K_RemoveIntcHandler, VBLANK_START, id);
    note("the-program's-own-is-set", own != 0);
    note("handler's-gp-while-the-program-runs", which(running, own));
    note("handler's-gp-while-it-runs-with-another", which(marked, own));
    note("handler's-gp-while-it-waits", which(waiting, own));
    report("handlergp");
    for (;;) {
        SleepThread();
    }
    return 0;
}
