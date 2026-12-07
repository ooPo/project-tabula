// More of what the kernel's threads do, after probes/thread.c: threads of the same priority,
// suspending and resuming, terminating, and wakeups kept past one.
//
// This thread goes to priority 64. A smaller number runs first. What a call returns is printed
// less the thread's number where it's a number at all.

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_ExitDeleteThread = 0x24, K_TerminateThread = 0x25, K_ChangeThreadPriority = 0x29,
    K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30, K_SleepThread = 0x32,
    K_WakeupThread = 0x33, K_CancelWakeupThread = 0x35, K_SuspendThread = 0x37,
    K_ResumeThread = 0x39, K_CreateSema = 0x40, K_DeleteSema = 0x41, K_SignalSema = 0x42,
    K_WaitSema = 0x44, K_ReferSemaStatus = 0x47,
};

extern void* _gp;

static s32 less(s32 returned, s32 id) {
    return returned < 0 ? returned : returned - id;
}

static u8 stacks[4][0x1000] __attribute__((aligned(16)));
static int order[8], steps;
static s32 me, sema;

static void mark(int who) {
    if (steps < 8) {
        order[steps++] = who;
    }
}

static s32 steps_taken(void) {
    s32 all = 0;
    int i;
    for (i = 0; i < steps; ++i) {
        all = all * 100 + order[i];
    }
    steps = 0;
    return all;
}

static void runs(void* argument) {
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

static void waits(void* argument) {
    SYS1(K_WaitSema, sema);
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

static void wakes_three_times(void* argument) {
    (void)argument;
    SYS1(K_WakeupThread, me);
    SYS1(K_WakeupThread, me);
    SYS1(K_WakeupThread, me);
    SYS0(K_ExitDeleteThread);
}

static s32 make(void (*function)(void*), int stack, int priority) {
    ee_thread_t thread = {0};
    thread.func = (void*)function;
    thread.stack = stacks[stack];
    thread.stack_size = sizeof stacks[stack];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    return SYS1(K_CreateThread, &thread);
}

static s32 status_of(s32 id) {
    ee_thread_status_t status;
    status.status = -99;
    SYS2(K_ReferThreadStatus, id, &status);
    return status.status;
}

// Lets every ready thread below this one run, and comes back.
static void give_way(void) {
    SYS2(K_ChangeThreadPriority, me, 100);
    SYS2(K_ChangeThreadPriority, me, 64);
}

int main(void) {
    ee_sema_t made = {0};
    ee_thread_status_t status;
    s32 a, b;

    me = SYS0(K_GetThreadId);
    SYS2(K_ChangeThreadPriority, me, 64);
    made.max_count = 8;
    sema = SYS1(K_CreateSema, &made);

    // --- Two of the same priority, below: the order they run in
    a = make(runs, 0, 80);
    b = make(runs, 1, 80);
    SYS2(K_StartThread, a, 11);
    SYS2(K_StartThread, b, 12);
    give_way();
    note("same-priority-below-steps", steps_taken()); // 1112: first started, first run

    // --- One of this thread's own priority
    a = make(runs, 0, 64);
    SYS2(K_StartThread, a, 11);
    mark(1);
    note("same-priority-as-self-steps", steps_taken()); // 1 alone if it waits its turn
    SYS2(K_ChangeThreadPriority, me, 64);
    mark(2);
    note("own-priority-set-again-steps", steps_taken()); // 11, 2 if that gave it the turn
    give_way();
    steps_taken();

    // --- Suspending a ready thread
    a = make(runs, 0, 80);
    SYS2(K_StartThread, a, 11);
    note("suspend-ready-returns", less(SYS1(K_SuspendThread, a), a));
    note("suspended-ready-status", status_of(a));
    note("suspend-again-returns", less(SYS1(K_SuspendThread, a), a));
    give_way();
    mark(1);
    note("suspended-ready-steps", steps_taken()); // 1 alone: it didn't run
    note("resume-returns", less(SYS1(K_ResumeThread, a), a));
    note("resumed-status", status_of(a));
    note("resume-again-returns", less(SYS1(K_ResumeThread, a), a));
    give_way();
    note("resumed-steps", steps_taken()); // 11

    // --- Suspending a waiting thread
    a = make(waits, 0, 32);
    SYS2(K_StartThread, a, 11);
    note("suspend-waiting-returns", less(SYS1(K_SuspendThread, a), a));
    note("suspended-waiting-status", status_of(a));
    SYS1(K_SignalSema, sema);
    mark(1);
    note("signalled-while-suspended-status", status_of(a));
    SYS2(K_ReferSemaStatus, sema, &made);
    note("signalled-while-suspended-sema-count", made.count);
    note("resume-signalled-returns", less(SYS1(K_ResumeThread, a), a));
    mark(2);
    note("suspended-waiting-steps", steps_taken()); // 1, 11, 2: it ran at the resume

    // --- Terminating
    a = make(runs, 0, 80);
    SYS2(K_StartThread, a, 11);
    note("terminate-ready-returns", less(SYS1(K_TerminateThread, a), a));
    note("terminated-status", status_of(a));
    note("terminate-again-returns", SYS1(K_TerminateThread, a));
    give_way();
    note("terminated-steps", steps_taken()); // none: 0
    note("start-terminated-returns", less(SYS2(K_StartThread, a, 13), a));
    give_way();
    note("started-again-steps", steps_taken()); // 13

    a = make(waits, 0, 32);
    SYS2(K_StartThread, a, 11);
    note("terminate-waiting-returns", less(SYS1(K_TerminateThread, a), a));
    note("terminated-waiting-status", status_of(a));
    SYS2(K_ReferSemaStatus, sema, &made);
    note("terminated-waiting-sema-waiting", made.wait_threads);
    note("delete-terminated-returns", less(SYS1(K_DeleteThread, a), a));
    note("terminate-self-returns", SYS1(K_TerminateThread, me));
    note("terminate-1000-returns", SYS1(K_TerminateThread, 1000));
    note("suspend-1000-returns", SYS1(K_SuspendThread, 1000));
    note("resume-1000-returns", SYS1(K_ResumeThread, 1000));
    note("resume-self-returns", SYS1(K_ResumeThread, me));

    // --- Wakeups kept past one
    a = make(wakes_three_times, 0, 32);
    SYS2(K_StartThread, a, 0);
    SYS2(K_ReferThreadStatus, me, &status);
    note("three-wakeups-kept", (s32)status.wakeupCount);
    SYS0(K_SleepThread);
    SYS2(K_ReferThreadStatus, me, &status);
    note("after-one-sleep-kept", (s32)status.wakeupCount);
    note("cancel-returns", SYS1(K_CancelWakeupThread, me));

    SYS1(K_DeleteSema, sema);
    report("thread2");
    for (;;) {
        SleepThread();
    }
    return 0;
}
