// What Tabula's kernel had to choose without a console's answer (docs/ee-kernel/kernel.md),
// asked: what a thread's registers hold when it first runs, how thread numbers are given
// again once all have been used, calls made on threads in states the other probes left out,
// and the forms of two calls made with interrupts off from a thread, with a thread above
// waiting.
//
// This thread goes to priority 64. A smaller number runs first.

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_ExitDeleteThread = 0x24, K_TerminateThread = 0x25, K_ChangeThreadPriority = 0x29,
    K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30, K_SleepThread = 0x32,
    K_WakeupThread = 0x33, K_iWakeupThread = -0x34, K_SuspendThread = 0x37,
    K_ResumeThread = 0x39, K_CreateSema = 0x40, K_DeleteSema = 0x41, K_SignalSema = 0x42,
    K_iSignalSema = -0x43, K_WaitSema = 0x44, K_ReferSemaStatus = 0x47,
};

extern void* _gp;

static s32 less(s32 returned, s32 id) {
    return returned < 0 ? returned : returned - id;
}

static u8 stacks[4][0x1000] __attribute__((aligned(16)));
static int order[8], steps;
static s32 me, sema, suspend_self_returned = -99;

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

// A thread's first instructions: its registers as the kernel started it, then its end.
u32 started_with[5]; // $sp, $ra, $gp, $a0, Status
void looks(void*);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl looks\nlooks:\n"
    "lui $8, %hi(started_with)\n"
    "addiu $8, $8, %lo(started_with)\n"
    "sw $29, 0($8)\n"
    "sw $31, 4($8)\n"
    "sw $28, 8($8)\n"
    "sw $4, 12($8)\n"
    "mfc0 $9, $12\n"
    "sw $9, 16($8)\n"
    "addiu $3, $0, 0x24\n"
    "syscall\n"
    "nop\n.set pop\n");

