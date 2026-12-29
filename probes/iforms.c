// What the forms of four calls made with interrupts off answer: iDisableIntc and iEnableIntc,
// iDisableDmac and iEnableDmac, iReferThreadStatus, and iWakeupThread of a thread that isn't
// asleep, with iCancelWakeupThread after it. A program's library makes them from an
// interrupt handler, by the negative of the call's number. Each is asked twice over: as a
// thread makes a call, and from a handler for the start of the vertical blank.
//
// The interrupt turned off and on is the vertical blank's end, and the channel is the one to
// the scratchpad, with no transfer made: both are left as they were found. Each is given a
// handler that does nothing first: Sony's kernel stops at an interrupt that comes with none
// ("INTC(3) Handler does not exist", docs/discoveries.md).

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_AddDmacHandler = 0x12,
    K_RemoveDmacHandler = 0x13, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_EnableDmac = 0x16, K_DisableDmac = 0x17, K_iEnableIntc = -0x1A,
    K_iDisableIntc = -0x1B, K_iEnableDmac = -0x1C, K_iDisableDmac = -0x1D,
    K_CreateThread = 0x20, K_DeleteThread = 0x21, K_GetThreadId = 0x2F,
    K_ReferThreadStatus = 0x30, K_iReferThreadStatus = -0x31, K_CreateSema = 0x40,
    K_DeleteSema = 0x41, K_iSignalSema = -0x43, K_WaitSema = 0x44,
    K_StartThread = 0x22, K_TerminateThread = 0x25, K_iWakeupThread = -0x34,
    K_iCancelWakeupThread = -0x36, K_SuspendThread = 0x37,
};
enum { VBLANK_START = 2, VBLANK_END = 3, TO_SCRATCHPAD = 8 };

extern void* _gp;

struct Asked {
    s32 disable, disable_again, enable, enable_again;          // The interrupt
    s32 channel_off, channel_off_again, channel_on, channel_on_again;
    s32 refer, status, refer_zero, zero_status, refer_made, made_status, refer_deleted;
    s32 wake, wake_again, wakeups, cancel, cancel_again, wake_made, wake_deleted, wake_none;
};
static volatile struct Asked as_thread, in_handler;
static volatile int ask_now;
static s32 sema, me, made, deleted, held;
static u8 held_stack[4096] __attribute__((aligned(16)));
static u8 stack[4096] __attribute__((aligned(16)));

static void asks(volatile struct Asked* to) {
    ee_thread_status_t status;
    to->disable = SYS1(K_iDisableIntc, VBLANK_END);
    to->disable_again = SYS1(K_iDisableIntc, VBLANK_END);
    to->enable = SYS1(K_iEnableIntc, VBLANK_END);
    to->enable_again = SYS1(K_iEnableIntc, VBLANK_END);
    to->channel_off = SYS1(K_iDisableDmac, TO_SCRATCHPAD);
    to->channel_off_again = SYS1(K_iDisableDmac, TO_SCRATCHPAD);
    to->channel_on = SYS1(K_iEnableDmac, TO_SCRATCHPAD);
    to->channel_on_again = SYS1(K_iEnableDmac, TO_SCRATCHPAD);
    status.status = -99;
    to->refer = SYS2(K_iReferThreadStatus, me, &status);
    to->status = status.status;
    status.status = -99;
    to->refer_zero = SYS2(K_iReferThreadStatus, 0, &status);
    to->zero_status = status.status;
    status.status = -99;
    to->refer_made = SYS2(K_iReferThreadStatus, made, &status);
    to->made_status = status.status;
    to->refer_deleted = SYS2(K_iReferThreadStatus, deleted, &status);
    // A thread started and suspended isn't asleep: its wake-ups are counted
    to->wake = SYS1(K_iWakeupThread, held) == held;
    to->wake_again = SYS1(K_iWakeupThread, held) == held;
    status.wakeupCount = -99;
    SYS2(K_iReferThreadStatus, held, &status);
    to->wakeups = status.wakeupCount;
    to->cancel = SYS1(K_iCancelWakeupThread, held);
    to->cancel_again = SYS1(K_iCancelWakeupThread, held);
    to->wake_made = SYS1(K_iWakeupThread, made);
    to->wake_deleted = SYS1(K_iWakeupThread, deleted);
    to->wake_none = SYS1(K_iWakeupThread, 1000);
}

static int handler(int cause) {
    (void)cause;
    if (ask_now) {
        ask_now = 0;
        asks(&in_handler);
        SYS1(K_iSignalSema, sema);
    }
    return 0;
}

