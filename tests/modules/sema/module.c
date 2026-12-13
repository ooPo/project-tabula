// What Sony's IOP does with semaphores and alarms, seen in the emulator: watched, not
// measured (docs/design.md). A semaphore is a count that threads take from and give to; an
// alarm is a function called from an interrupt after a time. The module makes some and says
// what each call returns and in what order waiting threads go on. The EE's half, loader.c,
// loads it.

#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <thsemap.h>

static int sema, shared;
static volatile int rings, rang_with, again, ring_signal;

static void waiter(void* arg) {
    const int result = WaitSema((int)arg < 3 ? shared : sema);
    printf("watch: waiter-%d goes on, wait-returned %d\n", (int)arg, result);
}

static void make(int which, int priority) {
    static iop_thread_t thread = {TH_C, 0, waiter, 0x800, 0};
    thread.priority = priority;
    StartThread(CreateThread(&thread), (void*)which);
}

static unsigned ring(void* given) {
    ++rings;
    rang_with = (int)given;
    if (ring_signal) {
        ring_signal = iSignalSema(sema) + 100;
    }
    return again; // What it answers is the time to the next ring, or 0 for none
}

int _start(int argc, char* argv[]) {
    static iop_sema_t two = {0, 0, 2, 3}, none = {0, 0, 0, 1}, odd = {7, 0, 0, 1};
    static iop_sema_t over = {0, 0, 5, 3};
    sema = CreateSema(&two);
    shared = CreateSema(&none);
    printf("watch: create-a-number-above-0 %d, and another %d\n", sema > 0, shared > 0 && shared != sema);
    printf("watch: create-with-attributes-not-known %d\n", CreateSema(&odd) > 0);
    printf("watch: create-with-more-than-its-most %d\n", CreateSema(&over) > 0);
    printf("watch: poll %d", PollSema(sema));
    printf(" poll %d", PollSema(sema));
    printf(" poll-at-nothing %d\n", PollSema(sema));
    printf("watch: signal %d", SignalSema(sema));
    printf(" signal %d", SignalSema(sema));
    printf(" signal %d", SignalSema(sema));
    printf(" signal-at-its-most %d\n", SignalSema(sema));
    printf("watch: wait-with-some %d\n", WaitSema(sema));

    // Two wait, the one of lower priority first; both are above this thread, whose is 8
    make(1, 7);
    make(2, 6);
    printf("watch: signal-for-the-two %d\n", SignalSema(shared));
    printf("watch: signal-again %d\n", SignalSema(shared));

    // An alarm, once and then again and again
    iop_sys_clock_t time, before, after;
    USec2SysClock(2000, &time);
    printf("watch: two-thousandths-in-the-clock's-counts %u\n", (unsigned)time.lo);
    GetSystemTime(&before);
    printf("watch: set-alarm %d\n", SetAlarm(&time, ring, (void*)0x1234));
    printf("watch: set-the-same-again %d\n", SetAlarm(&time, ring, (void*)0x1234));
    while (!rings) {
    }
    GetSystemTime(&after);
    printf("watch: rang with %x, after-over-1.9-ms %d under-3-ms %d\n", rang_with,
           after.lo - before.lo > 70000, after.lo - before.lo < 110000);
    DelayThread(10000);
    printf("watch: rings-after-answering-0 %d\n", rings);
    printf("watch: cancel-one-that-rang %d\n", CancelAlarm(ring, (void*)0x1234));
    rings = 0;
    again = time.lo;
    SetAlarm(&time, ring, (void*)0x77);
    DelayThread(11000);
    printf("watch: cancel-one-going %d", CancelAlarm(ring, (void*)0x77));
    printf(" with-another-word %d\n", CancelAlarm(ring, (void*)0x78));
    printf("watch: rings-answering-its-time, 4-to-6 %d\n", rings >= 4 && rings <= 6);

    // A semaphore given from an alarm
    again = 0;
    while (PollSema(sema) == 0) {
    }
    ring_signal = 1;
    SetAlarm(&time, ring, 0);
    printf("watch: wait-for-the-alarm's-signal %d, which returned %d\n", WaitSema(sema), ring_signal - 100);

    printf("watch: signal-not-a-semaphore %d wait %d poll %d\n", SignalSema(0x7777), WaitSema(0x7777),
           PollSema(0x7777));
    make(3, 6);
    printf("watch: delete-under-a-waiter %d\n", DeleteSema(sema));
    printf("watch: delete-again %d\n", DeleteSema(sema));
    return MODULE_RESIDENT_END;
}
