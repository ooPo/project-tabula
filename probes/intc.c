// What the kernel does with a program's interrupt handlers, asked with the start of the
// vertical blank, which comes 60 times a second with nothing done to make it: what adding,
// removing, enabling and disabling return, what a handler is called with and in what state,
// the order two handlers are called in, what a handler's return does to the ones after it,
// and when a thread that a handler's iSignalSema wakes gets to run.
//
// This can stop a console: it's run there with a hand near the reset button.

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_CreateSema = 0x40, K_DeleteSema = 0x41, K_iSignalSema = -0x43,
    K_WaitSema = 0x44,
};
enum { VBLANK_START = 2 };

static volatile int calls_a, calls_b, calls_a_at_wake;
static volatile u32 seen_cause, seen_status, seen_stack;
static volatile int order[4], ordered;  // Which handler ran, for the first calls after a reset
static volatile int b_stops_at, a_missed; // B returns -1 on its call of this number
static volatile int signal_at;            // A signals on its call of this number
static s32 sema;

static int handler_a(int cause) {
    u32 status, marker;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    seen_cause = (u32)cause;
    seen_status = status;
    seen_stack = (u32)&marker;
    if (ordered < 4) {
        order[ordered++] = 1;
    }
    ++calls_a;
    if (calls_a == signal_at) {
        SYS1(K_iSignalSema, sema);
    }
    return 0;
}

static int handler_b(int cause) {
    (void)cause;
    if (ordered < 4) {
        order[ordered++] = 2;
    }
    ++calls_b;
    return calls_b == b_stops_at ? -1 : 0;
}

// Waits for A's next `count` calls, by its semaphore.
static void wait_calls(int count) {
    signal_at = calls_a + count;
    SYS1(K_WaitSema, sema);
}

int main(void) {
    ee_sema_t made = {0};
    s32 a, b, enabled, removed_first, removed_second;
    u32 marker;
    volatile int spin;
    int before;

    made.max_count = 1;
    sema = SYS1(K_CreateSema, &made);

    a = sys(K_AddIntcHandler, VBLANK_START, (u32)handler_a, 0, 0);
    note("add-returns-an-id", a >= 0);
    enabled = SYS1(K_EnableIntc, VBLANK_START);
    note("enable-returns-as-started", enabled);
    note("enable-again-returns", SYS1(K_EnableIntc, VBLANK_START));

    // --- One handler
    signal_at = calls_a + 3;
    SYS1(K_WaitSema, sema);
    calls_a_at_wake = calls_a;
    note("woken-by-the-third-call-after-calls", calls_a_at_wake - (signal_at - 3));
    note("handler-a0", (s32)seen_cause);
    // Status: 0x10 the user-mode bit, 0x02 EXL (in an exception), 0x01 IE, 0x10000 EIE
    note("handler-status-mode-bits", (s32)(seen_status & 0x1001F));
    note("handler-on-this-thread's-stack", seen_stack <= (u32)&marker
                                               && seen_stack > (u32)&marker - 0x1000);
    note("handler-stack-in-kernel-memory", seen_stack >= 0x80000000 || seen_stack < 0x00100000);

    // --- A second, added with 0 for where it goes, then one added with -1
    b = sys(K_AddIntcHandler, VBLANK_START, (u32)handler_b, 0, 0);
    note("add-second-minus-first", b - a);
    ordered = 0;
    wait_calls(2);
    note("added-with-0-order", order[0] * 10 + order[1]); // 21: the new one first
    removed_second = SYS2(K_RemoveIntcHandler, VBLANK_START, b);
    note("remove-returns-as-started", removed_second);
    note("remove-again-returns", SYS2(K_RemoveIntcHandler, VBLANK_START, b));
    before = calls_b;
    wait_calls(2);
    note("removed-handler-calls", calls_b - before);
    b = sys(K_AddIntcHandler, VBLANK_START, (u32)handler_b, (u32)-1, 0);
    note("add-after-remove-minus-first", b - a);
    ordered = 0;
    wait_calls(2);
    note("added-with-minus-1-order", order[0] * 10 + order[1]); // 12: the new one last
    SYS2(K_RemoveIntcHandler, VBLANK_START, b);

    // --- A handler that returns -1, ahead of another: once
    b = sys(K_AddIntcHandler, VBLANK_START, (u32)handler_b, 0, 0);
    wait_calls(1);
    before = calls_a - calls_b;
    b_stops_at = calls_b + 1;
    wait_calls(3);
    a_missed = before - (calls_a - calls_b);
    note("calls-the-later-handler-missed-when-one-returned-minus-1", a_missed);
    SYS2(K_RemoveIntcHandler, VBLANK_START, b);

    // --- Disabled
    wait_calls(1);
    note("disable-returns", SYS1(K_DisableIntc, VBLANK_START));
    note("disable-again-returns", SYS1(K_DisableIntc, VBLANK_START));
    before = calls_a;
    for (spin = 0; spin < 20000000; ++spin) {
    }
    note("calls-while-disabled", calls_a - before);
    note("enable-after-disable-returns", SYS1(K_EnableIntc, VBLANK_START));
    wait_calls(1);
    note("calls-after-enabling-again", calls_a - before >= 1);

    // --- Put back as found
    if (enabled) {
        SYS1(K_DisableIntc, VBLANK_START);
    }
    // What a remove returns goes down by one with each handler gone: how many are left
    removed_first = SYS2(K_RemoveIntcHandler, VBLANK_START, a);
    note("remove-with-one-more-left-returns-more-by", removed_second - removed_first);
    note("remove-never-added-returns", SYS2(K_RemoveIntcHandler, VBLANK_START, 100));
    SYS1(K_DeleteSema, sema);

    report("intc");
    for (;;) {
        SleepThread();
    }
    return 0;
}
