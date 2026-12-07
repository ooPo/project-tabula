// What SetVSyncFlag does: a program gives the kernel two places of its own, and at a vertical
// blank the kernel writes to both. Asked: what's written, whether it's written at every blank
// or at one, and what places of zero do.

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_SetVSyncFlag = 0x73,
};
enum { VBLANK_START = 2 };

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int blanks;

static int on_vblank(int cause) {
    (void)cause;
    ++blanks;
    return 0;
}

// Waits for `wanted` vertical blanks from now, two seconds at most.
static void wait_blanks(int wanted) {
    const u32 start = count_now();
    blanks = 0;
    while (blanks < wanted && count_now() - start < 600000000u) {
    }
}

int main(void) {
    static volatile u32 flag;
    static volatile u64 kept_csr;
    s32 handler;

    handler = sys(K_AddIntcHandler, VBLANK_START, (u32)on_vblank, 0, 0);
    SYS1(K_EnableIntc, VBLANK_START);

    flag = 0x55;
    kept_csr = 0x5555;
    note("set-vsync-flag-returns-as-started", sys(K_SetVSyncFlag, (u32)&flag, (u32)&kept_csr, 0, 0));
    wait_blanks(2);
    note("vsync-flag-after-a-blank", (s32)flag);
    note("vsync-csr-was-written", kept_csr != 0x5555);
    note("vsync-csr-above-its-low-16-bits-as-started", (s32)(kept_csr >> 16));
    flag = 0;
    wait_blanks(2);
    note("vsync-flag-set-again-after-being-cleared", (s32)flag);
    sys(K_SetVSyncFlag, 0, 0, 0, 0);
    flag = 0;
    wait_blanks(2);
    note("vsync-flag-after-places-of-zero", (s32)flag);

    SYS2(K_RemoveIntcHandler, VBLANK_START, handler);
    report("vsync");
    for (;;) {
        SleepThread();
    }
    return 0;
}
