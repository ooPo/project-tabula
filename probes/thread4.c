// The ten calls on threads that Tabula's kernel hadn't got (docs/ee-kernel/calls.md), asked of
// Sony's: RotateThreadReadyQueue and ReleaseWaitThread, each with its form for a handler; the
// handler's forms of SuspendThread, ResumeThread, ChangeThreadPriority and TerminateThread;
// and DisableDispatchThread with EnableDispatchThread. The forms for a handler are asked
// twice over, as a thread makes a call and from a handler for the start of the vertical
// blank.
//
// This thread is at priority 64, and a smaller number runs first. Each thread made leaves a
// digit when it gets to run, and the digits in order are a case's "steps".
//
// Nothing of it lasts past the program and every number given is one the kernel has, so
// it goes to a console as written, once rehearsed and agreed (docs/console.md).

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_TerminateThread = 0x25, K_iTerminateThread = -0x26, K_DisableDispatchThread = 0x27,
    K_EnableDispatchThread = 0x28, K_ChangeThreadPriority = 0x29,
    K_iChangeThreadPriority = -0x2A, K_RotateThreadReadyQueue = 0x2B,
    K_iRotateThreadReadyQueue = -0x2C, K_ReleaseWaitThread = 0x2D,
    K_iReleaseWaitThread = -0x2E, K_GetThreadId = 0x2F, K_iReferThreadStatus = -0x31,
    K_SleepThread = 0x32, K_WakeupThread = 0x33, K_SuspendThread = 0x37,
    K_iSuspendThread = -0x38, K_ResumeThread = 0x39, K_iResumeThread = -0x3A,
    K_CreateSema = 0x40, K_DeleteSema = 0x41, K_WaitSema = 0x44, K_iReferSemaStatus = -0x48,
};
enum { VBLANK_START = 2 };
enum { SLEEPER = 1, WAITER, READY, HELD, FIRST, SECOND, PEER, BOTH, HIGH, OTHER, THREADS };

extern void* _gp;

static u8 stacks[THREADS][0x1000] __attribute__((aligned(16)));
static s32 ids[THREADS], returned[THREADS];
static volatile int steps_left;
static s32 me, gate, dormant;

static s32 less(s32 answer, s32 id) {
    return answer < 0 ? answer : answer - id;
}

static void mark(int who) {
    steps_left = steps_left * 10 + who;
}

static s32 steps_taken(void) {
    s32 all = steps_left;
    steps_left = 0;
    return all;
}

static void runs(void* who) {
    mark((int)who);
}

static void sleeps(void* who) {
    returned[(int)who] = SYS0(K_SleepThread);
    mark((int)who);
}

static void waits(void* who) {
    returned[(int)who] = SYS1(K_WaitSema, gate);
    mark((int)who);
}

// The two calls on dispatch, made by a thread that isn't the first: what each answers, less
// this thread's number
static s32 dispatch_said[2];
static void dispatches(void* who) {
    const s32 own = SYS0(K_GetThreadId);
    dispatch_said[0] = SYS0(K_DisableDispatchThread) - own;
    dispatch_said[1] = SYS0(K_EnableDispatchThread) - own;
    mark((int)who);
}

static s32 make(int who, void (*function)(void*), int priority, int start) {
    ee_thread_t thread = {0};
    thread.func = function;
    thread.stack = stacks[who];
    thread.stack_size = sizeof stacks[who];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    ids[who] = SYS1(K_CreateThread, &thread);
    returned[who] = -99;
    if (start) {
        SYS2(K_StartThread, ids[who], who);
    }
    return ids[who];
}

// The threads every part starts with. The two of priority 32 run at once, as far as their wait.
static void prepare(void) {
    ee_sema_t semaphore = {0};
    semaphore.max_count = 1;
    gate = SYS1(K_CreateSema, &semaphore);
    make(SLEEPER, sleeps, 32, 1);
    make(WAITER, waits, 32, 1);
    make(READY, runs, 70, 1);
    make(HELD, runs, 70, 1);
    SYS1(K_SuspendThread, ids[HELD]);
    make(FIRST, runs, 75, 1);
    make(SECOND, runs, 75, 1);
    dormant = make(0, runs, 70, 0);
    steps_taken();
}

