// The four calls PS2SDK names for event flags, 0x50 to 0x53, asked of Sony's: under BIOS 2.00
// each takes nothing and returns how many of something the kernel has in use: threads,
// semaphores, alarms of the kernel's own, and handlers for interrupts and DMA channels
// (experiments/2026-12-30/counts has how that was come by). How many there are to begin with
// is the surroundings', so each is noted as how far it moved.
//
// The third isn't moved here: an alarm of Sony's own, set in a program whose library has put
// its alarms in their place, stops the machine when it comes due
// (experiments/2026-12-30/ownalarm).
//
// Measured: its record is an SCPH-70011's, 2026-12-31, where the calls answered as in the
// emulator.

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_AddDmacHandler = 0x12,
    K_RemoveDmacHandler = 0x13, K_CreateThread = 0x20, K_DeleteThread = 0x21,
    K_StartThread = 0x22, K_TerminateThread = 0x25, K_CreateSema = 0x40, K_DeleteSema = 0x41,
    K_Threads = 0x50, K_Semaphores = 0x51, K_OwnAlarms = 0x52, K_Handlers = 0x53,
    K_DisableIntcHandler = 0x5D, K_SetAlarm = 0xFC, K_ReleaseAlarm = 0xFE,
};
enum { TIMER2 = 11, FROM_SCRATCHPAD = 8 };

extern void* _gp;

static void runs(void* given) {
    (void)given;
}
static int nothing(int cause) {
    (void)cause;
    return 0;
}
static void rings(s32 id, u16 time, void* argument) {
    (void)id, (void)time, (void)argument;
}

int main(void) {
    static u8 stack[0x1000] __attribute__((aligned(16)));
    ee_thread_t thread = {0};
    ee_sema_t semaphore = {0};
    s32 threads, semaphores, alarms, handlers, id, sema, on_line, on_channel, alarm;

    threads = SYS0(K_Threads);
    semaphores = SYS0(K_Semaphores);
    alarms = SYS0(K_OwnAlarms);
    handlers = SYS0(K_Handlers);
    note("threads-to-begin-with-above-0", threads > 0);
    note("own-alarms-to-begin-with", alarms);
    note("threads-given-arguments-moved", sys(K_Threads, 1, 2, 3, 4) - threads);

    thread.func = runs;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 100;
    id = SYS1(K_CreateThread, &thread);
    note("threads-with-one-made", SYS0(K_Threads) - threads);
    SYS2(K_StartThread, id, 0);
    note("threads-with-it-started", SYS0(K_Threads) - threads);
    SYS1(K_TerminateThread, id);
    note("threads-with-it-ended", SYS0(K_Threads) - threads);
    SYS1(K_DeleteThread, id);
    note("threads-with-it-deleted", SYS0(K_Threads) - threads);

    semaphore.max_count = 1;
    sema = SYS1(K_CreateSema, &semaphore);
    note("semaphores-with-one-made", SYS0(K_Semaphores) - semaphores);
    SYS1(K_DeleteSema, sema);
    note("semaphores-with-it-deleted", SYS0(K_Semaphores) - semaphores);

    on_line = sys(K_AddIntcHandler, TIMER2, (u32)nothing, 0, 0);
    note("handlers-with-an-interrupt's-added", SYS0(K_Handlers) - handlers);
    on_channel = sys(K_AddDmacHandler, FROM_SCRATCHPAD, (u32)nothing, 0, 0);
    note("handlers-with-a-channel's-added-too", SYS0(K_Handlers) - handlers);
    SYS1(K_DisableIntcHandler, on_line);
    note("handlers-with-one-turned-off", SYS0(K_Handlers) - handlers);
    SYS2(K_RemoveIntcHandler, TIMER2, on_line);
    SYS2(K_RemoveDmacHandler, FROM_SCRATCHPAD, on_channel);
    note("handlers-with-both-removed", SYS0(K_Handlers) - handlers);

    alarm = sys(K_SetAlarm, 60000, (u32)rings, 0, 0); // The library's kind, as programs have
    note("own-alarms-with-a-library's-alarm-set", SYS0(K_OwnAlarms) - alarms);
    note("handlers-with-a-library's-alarm-set", SYS0(K_Handlers) - handlers);
    SYS1(K_ReleaseAlarm, alarm);

    note("threads-at-the-end", SYS0(K_Threads) - threads);
    note("semaphores-at-the-end", SYS0(K_Semaphores) - semaphores);
    report("counts");
    for (;;) {
        SleepThread();
    }
    return 0;
}