static int nothing(int cause) {
    (void)cause;
    return 0;
}

static void runs(void* given) {
    (void)given;
}

static void notes(const char* where, const volatile struct Asked* asked) {
    static char names[48][64];
    static int named;
    const char* cases[] = {
        "idisable-intc-returns", "idisable-intc-again-returns", "ienable-intc-returns",
        "ienable-intc-again-returns", "idisable-dmac-returns", "idisable-dmac-again-returns",
        "ienable-dmac-returns", "ienable-dmac-again-returns", "irefer-own-thread-returns",
        "irefer-own-thread-status", "irefer-zero-returns", "irefer-zero-status",
        "irefer-a-thread-not-started-returns", "irefer-a-thread-not-started-status",
        "irefer-a-deleted-thread-returns", "iwakeup-a-suspended-thread-returns-its-number",
        "iwakeup-it-again-returns-its-number", "its-wakeups-counted", "icancel-wakeup-returns",
        "icancel-wakeup-again-returns", "iwakeup-a-thread-not-started-returns",
        "iwakeup-a-deleted-thread-returns", "iwakeup-thread-1000-returns",
    };
    const s32 values[] = {
        asked->disable, asked->disable_again, asked->enable, asked->enable_again,
        asked->channel_off, asked->channel_off_again, asked->channel_on, asked->channel_on_again,
        asked->refer, asked->status, asked->refer_zero, asked->zero_status,
        asked->refer_made, asked->made_status, asked->refer_deleted,
        asked->wake, asked->wake_again, asked->wakeups, asked->cancel, asked->cancel_again,
        asked->wake_made, asked->wake_deleted, asked->wake_none,
    };
    for (unsigned i = 0; i < sizeof values / sizeof values[0]; ++i) {
        snprintf(names[named], sizeof names[named], "%s-%s", where, cases[i]);
        note(names[named++], values[i]);
    }
}

int main(void) {
    ee_sema_t semaphore = {0};
    ee_thread_t thread = {0};
    s32 id, for_end, for_channel, interrupt_was_off, channel_was_off, start_was_off;

    me = SYS0(K_GetThreadId);
    semaphore.max_count = 1;
    sema = SYS1(K_CreateSema, &semaphore);
    thread.func = runs;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 32;
    made = SYS1(K_CreateThread, &thread);
    deleted = SYS1(K_CreateThread, &thread);
    SYS1(K_DeleteThread, deleted);
    thread.stack = held_stack;
    held = SYS1(K_CreateThread, &thread);
    SYS2(K_StartThread, held, 0); // Of a lower priority than this one's: it doesn't run
    SYS1(K_SuspendThread, held);

    // Both on to begin with, and noted if that changed them
    for_end = sys(K_AddIntcHandler, VBLANK_END, (u32)nothing, 0, 0);
    for_channel = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)nothing, 0, 0);
    interrupt_was_off = SYS1(K_EnableIntc, VBLANK_END);
    channel_was_off = SYS1(K_EnableDmac, TO_SCRATCHPAD);

    asks(&as_thread);
    notes("from-a-thread", &as_thread);

    id = sys(K_AddIntcHandler, VBLANK_START, (u32)handler, 0, 0);
    start_was_off = SYS1(K_EnableIntc, VBLANK_START);
    ask_now = 1;
    SYS1(K_WaitSema, sema);
    notes("from-a-handler", &in_handler);
    // The interrupt and the channel, after a handler turned each off and on
    note("enable-intc-after-the-handler-returns", SYS1(K_EnableIntc, VBLANK_END));
    note("enable-dmac-after-the-handler-returns", SYS1(K_EnableDmac, TO_SCRATCHPAD));

    if (start_was_off) {
        SYS1(K_DisableIntc, VBLANK_START);
    }
    SYS2(K_RemoveIntcHandler, VBLANK_START, id);
    if (interrupt_was_off) {
        SYS1(K_DisableIntc, VBLANK_END);
    }
    if (channel_was_off) {
        SYS1(K_DisableDmac, TO_SCRATCHPAD);
    }
    SYS2(K_RemoveIntcHandler, VBLANK_END, for_end);
    SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, for_channel);
    SYS1(K_DeleteThread, made);
    SYS1(K_TerminateThread, held);
    SYS1(K_DeleteThread, held);
    SYS1(K_DeleteSema, sema);
    report("iforms");
    for (;;) {
        SleepThread();
    }
    return 0;
}
