// The four numbers of Sony's kernel's own alarms, 0x18 and 0x19 with 0x1E and 0x1F for a
// handler, as Tabula's kernel answers them: with alarms that work, the same alarms a
// library's numbers give (docs/ee-kernel/alarms.md).
//
// This is Tabula's choice and not a console's answer: under Sony's kernel an alarm of its
// own stops the machine when it comes due, or never rings
// (experiments/2026-12-30/ownalarm). So its record is Tabula's, and it isn't for a console
// or for Sony's kernel (scripts/probe).

#include "probe.h"

enum {
    K_OwnSet = 0x18, K_OwnRelease = 0x19, K_OwnSetInHandler = -0x1E, K_OwnReleaseInHandler = -0x1F,
    K_OwnAlarms = 0x52, K_LibrarySet = 0xFC, K_LibraryRelease = 0xFE,
};
enum { LONG = 30000, SHORT = 20 }; // Lines: longer than the probe runs, and a moment

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int rang[3];
static volatile s32 number_given, set_inside, released_inside, to_release;

static void rings(s32 id, u16 time, void* argument) {
    (void)time;
    number_given = id;
    ++rang[(u32)argument];
}

// From inside itself: sets another, and releases the one the thread left set
static void sets_and_releases(s32 id, u16 time, void* argument) {
    (void)id;
    (void)time;
    (void)argument;
    set_inside = sys(K_OwnSetInHandler, SHORT, (u32)rings, 2, 0);
    released_inside = sys(K_OwnReleaseInHandler, (u32)to_release, 0, 0, 0);
    ++rang[1];
}

static void wait_for(volatile int* counter) {
    const u32 start = count_now();
    while (!*counter && count_now() - start < 600000000u) {
    }
}

int main(void) {
    const s32 before = SYS0(K_OwnAlarms);
    s32 a, b, c;

    a = sys(K_OwnSet, SHORT, (u32)rings, 0, 0);
    note("set-returns-the-first-number", a);
    wait_for(&rang[0]);
    note("it-rings", rang[0]);
    note("with-its-number", number_given == a);
    note("release-of-one-that-rang", SYS1(K_OwnRelease, a));
    wait_for(&rang[0]); // Already rung: no wait
    note("it-rang-once", rang[0]);

    a = sys(K_OwnSet, LONG, (u32)rings, 0, 0);
    note("the-count-of-own-alarms-with-one-set", SYS0(K_OwnAlarms) - before);
    b = sys(K_LibrarySet, LONG, (u32)rings, 0, 0);
    note("a-library's-alarm-gets-the-next-number", b - a);
    note("the-count-with-a-library's-set-too", SYS0(K_OwnAlarms) - before);
    note("release-by-the-own-number-of-the-library's", SYS1(K_OwnRelease, b) != -1);
    note("release-by-the-library's-number-of-the-own", SYS1(K_LibraryRelease, a) != -1);
    note("a-second-release", SYS1(K_OwnRelease, a));
    note("the-count-with-none-set", SYS0(K_OwnAlarms) - before);

    to_release = c = sys(K_OwnSet, LONG, (u32)rings, 0, 0);
    sys(K_OwnSet, SHORT, (u32)sets_and_releases, 0, 0);
    wait_for(&rang[2]);
    note("set-from-a-handler-gives-a-number", set_inside >= 0);
    note("and-that-one-rings", rang[2]);
    note("release-from-a-handler-releases", released_inside != -1);
    note("and-that-one-is-gone", SYS1(K_OwnRelease, c));
    note("none-of-the-long-ones-rang", rang[0]);

    report("ownalarm");
    for (;;) {
        SleepThread();
    }
}