static void clear(void) {
    int who;
    for (who = 0; who < THREADS; ++who) {
        if (ids[who] > 0) {
            SYS1(K_TerminateThread, ids[who]);
            SYS1(K_DeleteThread, ids[who]);
            ids[who] = 0;
        }
    }
    SYS1(K_DeleteSema, gate);
}

// Lets every thread that's ready run to its end or its next wait.
static void give_way(void) {
    SYS2(K_ChangeThreadPriority, me, 100);
    SYS2(K_ChangeThreadPriority, me, 64);
}

static s32 state_of(s32 id) {
    ee_thread_status_t status;
    s32 answer;
    status.status = -99;
    answer = SYS2(K_iReferThreadStatus, id, &status);
    return answer < 0 ? answer : status.status;
}

static s32 priority_of(s32 id) {
    ee_thread_status_t status;
    status.current_priority = -99;
    SYS2(K_iReferThreadStatus, id, &status);
    return status.current_priority;
}

static s32 waiting_at_the_gate(void) {
    ee_sema_t status;
    status.wait_threads = -99;
    SYS2(K_iReferSemaStatus, gate, &status);
    return status.wait_threads;
}

struct Asked {
    const char* what[48];
    s32 value[48];
    int count;
};
static struct Asked as_thread, in_handler;
static volatile int ask_now;
#define ASK(name, answer) (to->what[to->count] = (name), to->value[to->count] = (answer), ++to->count)

// The forms for a handler, of the threads prepare() made
static void asks(struct Asked* to) {
    ASK("irelease-wait-of-a-sleeping-thread-returns", less(SYS1(K_iReleaseWaitThread, ids[SLEEPER]), ids[SLEEPER]));
    ASK("the-sleeping-thread's-status-after", state_of(ids[SLEEPER]));
    ASK("irelease-wait-of-a-semaphore's-waiter-returns", less(SYS1(K_iReleaseWaitThread, ids[WAITER]), ids[WAITER]));
    ASK("the-waiter's-status-after", state_of(ids[WAITER]));
    ASK("the-semaphore's-waiters-after", waiting_at_the_gate());
    ASK("irelease-wait-of-a-ready-thread-returns", less(SYS1(K_iReleaseWaitThread, ids[READY]), ids[READY]));
    ASK("irelease-wait-of-a-suspended-thread-returns", less(SYS1(K_iReleaseWaitThread, ids[HELD]), ids[HELD]));
    ASK("the-suspended-thread's-status-after", state_of(ids[HELD]));
    ASK("irelease-wait-of-a-thread-not-started-returns", less(SYS1(K_iReleaseWaitThread, dormant), dormant));
    ASK("the-thread-not-started's-status-after", state_of(dormant));
    ASK("irelease-wait-of-the-thread-running-returns", less(SYS1(K_iReleaseWaitThread, me), me));
    ASK("irelease-wait-of-thread-1000-returns", SYS1(K_iReleaseWaitThread, 1000));
    ASK("isuspend-a-ready-thread-returns", less(SYS1(K_iSuspendThread, ids[READY]), ids[READY]));
    ASK("its-status-suspended", state_of(ids[READY]));
    ASK("isuspend-it-again-returns", less(SYS1(K_iSuspendThread, ids[READY]), ids[READY]));
    ASK("iresume-it-returns", less(SYS1(K_iResumeThread, ids[READY]), ids[READY]));
    ASK("its-status-resumed", state_of(ids[READY]));
    ASK("iresume-it-again-returns", less(SYS1(K_iResumeThread, ids[READY]), ids[READY]));
    ASK("isuspend-a-thread-not-started-returns", less(SYS1(K_iSuspendThread, dormant), dormant));
    ASK("iresume-a-thread-not-started-returns", less(SYS1(K_iResumeThread, dormant), dormant));
    ASK("isuspend-thread-1000-returns", SYS1(K_iSuspendThread, 1000));
    ASK("iresume-thread-1000-returns", SYS1(K_iResumeThread, 1000));
    ASK("ichange-priority-of-a-ready-thread-returns", SYS2(K_iChangeThreadPriority, ids[READY], 80));
    ASK("its-priority-after", priority_of(ids[READY]));
    ASK("ichange-priority-of-a-thread-not-started-returns", SYS2(K_iChangeThreadPriority, dormant, 80));
    ASK("ichange-priority-of-thread-1000-returns", SYS2(K_iChangeThreadPriority, 1000, 80));
    ASK("ichange-priority-to-128-returns", SYS2(K_iChangeThreadPriority, ids[READY], 128));
    ASK("its-priority-after-128", priority_of(ids[READY]));
    ASK("irotate-a-priority-with-two-ready-returns", SYS1(K_iRotateThreadReadyQueue, 75));
    ASK("irotate-a-priority-with-none-returns", SYS1(K_iRotateThreadReadyQueue, 90));
    ASK("irotate-priority-128-returns", SYS1(K_iRotateThreadReadyQueue, 128));
    ASK("iterminate-a-ready-thread-returns", less(SYS1(K_iTerminateThread, ids[READY]), ids[READY]));
    ASK("its-status-terminated", state_of(ids[READY]));
    ASK("iterminate-a-thread-not-started-returns", less(SYS1(K_iTerminateThread, dormant), dormant));
    ASK("iterminate-thread-1000-returns", SYS1(K_iTerminateThread, 1000));
}

