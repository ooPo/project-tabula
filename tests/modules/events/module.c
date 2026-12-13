// What Sony's IOP does with event flags, seen in the emulator: watched, not measured
// (docs/design.md). An event flag is 32 bits that threads set, clear and wait on. The module
// makes some, and says what each call returns and in what order waiting threads go on. One
// is set from an interrupt's handler, on the third timer's line as the watch of interrupts
// has it. The EE's half, loader.c, loads it.

#include <intrman.h>
#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <thevent.h>

#define TIMER_MODE (*(volatile unsigned short*)0xBF801124)
#define TIMER_TARGET (*(volatile unsigned short*)0xBF801128)
enum { LINE = 6, ROUND_AGAIN = 0x58 };

static int flag, shared;
static volatile int from_handler, handler_returned, handled;

static int handler(void* arg) {
    if (!handled) {
        handled = 1;
        handler_returned = iSetEventFlag(from_handler, 0x80);
    }
    return 0; // Once is enough: the line is stopped
}

static void waiter(void* arg) {
    const int which = (int)arg;
    u32 got = 0xEEEE;
    // 1 waits for both of two bits, 2 and 3 for either of two, 2 clearing as it goes
    const int result = which == 1   ? WaitEventFlag(flag, 0x3, WEF_AND, &got)
                       : which == 2 ? WaitEventFlag(shared, 0x30, WEF_OR | WEF_CLEAR, &got)
                                    : WaitEventFlag(shared, 0x30, WEF_OR, &got);
    printf("watch: waiter-%d goes on, wait-returned %d with %x\n", which, result, (unsigned)got);
}

static int make(int which, int priority) {
    static iop_thread_t thread = {TH_C, 0, waiter, 0x800, 0};
    thread.priority = priority;
    const int id = CreateThread(&thread);
    StartThread(id, (void*)which);
    return id;
}

static void poll(const char* what, int id, u32 bits, int mode) {
    u32 got = 0xEEEE;
    const int result = PollEventFlag(id, bits, mode, &got);
    printf("watch: %s %d with %x\n", what, result, (unsigned)got);
}

int _start(int argc, char* argv[]) {
    static iop_event_t one = {0, 0, 0}, many = {EA_MULTI, 0, 0x100}, odd = {7, 0, 0};
    u32 got = 0xEEEE;
    flag = CreateEventFlag(&one);
    shared = CreateEventFlag(&many);
    printf("watch: create-a-number-above-0 %d, and another %d\n", flag > 0, shared > 0 && shared != flag);
    printf("watch: create-with-attributes-not-known %d\n", CreateEventFlag(&odd) > 0);
    poll("poll-nothing-set", flag, 1, WEF_OR);
    poll("poll-what-it-was-made-with", shared, 0x100, WEF_OR);
    printf("watch: set %d\n", SetEventFlag(flag, 0x5));
    poll("poll-either-of-two-with-one-set", flag, 0x3, WEF_OR);
    poll("poll-both-of-two-with-one-set", flag, 0x3, WEF_AND);
    poll("poll-again-finds-it-still", flag, 0x4, WEF_OR);
    poll("poll-and-clear", flag, 0x4, WEF_OR | WEF_CLEAR);
    poll("poll-after-the-clear", flag, 0x5, WEF_OR);
    printf("watch: set-three-bits %d\n", SetEventFlag(flag, 0x7));
    printf("watch: clear-given-two-bits %d\n", ClearEventFlag(flag, 0x3));
    poll("poll-the-bit-not-given", flag, 0x4, WEF_OR);
    poll("poll-the-bits-given", flag, 0x3, WEF_OR);
    printf("watch: clear-given-nothing %d\n", ClearEventFlag(flag, 0));
    poll("poll-for-no-bits", flag, 0, WEF_OR);
    printf("watch: wait-for-no-bits %d\n", WaitEventFlag(flag, 0, WEF_OR, &got));
    printf("watch: wait-with-no-place-for-the-answer %d\n", (SetEventFlag(flag, 8), WaitEventFlag(flag, 8, WEF_OR, 0)));
    ClearEventFlag(flag, 0);

    // A thread above this one, whose priority is 8, waits for both of two bits
    make(1, 6);
    printf("watch: set-one-of-the-two %d\n", SetEventFlag(flag, 0x1));
    printf("watch: a-second-waiter-on-a-flag-for-one %d\n", WaitEventFlag(flag, 0x8, WEF_OR, &got));
    printf("watch: set-the-other %d\n", SetEventFlag(flag, 0x2));
    poll("poll-after-a-wait-without-clear", flag, 0x3, WEF_AND);

    // Two wait on a flag for many: the lower priority asked first, and clears
    make(2, 7);
    make(3, 6);
    printf("watch: set-for-the-two %d\n", SetEventFlag(shared, 0x10));
    poll("poll-after-the-two", shared, 0x110, WEF_OR);

    // Set from an interrupt's handler
    static iop_event_t for_handler = {0, 0, 0};
    from_handler = CreateEventFlag(&for_handler);
    RegisterIntrHandler(LINE, 1, handler, 0);
    TIMER_TARGET = 2000;
    TIMER_MODE = ROUND_AGAIN;
    EnableIntr(LINE);
    const int waited = WaitEventFlag(from_handler, 0x80, WEF_OR | WEF_CLEAR, &got);
    TIMER_MODE = 0;
    ReleaseIntrHandler(LINE);
    printf("watch: wait-for-the-handler %d with %x, its set returned %d\n", waited, (unsigned)got,
           handler_returned);

    // What isn't a flag, and a flag deleted under a waiter
    printf("watch: set-not-a-flag %d clear %d wait %d\n", SetEventFlag(0x7777, 1),
           ClearEventFlag(0x7777, 1), WaitEventFlag(0x7777, 1, WEF_OR, &got));
    ClearEventFlag(flag, 0);
    make(1, 6);
    printf("watch: delete-under-a-waiter %d\n", DeleteEventFlag(flag));
    printf("watch: delete-again %d\n", DeleteEventFlag(flag));
    printf("watch: set-after-delete %d\n", SetEventFlag(flag, 1));
    return MODULE_RESIDENT_END;
}
