// What the kernel's semaphores do: the numbers they're given, what each call returns for a
// semaphore that's there, one that's gone and one that never was, what a count does at its
// limits, and what happens to threads that wait: whether a signal runs the waiter at once,
// which of two waiters it wakes, and what a waiter is told when its semaphore is deleted.
//
// Numbers a program is given depend on what was made before it, so what a call returns is
// printed less its semaphore's number: 0 is the number itself, and an error is left as it is.

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_StartThread = 0x22, K_ExitDeleteThread = 0x24,
    K_ChangeThreadPriority = 0x29, K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30,
    K_CreateSema = 0x40, K_DeleteSema = 0x41, K_SignalSema = 0x42, K_iSignalSema = -0x43,
    K_WaitSema = 0x44, K_PollSema = 0x45, K_iPollSema = -0x46, K_ReferSemaStatus = 0x47,
    K_iReferSemaStatus = -0x48,
};

extern void* _gp;

static s32 create(int initial, int most) {
    ee_sema_t sema = {0};
    sema.init_count = initial;
    sema.max_count = most;
    return SYS1(K_CreateSema, &sema);
}

// What a call returned, less the semaphore's number if it's a number at all: a call that
// returns its semaphore's number, as most do, gives 0 whatever numbers the loader left free.
static s32 less(s32 returned, s32 id) {
    return returned < 0 ? returned : returned - id;
}

static void status(const char* count, const char* waiting, s32 id) {
    ee_sema_t sema = {-99, -99, -99, -99, 0, 0};
    SYS2(K_ReferSemaStatus, id, &sema);
    note(count, sema.count);
    if (waiting) {
        note(waiting, sema.wait_threads);
    }
}

// --- Threads that wait

static u8 stacks[3][0x1000] __attribute__((aligned(16)));
static s32 waited_on;       // The semaphore the waiters wait on
static int order[8], steps; // Who did what, in the order it happened
static s32 woke_with[3];    // What each waiter's WaitSema returned

static void mark(int who) {
    if (steps < 8) {
        order[steps++] = who;
    }
}

static void waiter(void* which) {
    const int me = (int)(u32)which;
    woke_with[me] = SYS1(K_WaitSema, waited_on);
    mark(10 + me);
    SYS0(K_ExitDeleteThread);
}

static s32 start_waiter(int which, int priority) {
    ee_thread_t thread = {0};
    s32 id;
    thread.func = (void*)waiter;
    thread.stack = stacks[which];
    thread.stack_size = sizeof stacks[which];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    id = SYS1(K_CreateThread, &thread);
    SYS2(K_StartThread, id, which);
    return id;
}

// The steps so far as one number, a digit pair each: 10 to 12 a waiter woke, 1 and up the
// main thread's own marks.
static s32 steps_taken(void) {
    s32 all = 0;
    int i;
    for (i = 0; i < steps; ++i) {
        all = all * 100 + order[i];
    }
    steps = 0;
    return all;
}