static int handler(int cause) {
    (void)cause;
    if (ask_now) {
        asks(&in_handler);
        ask_now = 0;
    }
    return 0;
}

static void notes(const char* where, const struct Asked* asked) {
    static char names[128][80];
    static int named;
    int i;
    for (i = 0; i < asked->count; ++i) {
        snprintf(names[named], sizeof names[named], "%s-%s", where, asked->what[i]);
        note(names[named++], asked->value[i]);
    }
    snprintf(names[named], sizeof names[named], "%s-steps-before-this-thread-went-on", where);
    note(names[named++], steps_taken());
    give_way();
    snprintf(names[named], sizeof names[named], "%s-steps-once-it-gave-way", where);
    note(names[named++], steps_taken());
    snprintf(names[named], sizeof names[named], "%s-the-sleep-returned", where);
    note(names[named++], returned[SLEEPER]);
    snprintf(names[named], sizeof names[named], "%s-the-wait-returned", where);
    note(names[named++], returned[WAITER]);
}

int main(void) {
    s32 id, was_off;

    me = SYS0(K_GetThreadId);
    SYS2(K_ChangeThreadPriority, me, 64);

    // --- RotateThreadReadyQueue
    prepare();
    note("rotate-a-priority-with-two-ready-returns", SYS1(K_RotateThreadReadyQueue, 75));
    note("rotate-a-priority-with-none-returns", SYS1(K_RotateThreadReadyQueue, 90));
    note("rotate-priority-128-returns", SYS1(K_RotateThreadReadyQueue, 128));
    note("rotate-steps", steps_taken());
    make(PEER, runs, 64, 1); // Ready at this thread's priority, behind it
    note("rotate-own-priority-returns", SYS1(K_RotateThreadReadyQueue, 64));
    note("rotate-own-priority-steps", steps_taken()); // 7 if the other ran before this went on
    give_way();
    note("rotate-steps-once-it-gave-way", steps_taken()); // 65 after 3 if the two changed places

    // --- ReleaseWaitThread
    note("release-wait-of-a-sleeping-thread-returns", less(SYS1(K_ReleaseWaitThread, ids[SLEEPER]), ids[SLEEPER]));
    note("release-wait-of-a-sleeping-thread-steps", steps_taken());
    note("the-sleep-returned", returned[SLEEPER]);
    note("release-wait-of-a-semaphore's-waiter-returns", less(SYS1(K_ReleaseWaitThread, ids[WAITER]), ids[WAITER]));
    note("release-wait-of-a-semaphore's-waiter-steps", steps_taken());
    note("the-wait-returned", returned[WAITER]);
    note("the-semaphore's-waiters-after", waiting_at_the_gate());
    note("release-wait-of-a-suspended-thread-returns", less(SYS1(K_ReleaseWaitThread, ids[HELD]), ids[HELD]));
    note("the-suspended-thread's-status-after", state_of(ids[HELD]));
    note("release-wait-of-a-thread-not-started-returns", less(SYS1(K_ReleaseWaitThread, dormant), dormant));
    note("the-thread-not-started's-status-after", state_of(dormant));
    note("release-wait-of-itself-returns", less(SYS1(K_ReleaseWaitThread, me), me));
    note("release-wait-of-thread-1000-returns", SYS1(K_ReleaseWaitThread, 1000));
    note("release-wait-of-thread-0-returns", SYS1(K_ReleaseWaitThread, 0));
    note("steps-after-those", steps_taken());
    // The call that isn't a handler's form, for a priority out of range: of a thread suspended
    note("change-priority-to-128-returns", SYS2(K_ChangeThreadPriority, ids[HELD], 128));
    note("its-priority-after-128", priority_of(ids[HELD]));
    make(BOTH, sleeps, 32, 1); // Asleep, then suspended as well
    SYS1(K_SuspendThread, ids[BOTH]);
    note("asleep-and-suspended-status", state_of(ids[BOTH]));
    note("release-wait-of-one-asleep-and-suspended-returns", less(SYS1(K_ReleaseWaitThread, ids[BOTH]), ids[BOTH]));
    note("its-status-after", state_of(ids[BOTH]));
    note("its-steps-before-it's-resumed", steps_taken());
    SYS1(K_ResumeThread, ids[BOTH]);
    note("its-steps-resumed", steps_taken());
    note("its-sleep-returned", returned[BOTH]);

    // --- DisableDispatchThread and EnableDispatchThread: a thread above is woken between
    make(HIGH, sleeps, 32, 1);
    note("disable-dispatch-returns", SYS0(K_DisableDispatchThread));
    SYS1(K_WakeupThread, ids[HIGH]);
    note("woken-above-with-dispatch-disabled-steps", steps_taken()); // 9 if it ran all the same
    note("disable-dispatch-again-returns", SYS0(K_DisableDispatchThread));
    note("enable-dispatch-returns", SYS0(K_EnableDispatchThread));
    note("enable-dispatch-again-returns", SYS0(K_EnableDispatchThread));
    note("after-enable-dispatch-steps", steps_taken());
    make(OTHER, dispatches, 32, 1); // Above this one: it runs at once, to its end
    note("disable-dispatch-by-another-thread-returns-less-its-number", dispatch_said[0]);
    note("enable-dispatch-by-another-thread-returns-less-its-number", dispatch_said[1]);
    steps_taken();
    clear();

    // --- The forms for a handler, from a thread
    REACHED("the forms for a handler, from a thread");
    prepare();
    asks(&as_thread);
    notes("from-a-thread", &as_thread);
    clear();

    // --- And from a handler, which interrupts this thread as it runs
    REACHED("the forms for a handler, from a handler");
    prepare();
    id = sys(K_AddIntcHandler, VBLANK_START, (u32)handler, 0, 0);
    was_off = SYS1(K_EnableIntc, VBLANK_START);
    ask_now = 1;
    while (ask_now) {
    }
    REACHED("the handler's return");
    if (was_off) {
        SYS1(K_DisableIntc, VBLANK_START);
    }
    SYS2(K_RemoveIntcHandler, VBLANK_START, id);
    notes("from-a-handler", &in_handler);
    clear();

    report("thread4");
    for (;;) {
        SleepThread();
    }
    return 0;
}
