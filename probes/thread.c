// What the kernel's threads do, as far as the calls the probes themselves make and a few more
// to see them by: what a thread is before it's started, when a started thread first runs,
// what a change of priority does and returns, and sleeping and waking.
//
// This thread goes to priority 64. A thread made "above" has 32 and one "below" has 80: a
// smaller number runs first. What a call returns is printed less the thread's number where
// it's a number at all, as the numbers depend on the loader (probes/sema.c).

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_ExitDeleteThread = 0x24, K_ChangeThreadPriority = 0x29, K_GetThreadId = 0x2F,
    K_ReferThreadStatus = 0x30, K_SleepThread = 0x32, K_WakeupThread = 0x33,
    K_CancelWakeupThread = 0x35,
};

extern void* _gp;

static s32 less(s32 returned, s32 id) {
    return returned < 0 ? returned : returned - id;
}

static u8 stacks[4][0x1000] __attribute__((aligned(16)));
static int order[8], steps;
static s32 me;
static s32 argument_seen = -99, wake_returned = -99;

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

// Marks that it ran, with its argument as the mark, and ends.
static void runs(void* argument) {
    argument_seen = (s32)(u32)argument;
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

// Marks that it ran, wakes the first thread, and ends.
static void wakes(void* argument) {
    mark((int)(u32)argument);
    wake_returned = SYS1(K_WakeupThread, me);
    SYS0(K_ExitDeleteThread);
}

static s32 make(void (*function)(void*), int stack, int priority) {
    ee_thread_t thread = {0};
    thread.func = (void*)function;
    thread.stack = stacks[stack];
    thread.stack_size = sizeof stacks[stack];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    thread.attr = 0x55;
    thread.option = 0x66;
    return SYS1(K_CreateThread, &thread);
}

int main(void) {
    ee_thread_status_t status;
    s32 id, other, made[300];
    int i, count;

    me = SYS0(K_GetThreadId);
    note("first-thread-id", me);
    SYS2(K_ReferThreadStatus, me, &status);
    note("first-thread-status", status.status);
    note("first-thread-priority-as-started", status.current_priority);
    note("refer-self-returns", SYS2(K_ReferThreadStatus, me, &status));
    note("refer-zero-returns-status-of-self",
         SYS2(K_ReferThreadStatus, 0, &status) >= 0 && status.status == 1);
    note("change-own-priority-to-64-returns", SYS2(K_ChangeThreadPriority, me, 64));

    // --- A thread before it's started
    id = make(runs, 0, 32);
    other = make(runs, 1, 32);
    note("create-second-minus-first", other - id);
    note("refer-created-returns", SYS2(K_ReferThreadStatus, id, &status));
    note("created-status", status.status);
    note("created-function-as-given", status.func == (void*)runs);
    note("created-stack-as-given", status.stack == (void*)stacks[0]);
    note("created-stack-size", status.stack_size);
    note("created-gp-as-given", status.gp_reg == (void*)&_gp);
    note("created-initial-priority", status.initial_priority);
    note("created-current-priority", status.current_priority);
    note("created-attr", (s32)status.attr);
    note("created-option", (s32)status.option);
    note("created-wait-type", (s32)status.waitType);
    note("created-wakeup-count", (s32)status.wakeupCount);
    note("delete-created-returns", less(SYS1(K_DeleteThread, other), other));
    status.status = -99;
    note("refer-deleted-returns", SYS2(K_ReferThreadStatus, other, &status));
    note("refer-deleted-status", status.status);
    note("start-deleted-returns", SYS2(K_StartThread, other, 0));

    // --- Starting one above: does it run before the start returns?
    note("start-above-returns", less(SYS2(K_StartThread, id, 7), id));
    mark(1);
    note("start-above-steps", steps_taken()); // 7, 1 if it ran first
    note("start-above-argument-seen", argument_seen);
    status.status = -99;
    note("refer-ended-returns", SYS2(K_ReferThreadStatus, id, &status));
    note("refer-ended-status", status.status);

    // --- Starting one below, and raising it
    id = make(runs, 0, 80);
    note("start-below-returns", less(SYS2(K_StartThread, id, 8), id));
    mark(1);
    note("start-below-steps", steps_taken()); // 1 alone if it hasn't run
    SYS2(K_ReferThreadStatus, id, &status);
    note("started-below-status", status.status);
    note("start-again-returns", SYS2(K_StartThread, id, 9));
    note("raise-other-returns", SYS2(K_ChangeThreadPriority, id, 32));
    mark(2);
    note("raise-other-steps", steps_taken()); // 8, 2 if it ran at once

    // --- Lowering this thread under one that's ready
    id = make(runs, 0, 80);
    SYS2(K_StartThread, id, 8);
    note("lower-self-returns", SYS2(K_ChangeThreadPriority, me, 100));
    mark(1);
    note("lower-self-steps", steps_taken()); // 8, 1 if the other ran at once
    note("restore-self-returns", SYS2(K_ChangeThreadPriority, me, 64));

    // --- Sleeping, woken by a thread below
    id = make(wakes, 0, 80);
    SYS2(K_StartThread, id, 20);
    mark(1);
    note("sleep-returns", less(SYS0(K_SleepThread), me));
    mark(2);
    note("sleep-steps", steps_taken()); // 1, 20, 2: it slept until the other ran
    SYS2(K_ReferThreadStatus, me, &status);
    note("after-sleep-wakeup-count", (s32)status.wakeupCount);

    // --- Woken while awake, by a thread above, then sleeping. A thread below stands by to wake
    // this one if it sleeps after all.
    wake_returned = -99;
    id = make(wakes, 1, 32);
    SYS2(K_StartThread, id, 21);
    note("wake-while-awake-returns", less(wake_returned, me));
    SYS2(K_ReferThreadStatus, me, &status);
    note("wake-while-awake-wakeup-count", (s32)status.wakeupCount);
    other = make(wakes, 2, 80);
    SYS2(K_StartThread, other, 22);
    steps_taken();
    mark(1);
    note("sleep-with-a-wakeup-kept-returns", less(SYS0(K_SleepThread), me));
    mark(2);
    note("sleep-with-a-wakeup-kept-steps", steps_taken()); // 1, 2 if it didn't sleep
    SYS2(K_ReferThreadStatus, me, &status);
    note("after-kept-wakeup-count", (s32)status.wakeupCount);

    // Let the threads below finish, which wakes this one once more, and take that back.
    SYS2(K_ChangeThreadPriority, me, 100);
    SYS2(K_ChangeThreadPriority, me, 64);
    steps_taken();
    SYS2(K_ReferThreadStatus, me, &status);
    note("wakeups-kept-before-cancel", (s32)status.wakeupCount);
    note("cancel-wakeup-returns", SYS1(K_CancelWakeupThread, me));
    SYS2(K_ReferThreadStatus, me, &status);
    note("wakeups-kept-after-cancel", (s32)status.wakeupCount);

    // --- Threads that never were
    note("start-minus-one-returns", SYS2(K_StartThread, -1, 0));
    note("start-1000-returns", SYS2(K_StartThread, 1000, 0));
    note("refer-1000-returns", SYS2(K_ReferThreadStatus, 1000, &status));
    note("wakeup-1000-returns", SYS1(K_WakeupThread, 1000));
    note("change-priority-1000-returns", SYS2(K_ChangeThreadPriority, 1000, 5));
    note("delete-1000-returns", SYS1(K_DeleteThread, 1000));
    note("delete-self-returns", SYS1(K_DeleteThread, me));

    // --- How many there can be, none of them started
    for (count = 0; count < 300; ++count) {
        made[count] = make(runs, 3, 80);
        if (made[count] < 0) {
            break;
        }
    }
    note("create-until-refused-made", count);
    note("create-refused-returns", count < 300 ? made[count] : 0);
    note("create-last-minus-first-less-made", count > 0 ? made[count - 1] - made[0] - count : 0);
    for (i = 0; i < count; ++i) {
        SYS1(K_DeleteThread, made[i]);
    }
    id = make(runs, 3, 80);
    note("create-after-deletes-minus-first-of-them", id - made[0]);
    SYS1(K_DeleteThread, id);

    report("thread");
    for (;;) {
        SleepThread();
    }
    return 0;
}
