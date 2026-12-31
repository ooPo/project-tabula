// An alarm set for more than half the round of the timer that keeps the alarms' time, which
// counts 65536 of the display's lines: whether it waits for its own time when a shorter
// alarm, set after it, rings first; and three alarms set the latest due first, by the order
// they ring in. docs/ee-kernel/alarms.md has what came.
//
// The alarms are set the later due first throughout: under Sony's kernel a program's
// library has its own, and PS2SDK's never rings one set before a later one
// (probes/alarmorder.c).
//
// Measured: its record is an SCPH-70011's, 2026-12-31. Only the library's own calls.

#include "probe.h"

enum { K_Set = 0xFC, K_Release = 0xFE };
enum { LONG = 40000, SHORT = 100 }; // Lines: 2.5 seconds or so, and a moment

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int rang[8], order[8], rung;
static volatile u32 at[8];

static void rings(s32 id, u16 time, void* argument) {
    const u32 which = (u32)argument;
    (void)id;
    (void)time;
    at[which] = count_now();
    ++rang[which];
    order[rung++] = (int)which;
}

static void wait_for(volatile int* counter, u32 cycles) {
    const u32 start = count_now();
    while (!*counter && count_now() - start < cycles) {
    }
}

int main(void) {
    const u32 start = count_now();
    const s32 a = sys(K_Set, LONG, (u32)rings, 0, 0);
    sys(K_Set, SHORT, (u32)rings, 1, 0);
    wait_for(&rang[1], 300000000u);
    note("the-short-one-rings", rang[1]);
    note("the-long-one-hasn't-rung-then", rang[0] == 0);
    wait_for(&rang[0], 1500000000u);
    note("the-long-one-rings", rang[0]);
    // 40000 lines are 760 million cycles or so
    note("the-long-one-rings-at-its-time", at[0] - start > 700000000u && at[0] - start < 820000000u);
    note("and-is-set-no-longer", SYS1(K_Release, a) == -1);

    rung = 0;
    sys(K_Set, 300, (u32)rings, 4, 0);
    sys(K_Set, 200, (u32)rings, 3, 0);
    sys(K_Set, 100, (u32)rings, 2, 0);
    wait_for(&rang[4], 300000000u);
    note("three-ring", rung);
    note("the-first-to-ring", order[0]);
    note("the-second", order[1]);
    note("the-third", order[2]);
    report("alarmlong");
    for (;;) {
        SleepThread();
    }
}
