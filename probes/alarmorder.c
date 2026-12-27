// Two alarms set together, and what timer 3 is given for them. Asked because an SCPH-70011
// under BIOS 2.00 rang only the later of two when it was set first, where an SCPH-30001 and
// the emulator rang both (docs/ee-kernel/alarms.md): for each pair, the timer's compare
// value after each set as lines from the count before the first, which alarm rings and how
// many lines on, and what releasing each returns after.
//
// As probes/alarm.c says, under Sony's kernel these are answers about the code a program's
// library puts in the alarms' place.

#include "probe.h"

enum { K_SetAlarm = 0xFC, K_ReleaseAlarm = 0xFE };

#define T3_COUNT (*(volatile u32*)0x10001800)
#define T3_MODE (*(volatile u32*)0x10001810)
#define T3_COMP (*(volatile u32*)0x10001820)

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int calls;
static volatile u32 rang_argument[4], rang_count[4];

static void rings(s32 id, u16 time, void* argument) {
    (void)id;
    (void)time;
    if (calls < 4) {
        rang_argument[calls] = (u32)argument;
        rang_count[calls] = T3_COUNT;
    }
    ++calls;
}

// Waits for `wanted` calls, for two seconds at most.
static void wait_calls(int wanted) {
    const u32 start = count_now();
    while (calls < wanted && count_now() - start < 600000000u) {
    }
}

static const char* name(const char* pair, const char* what) {
    static char names[256][96];
    static int used;
    char* at = names[used++ % 256];
    sprintf(at, "%s-%s", pair, what);
    return at;
}

// `at`: the timer's count to wait for before the first set, or -1 for whatever it is. The
// count is sixteen bits and comes round every four seconds or so.
static void pair(const char* which, u32 first, u32 second, s32 at) {
    while (at >= 0 && ((T3_COUNT - (u32)at) & 0xFFFF) > 8) {
    }
    calls = 0;
    const u32 before = T3_COUNT;
    const s32 a = sys(K_SetAlarm, first, (u32)rings, 1, 0);
    const u32 comp_one = T3_COMP, mode_one = T3_MODE;
    const s32 b = sys(K_SetAlarm, second, (u32)rings, 2, 0);
    const u32 comp_two = T3_COMP, mode_two = T3_MODE;
    note(name(which, "compare-after-the-first-set-in-lines"), (s32)((comp_one - before) & 0xFFFF));
    note(name(which, "mode-after-the-first-set"), (s32)(mode_one & 0x3FF));
    note(name(which, "compare-after-the-second-set-in-lines"), (s32)((comp_two - before) & 0xFFFF));
    note(name(which, "mode-after-the-second-set"), (s32)(mode_two & 0x3FF));
    wait_calls(1);
    note(name(which, "compare-after-the-first-ring-in-lines"), (s32)((T3_COMP - before) & 0xFFFF));
    wait_calls(2);
    note(name(which, "calls"), calls);
    note(name(which, "first-to-ring"), calls > 0 ? (s32)rang_argument[0] : 0);
    note(name(which, "first-rang-lines-on"), calls > 0 ? (s32)((rang_count[0] - before) & 0xFFFF) : -1);
    note(name(which, "second-to-ring"), calls > 1 ? (s32)rang_argument[1] : 0);
    note(name(which, "second-rang-lines-on"), calls > 1 ? (s32)((rang_count[1] - before) & 0xFFFF) : -1);
    note(name(which, "release-the-first-set-returns-below-0"), SYS1(K_ReleaseAlarm, a) < 0);
    note(name(which, "release-the-second-set-returns-below-0"), SYS1(K_ReleaseAlarm, b) < 0);
}

static void as_alarm_does(void) {
    s32 a;
    calls = 0;
    a = sys(K_SetAlarm, 100, (u32)rings, 0x1234, 0);
    wait_calls(1);
    wait_calls(2);
    SYS1(K_ReleaseAlarm, a);
    calls = 0;
    sys(K_SetAlarm, 1000, (u32)rings, 0, 0);
    wait_calls(1);
    calls = 0;
    a = sys(K_SetAlarm, 2000, (u32)rings, 0, 0);
    SYS1(K_ReleaseAlarm, a);
    SYS1(K_ReleaseAlarm, a);
    wait_calls(1);
    SYS1(K_ReleaseAlarm, -1);
}

int main(void) {
    note("timer-3-mode-as-started", (s32)(T3_MODE & 0x3FF));
    pair("600-then-300", 600, 300, -1);
    pair("300-then-600", 300, 600, -1);
    pair("2000-then-300", 2000, 300, -1);
    pair("600-then-590", 600, 590, -1);
    // The same pair with the count's end between the two, after both, and before both
    pair("600-then-300-from-65000", 600, 300, 65000);
    pair("600-then-300-from-65400", 600, 300, 65400);
    pair("600-then-300-from-1000", 600, 300, 1000);
    pair("300-then-600-from-65000", 300, 600, 65000);
    // After one released before it rang, as probes/alarm.c has it before its pair
    SYS1(K_ReleaseAlarm, sys(K_SetAlarm, 2000, (u32)rings, 0, 0));
    pair("600-then-300-after-a-release", 600, 300, -1);
    // With another alarm held all the while, far off: a console's loader may hold one
    {
        const s32 held = sys(K_SetAlarm, 60000, (u32)rings, 9, 0);
        pair("600-then-300-with-one-held", 600, 300, -1);
        SYS1(K_ReleaseAlarm, sys(K_SetAlarm, 2000, (u32)rings, 0, 0));
        pair("600-then-300-with-one-held-after-a-release", 600, 300, -1);
        pair("600-then-300-with-one-held-again", 600, 300, -1);
        note("release-the-held-returns-below-0", SYS1(K_ReleaseAlarm, held) < 0);
    }
    pair("600-then-300-at-the-end", 600, 300, -1);
    // All that probes/alarm.c does before its pair, in its order
    as_alarm_does();
    pair("600-then-300-after-what-alarm-does", 600, 300, -1);
    {
        const s32 held = sys(K_SetAlarm, 60000, (u32)rings, 9, 0);
        as_alarm_does();
        pair("600-then-300-with-one-held-after-what-alarm-does", 600, 300, -1);
        SYS1(K_ReleaseAlarm, held);
    }
    report("alarmorder");
    for (;;) {
        SleepThread();
    }
    return 0;
}
