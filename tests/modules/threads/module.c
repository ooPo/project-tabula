// What Sony's IOP does with a module's threads, seen in the emulator: watched, not measured
// (docs/design.md). The module's start makes threads above, at and below its own priority
// and says in what order things happen; the EE's half, loader.c, loads it from host: and
// prints after.

#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <thevent.h>
#include <thsemap.h>

static int main_thread;
static int sleeper;

static void say_self(const char* who) {
    iop_thread_info_t info;
    const int result = ReferThreadStatus(0, &info);
    printf("watch: %s refer-returns %d status %d priority %d of %d stack-size %d attr %08x "
           "option %d wait %d wakeups %d\n",
           who, result, info.status, info.currentPriority, info.initPriority, info.stackSize,
           (unsigned)info.attr, (int)info.option, info.waitType, info.wakeupCount);
}

static void runs(void* arg) {
    printf("watch: thread-%d runs with %d\n", (int)arg, (int)arg);
    if ((int)arg == 1) {
        say_self("thread-1");
    }
} // And returns, which is the thread's end

static void sleeps(void* arg) {
    printf("watch: the sleeper sleeps\n");
    const int first = SleepThread();
    printf("watch: the sleeper woke, sleep-returns %d\n", first);
    const int second = SleepThread(); // A wakeup was kept for it
    printf("watch: the sleeper woke again, sleep-returns %d\n", second);
    iop_sys_clock_t before, after;
    GetSystemTime(&before);
    const int delay = DelayThread(10000);
    GetSystemTime(&after);
    printf("watch: delay-returns %d and took-over-9-ms %d under-12-ms %d\n", delay,
           after.lo - before.lo > 9 * 36864, after.lo - before.lo < 12 * 36864);
    printf("watch: the sleeper ends\n");
    ExitThread();
    printf("watch: after its end, which mustn't print\n");
}

// What a thread's status says it waits for and on, for each thing a thread can wait for
static int waited_sema, waited_flag;

static void waits(void* arg) {
    u32 got;
    SleepThread();
    DelayThread(20000);
    WaitSema(waited_sema);
    WaitEventFlag(waited_flag, 1, WEF_OR, &got);
} // And returns

static void say_wait(const char* what, int thread, int on) {
    iop_thread_info_t info;
    const int result = ReferThreadStatus(thread, &info);
    printf("watch: one that %s: refer-returns %d status %d wait %d on-nothing %d on-the-thing %d\n", what,
           result, info.status, info.waitType, info.waitId == 0, info.waitId == on);
}

static int make(void (*function)(void*), int priority, int stack) {
    iop_thread_t thread = {TH_C, 0, function, stack, priority};
    return CreateThread(&thread);
}

int _start(int argc, char* argv[]) {
    iop_thread_info_t info;
    main_thread = GetThreadId();
    printf("watch: the start's thread has a number above 0: %d\n", main_thread > 0);
    say_self("start");
    ReferThreadStatus(0, &info);
    const int mine = info.currentPriority;

    const int above = make(runs, mine - 1, 0x1000);
    const int same = make(runs, mine, 0x1000);
    const int below = make(runs, mine + 1, 0x1000);
    printf("watch: made, numbers apart by %d and %d, the first above the start's: %d\n",
           same - above, below - same, above > main_thread);
    printf("watch: refer-of-one-not-started %d status %d\n", ReferThreadStatus(above, &info),
           info.status);

    printf("watch: start-the-one-below returns %d\n", StartThread(below, (void*)3));
    printf("watch: start-the-one-at-the-same returns %d\n", StartThread(same, (void*)2));
    printf("watch: start-the-one-above returns %d\n", StartThread(above, (void*)1));
    printf("watch: start-it-again returns %d\n", StartThread(above, (void*)1));
    printf("watch: refer-of-one-ended %d status %d\n", ReferThreadStatus(above, &info),
           info.status);
    printf("watch: delete-one-ended returns %d\n", DeleteThread(above));
    printf("watch: delete-it-again returns %d\n", DeleteThread(above));
    printf("watch: rotate-own-priority returns %d\n", RotateThreadReadyQueue(mine));
    printf("watch: after the rotate\n");

    printf("watch: a-priority-of-0 %d of-127 %d of-126 %d\n", make(runs, 0, 0x1000),
           make(runs, 127, 0x1000), make(runs, 126, 0x1000) > 0);
    printf("watch: a-stack-of-0 %d of-0x100 %d\n", make(runs, mine, 0) > 0,
           make(runs, mine, 0x100) > 0);
    printf("watch: start-of-none %d wakeup-of-none %d delete-of-none %d\n",
           StartThread(0x7FFF0000, 0), WakeupThread(0x7FFF0000), DeleteThread(0x7FFF0000));

    iop_sema_t sema = {0, 0, 0, 1};
    iop_event_t flag = {0, 0, 0};
    waited_sema = CreateSema(&sema);
    waited_flag = CreateEventFlag(&flag);
    const int waiter = make(waits, mine - 1, 0x1000);
    StartThread(waiter, 0);
    say_wait("sleeps", waiter, waiter);
    WakeupThread(waiter);
    say_wait("is delayed", waiter, 20000); // The microseconds it asked for
    DelayThread(40000);
    say_wait("waits for a semaphore", waiter, waited_sema);
    SignalSema(waited_sema);
    say_wait("waits for an event flag", waiter, waited_flag);
    SetEventFlag(waited_flag, 1);
    say_wait("has ended", waiter, waiter);

    sleeper = make(sleeps, mine - 1, 0x1000);
    StartThread(sleeper, 0);
    printf("watch: wakeup returns %d\n", WakeupThread(sleeper));
    printf("watch: two wakeups return %d %d\n", WakeupThread(sleeper), WakeupThread(sleeper));
    printf("watch: change-own-priority-to-lower returns %d\n",
           ChangeThreadPriority(0, mine + 2));
    printf("watch: after the change\n");
    say_self("start");
    printf("watch: the start returns\n");
    return 0; // Kept: its threads go on
}