static void runs(void* argument) {
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

static void waits(void* argument) {
    SYS1(K_WaitSema, sema);
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

static void sleeps(void* argument) {
    SYS0(K_SleepThread);
    mark((int)(u32)argument);
    SYS0(K_ExitDeleteThread);
}

static void suspends_itself(void* argument) {
    mark((int)(u32)argument);
    suspend_self_returned = SYS1(K_SuspendThread, SYS0(K_GetThreadId));
    mark((int)(u32)argument + 1);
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

static void give_way(void) {
    SYS2(K_ChangeThreadPriority, me, 100);
    SYS2(K_ChangeThreadPriority, me, 64);
}

int main(void) {
    ee_sema_t made = {0};
    ee_thread_status_t status;
    s32 a, b, all[300];
    u32 own_status;
    int i, count;

    me = SYS0(K_GetThreadId);
    SYS2(K_ChangeThreadPriority, me, 64);
    made.max_count = 8;
    sema = SYS1(K_CreateSema, &made);

    // --- What a thread starts with
    __asm__ volatile("mfc0 %0, $12" : "=r"(own_status));
    note("status-in-the-first-thread", (s32)own_status);
    a = make(looks, 0, 32);
    SYS2(K_StartThread, a, 0x1234);
    note("started-status", (s32)started_with[4]);
    note("started-a0", (s32)started_with[3]);
    note("started-gp-as-given", started_with[2] == (u32)&_gp);
    note("started-sp-under-the-stack's-top", (s32)((u32)stacks[0] + 0x1000 - started_with[0]));
    note("started-ra-under-1mb", started_with[1] < 0x00100000);
    note("started-ra-in-the-program", started_with[1] >= 0x00100000 && started_with[1] < 0x02000000);
    note("started-ra-is-zero", started_with[1] == 0);
    note("started-ra-is-its-function", started_with[1] == (u32)looks);
    SYS2(K_ReferThreadStatus, me, &status);
    note("started-ra-is-the-first-thread's-function", started_with[1] == (u32)status.func);
    // PS2SDK's start-up code gives its ExitThread to InitMainThread, as where threads return
    note("started-ra-is-what-the-start-up-code-gave", started_with[1] == (u32)ExitThread);

    // --- Calls on threads in states not yet asked about
    a = make(runs, 0, 80);
    note("wakeup-dormant-returns", less(SYS1(K_WakeupThread, a), a));
    note("suspend-dormant-returns", less(SYS1(K_SuspendThread, a), a));
    note("change-priority-of-dormant-returns", SYS2(K_ChangeThreadPriority, a, 81));
    SYS2(K_ReferThreadStatus, a, &status);
    note("dormant-after-change-current-priority", status.current_priority);
    note("dormant-after-change-initial-priority", status.initial_priority);
    SYS2(K_StartThread, a, 11);
    note("delete-ready-returns", less(SYS1(K_DeleteThread, a), a));
    note("after-delete-ready-status", status_of(a));
    give_way();
    note("after-delete-ready-steps", steps_taken()); // 11 if it was still there to run
    note("wakeup-self-returns", less(SYS1(K_WakeupThread, me), me));
    SYS2(K_ReferThreadStatus, me, &status);
    note("wakeup-self-kept", (s32)status.wakeupCount);
    SYS1(0x35, me); // CancelWakeupThread

    // --- A thread that suspends itself, above this one
    a = make(suspends_itself, 0, 32);
    SYS2(K_StartThread, a, 21);
    mark(1);
    note("suspend-self-status-seen", status_of(a));
    if (status_of(a) == 8) {
        SYS1(K_ResumeThread, a);
    }
    mark(2);
    note("suspend-self-steps", steps_taken());
    note("suspend-self-returns", less(suspend_self_returned, a));

    // --- The forms made with interrupts off, from a thread, with a thread above waiting
    a = make(waits, 0, 32);
    SYS2(K_StartThread, a, 11);
    note("isignal-from-a-thread-returns", less(SYS1(K_iSignalSema, sema), sema));
    mark(1);
    SYS0(K_GetThreadId); // Any call after it
    mark(2);
    give_way();
    mark(3);
    note("isignal-from-a-thread-steps", steps_taken()); // 11 first if the waiter ran at once
    a = make(sleeps, 0, 32);
    SYS2(K_StartThread, a, 11);
    note("iwakeup-from-a-thread-returns", less(SYS1(K_iWakeupThread, a), a));
    mark(1);
    SYS0(K_GetThreadId);
    mark(2);
    give_way();
    mark(3);
    note("iwakeup-from-a-thread-steps", steps_taken());

    // --- Semaphores: two waiters when it's deleted, and waiters of one priority
    a = make(waits, 0, 40);
    b = make(waits, 1, 32);
    SYS2(K_StartThread, a, 11);
    SYS2(K_StartThread, b, 12);
    SYS1(K_DeleteSema, sema);
    mark(1);
    give_way();
    note("delete-with-two-waiters-steps", steps_taken()); // Who ran first, and whether before 1
    sema = SYS1(K_CreateSema, &made);
    SYS2(K_ReferSemaStatus, sema, &made);
    note("made-again-count", made.count);
    note("made-again-waiting", made.wait_threads);

    // --- How thread numbers are given once all have been used. All are made; two are deleted,
    // the fifth then the third, and two made; then the third and the fifth, and two made.
    for (count = 0; count < 300; ++count) {
        all[count] = make(runs, 3, 80);
        if (all[count] < 0) {
            break;
        }
    }
    if (count > 8) {
        SYS1(K_DeleteThread, all[4]);
        SYS1(K_DeleteThread, all[2]);
        a = make(runs, 3, 80);
        b = make(runs, 3, 80);
        note("deleted-fifth-then-third-first-made-is-the-third", a == all[2]);
        note("deleted-fifth-then-third-second-made-is-the-fifth", b == all[4]);
        note("deleted-fifth-then-third-made-are-those-two",
             (a == all[2] && b == all[4]) || (a == all[4] && b == all[2]));
        SYS1(K_DeleteThread, all[2]);
        SYS1(K_DeleteThread, all[4]);
        a = make(runs, 3, 80);
        b = make(runs, 3, 80);
        note("deleted-third-then-fifth-first-made-is-the-third", a == all[2]);
        note("deleted-third-then-fifth-second-made-is-the-fifth", b == all[4]);
    }
    for (i = 0; i < count; ++i) {
        SYS1(K_DeleteThread, all[i]);
    }

    SYS1(K_DeleteSema, sema);
    report("thread3");
    for (;;) {
        SleepThread();
    }
    return 0;
}