int main(void) {
    ee_sema_t sema;
    ee_thread_status_t thread;
    s32 a, b, c, id, made[300];
    int i, count;
    const s32 me = SYS0(K_GetThreadId);

    // --- Numbers
    a = create(0, 1);
    b = create(0, 1);
    note("create-first-id", a);
    note("create-second-minus-first", b - a);

    // --- What a status holds
    sema.count = 7, sema.max_count = 9, sema.init_count = 3, sema.wait_threads = 5;
    sema.attr = 0x1234, sema.option = 0x5678;
    c = SYS1(K_CreateSema, &sema);
    sema.count = sema.max_count = sema.init_count = sema.wait_threads = -99;
    sema.attr = sema.option = 0x7777;
    note("refer-returns", less(SYS2(K_ReferSemaStatus, c, &sema), c));
    note("refer-count", sema.count);
    note("refer-max", sema.max_count);
    note("refer-init", sema.init_count);
    note("refer-waiting", sema.wait_threads);
    note("refer-attr", (s32)sema.attr);
    note("refer-option", (s32)sema.option);
    note("irefer-returns", less(SYS2(K_iReferSemaStatus, c, &sema), c));
    note("delete-returns", less(SYS1(K_DeleteSema, c), c));

    // --- A count at its limits (a: none of 1)
    note("poll-at-zero-returns", less(SYS1(K_PollSema, a), a));
    status("poll-at-zero-count", 0, a);
    note("ipoll-at-zero-returns", less(SYS1(K_iPollSema, a), a));
    note("signal-returns", less(SYS1(K_SignalSema, a), a));
    status("signal-count", 0, a);
    note("signal-at-max-returns", less(SYS1(K_SignalSema, a), a));
    status("signal-at-max-count", 0, a);
    note("isignal-at-max-returns", less(SYS1(K_iSignalSema, a), a));
    note("poll-returns", less(SYS1(K_PollSema, a), a));
    status("poll-count", 0, a);
    note("isignal-returns", less(SYS1(K_iSignalSema, a), a));
    status("isignal-count", 0, a);
    note("wait-with-one-returns", less(SYS1(K_WaitSema, a), a));
    status("wait-with-one-count", 0, a);
    SYS1(K_SignalSema, a);
    note("ipoll-returns", less(SYS1(K_iPollSema, a), a));

    // --- Made with odd counts
    id = create(5, 2);
    note("create-init-over-max-returns-id", id >= 0);
    if (id >= 0) {
        status("create-init-over-max-count", 0, id);
        note("create-init-over-max-signal-returns", less(SYS1(K_SignalSema, id), id));
        SYS1(K_DeleteSema, id);
    }
    id = create(0, 0);
    note("create-max-zero-returns-id", id >= 0);
    if (id >= 0) {
        note("create-max-zero-signal-returns", less(SYS1(K_SignalSema, id), id));
        status("create-max-zero-count", 0, id);
        SYS1(K_DeleteSema, id);
    }
    id = create(-1, 1);
    note("create-init-negative-returns-id", id >= 0);
    if (id >= 0) {
        status("create-init-negative-count", 0, id);
        SYS1(K_DeleteSema, id);
    } else {
        note("create-init-negative-returns", id);
    }

    // --- One that's gone, and ones that never were
    note("delete-b-returns", less(SYS1(K_DeleteSema, b), b));
    note("delete-again-returns", less(SYS1(K_DeleteSema, b), b));
    note("signal-deleted-returns", less(SYS1(K_SignalSema, b), b));
    note("poll-deleted-returns", less(SYS1(K_PollSema, b), b));
    note("wait-deleted-returns", less(SYS1(K_WaitSema, b), b));
    note("refer-deleted-returns", less(SYS2(K_ReferSemaStatus, b, &sema), b));
    note("signal-minus-one-returns", SYS1(K_SignalSema, -1));
    note("poll-minus-one-returns", SYS1(K_PollSema, -1));
    note("refer-minus-one-returns", SYS2(K_ReferSemaStatus, -1, &sema));
    note("delete-minus-one-returns", SYS1(K_DeleteSema, -1));
    note("signal-256-returns", SYS1(K_SignalSema, 256));
    note("signal-100000-returns", SYS1(K_SignalSema, 100000));
    note("delete-100000-returns", SYS1(K_DeleteSema, 100000));

    // --- A number used again
    id = create(0, 1);
    note("create-after-delete-minus-deleted", id - b);
    SYS1(K_DeleteSema, id);

    // --- How many there can be
    for (count = 0; count < 300; ++count) {
        made[count] = create(0, 1);
        if (made[count] < 0) {
            break;
        }
    }
    note("create-until-refused-made", count);
    note("create-refused-returns", count < 300 ? made[count] : 0);
    note("create-numbers-run-on", count > 0 && made[count - 1] - made[0] == count - 1);
    for (i = 0; i < count; ++i) {
        SYS1(K_DeleteSema, made[i]);
    }

    // --- Threads that wait. This thread goes to priority 64, and waiters are above it.
    SYS2(K_ReferThreadStatus, me, &thread);
    note("main-priority-as-started", thread.current_priority);
    SYS2(K_ChangeThreadPriority, me, 64);

    // A signal with a waiter above: does the waiter run before the signal returns?
    waited_on = create(0, 8);
    id = start_waiter(0, 32);
    mark(1); // The waiter has run as far as its wait, or hasn't run
    status("one-waiter-count", "one-waiter-waiting", waited_on);
    SYS2(K_ReferThreadStatus, id, &thread);
    note("one-waiter-thread-status", thread.status);
    note("one-waiter-thread-wait-type", (s32)thread.waitType);
    note("one-waiter-thread-wait-id-is-the-sema", (s32)thread.waitId == waited_on);
    note("signal-one-waiter-returns", less(SYS1(K_SignalSema, waited_on), waited_on));
    mark(2);
    note("signal-one-waiter-steps", steps_taken()); // 1, 10, 2 if the waiter ran first
    note("signal-one-waiter-woke-with", less(woke_with[0], waited_on));
    status("signal-one-waiter-count", "signal-one-waiter-waiting", waited_on);

    // Two waiters, the lower priority first in line: which does a signal wake?
    start_waiter(1, 40);
    start_waiter(2, 32);
    status("two-waiters-count", "two-waiters-waiting", waited_on);
    SYS1(K_SignalSema, waited_on);
    mark(1);
    SYS1(K_SignalSema, waited_on);
    mark(2);
    note("signal-two-waiters-steps", steps_taken()); // 11, 1, 12, 2 if first come, first woken
    status("signal-two-waiters-count", "signal-two-waiters-waiting", waited_on);

    // A waiter whose semaphore is deleted.
    woke_with[0] = -99;
    start_waiter(0, 32);
    note("delete-with-waiter-returns", less(SYS1(K_DeleteSema, waited_on), waited_on));
    mark(1);
    note("delete-with-waiter-steps", steps_taken()); // 10, 1 if the waiter ran first
    note("delete-with-waiter-woke-with", woke_with[0]);

    SYS1(K_DeleteSema, a);
    report("sema");
    SleepThread();
    return 0;
}
