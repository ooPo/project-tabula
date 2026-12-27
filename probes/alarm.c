// What alarms do: a program asks for a function to be called once, a number of horizontal
// lines of the display from now. Asked here: what setting and releasing return, what the
// function is called with and when, how many alarms there can be, and what a thread that an
// alarm's function wakes finds.
//
// Under Sony's kernel a program doesn't get the kernel's own alarms: its library replaces
// them at start-up with code of its own, PS2SDK's here as Sony's library does in a game. So
// these are answers about that code on that kernel, which is what a program has always had,
// and what a kernel that turns the replacement away has to give (docs/ee-kernel/kernel.md).

#include "probe.h"

enum {
    K_SetAlarm = 0xFC, K_ReleaseAlarm = 0xFE, K_GetThreadId = 0x2F, K_SleepThread = 0x32,
    K_iWakeupThread = -0x34,
};

#define T3_COUNT (*(volatile u32*)0x10001800)
#define T3_MODE (*(volatile u32*)0x10001810)

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int calls;
static volatile u32 called_at, seen_id, seen_time, seen_argument, seen_status;
static s32 me;
static volatile int wake;

static void rings(s32 id, u16 time, void* argument) {
    u32 status;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    called_at = count_now();
    seen_id = (u32)id;
    seen_time = time;
    seen_argument = (u32)argument;
    seen_status = status;
    ++calls;
    if (wake) {
        SYS1(K_iWakeupThread, me);
    }
}

// Waits for the alarm's function to have been called `wanted` times, for two seconds at most.
static void wait_calls(int wanted) {
    const u32 start = count_now();
    while (calls < wanted && count_now() - start < 600000000u) {
    }
}

static s32 set(u32 time, u32 argument) {
    return sys(K_SetAlarm, time, (u32)rings, argument, 0);
}

int main(void) {
    s32 a, b, ids[80];
    u32 start, short_wait, long_wait, lines;
    int i, count;

    me = SYS0(K_GetThreadId);
    note("timer-3-mode-as-started", (s32)(T3_MODE & 0x3FF));

    // --- One alarm
    start = count_now();
    // Timer 3 counts lines, and an alarm's time is told as the count it's due at. The count
    // is read just as a line starts, so that no line starts between the read and the set:
    // one did under the hand-over once the kernel's size had changed, and the time was 1 on
    lines = T3_COUNT;
    while (T3_COUNT == lines) {
    }
    lines = T3_COUNT;
    a = set(100, 0x1234);
    note("set-returns-an-id", a >= 0);
    wait_calls(1);
    short_wait = called_at - start;
    note("calls", calls);
    note("called-with-its-id", seen_id == (u32)a);
    note("called-with-a-time-of-timer-3's-count-then-plus-100-plus",
         (s32)((seen_time - lines - 100) & 0xFFFF));
    note("called-with-its-argument", (s32)seen_argument);
    // Status: 0x10 the user-mode bit, 0x02 EXL (in an exception), 0x01 IE, 0x10000 EIE
    note("called-status-mode-bits", (s32)(seen_status & 0x1001F));
    wait_calls(2);
    note("calls-after-two-seconds-more", calls);
    note("release-after-it-rang-returns", SYS1(K_ReleaseAlarm, a));

    // --- How long a line is: a thousand lines against a hundred
    calls = 0;
    start = count_now();
    b = set(1000, 0);
    wait_calls(1);
    long_wait = called_at - start;
    note("second-set-minus-first", b - a);
    note("thousand-lines-over-hundred-lines", (s32)((long_wait + short_wait / 2) / short_wait));
    // A line is 18,743 cycles on this console's display; an emulator's may be a little off
    note("processor-cycles-a-line-in-thousands", (s32)((long_wait - short_wait + 450000) / 900000));

    // --- Released before it rings
    calls = 0;
    lines = T3_COUNT;
    a = set(2000, 0);
    {
        const s32 released = SYS1(K_ReleaseAlarm, a);
        const u32 after = T3_COUNT;
        note("timer-3's-count-before-the-set-as-started", (s32)lines);
        note("timer-3's-count-after-the-release-as-started", (s32)after);
        note("release-returns-as-started", released);
        // What's left of its time: 2000 lines, less the few that passed
        note("release-returns-its-time-left-within-3", (u32)(2000 - released) <= 3);
        note("release-returns-count-then-less-2000-within-3",
             ((lines - 2000 - (u32)released) & 0xFFFF) <= 3 || (((u32)released - lines + 2000) & 0xFFFF) <= 3);
    }
    note("release-again-returns", SYS1(K_ReleaseAlarm, a));
    wait_calls(1);
    note("released-alarm-calls", calls);
    note("release-minus-one-returns", SYS1(K_ReleaseAlarm, -1));

    // --- Two at once, the later set first
    calls = 0;
    a = set(600, 1);
    b = set(300, 2);
    wait_calls(1);
    note("two-set-first-to-ring-argument", (s32)seen_argument);
    wait_calls(2);
    note("two-set-second-to-ring-argument", (s32)seen_argument);
    note("two-set-calls", calls);

    // --- How many there can be
    for (count = 0; count < 80; ++count) {
        ids[count] = set(60000, 0);
        if (ids[count] < 0) {
            break;
        }
    }
    note("set-until-refused-made", count);
    note("set-refused-returns", count < 80 ? ids[count] : 0);
    for (i = 0; i < count; ++i) {
        SYS1(K_ReleaseAlarm, ids[i]);
    }

    // --- A thread woken by an alarm
    calls = 0;
    wake = 1;
    set(100, 0);
    SYS0(K_SleepThread);
    note("woken-by-an-alarm-after-calls", calls);
    wake = 0;

    report("alarm");
    for (;;) {
        SleepThread();
    }
    return 0;
}
