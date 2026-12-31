// What a program finds of the alarms before it has set one: the alarms' timer as it stands,
// how many alarms can be set and which numbers they get, and whether a pair set the later
// due first both ring, asked before and after the count. For the answer probes/alarm.c
// gives on an SCPH-70011 and nowhere else: one of its pair, and 31 alarms where there are
// 32 (docs/ee-kernel/alarms.md).
//
// Only the library's own SetAlarm and ReleaseAlarm, as probes/alarm.c makes them, and reads
// of timer 3's registers and the interrupt mask. It releases what it set and nothing else.

#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <tamtypes.h>

#define T3_COUNT (*(volatile u32*)0x10001800)
#define T3_MODE (*(volatile u32*)0x10001810)
#define T3_COMP (*(volatile u32*)0x10001820)
#define I_MASK (*(volatile u32*)0x1000F010)

s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\n"
    "syscall\njr $31\nnop\n.set pop\n");
enum { K_SetAlarm = 0xFC, K_ReleaseAlarm = 0xFE };

static u32 count_now(void) {
    u32 value;
    asm volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

// Everything is said at the end, as the probes do: printing goes through the IOP and takes
// its own interrupts.
static char said[4096];
static int length;
#define SAY(...) (length += snprintf(said + length, sizeof said - (unsigned)length, __VA_ARGS__))

static volatile int calls;
static volatile u32 arguments[8];

static void rings(s32 id, u16 time, void* argument) {
    (void)id, (void)time;
    if (calls < 8) {
        arguments[calls] = (u32)argument;
    }
    ++calls;
}

static void wait_calls(int wanted, u32 cycles) {
    const u32 start = count_now();
    while (calls < wanted && count_now() - start < cycles) {
    }
}

// A pair, the later due set first, as probes/alarm.c sets them: 600 lines and then 300
static void pair(const char* when) {
    calls = 0;
    const s32 a = sys(K_SetAlarm, 600, (u32)rings, 1, 0);
    const s32 b = sys(K_SetAlarm, 300, (u32)rings, 2, 0);
    SAY("free: pair-%s-numbers %d %d\n", when, (int)a, (int)b);
    wait_calls(2, 60000000u); // 600 lines are 11 million cycles or so
    SAY("free: pair-%s-calls %d\n", when, calls);
    SAY("free: pair-%s-first-argument %u\n", when, calls > 0 ? (unsigned)arguments[0] : 0u);
    SAY("free: pair-%s-second-argument %u\n", when, calls > 1 ? (unsigned)arguments[1] : 0u);
    // Whichever didn't ring is still set: taken back, so that nothing of this is left
    SAY("free: pair-%s-release-returns-negative %d %d\n", when, sys(K_ReleaseAlarm, (u32)a, 0, 0, 0) < 0,
           sys(K_ReleaseAlarm, (u32)b, 0, 0, 0) < 0);
}

static void count(const char* when) {
    static s32 ids[80];
    int made, i;
    u32 got = 0;
    for (made = 0; made < 80; ++made) {
        ids[made] = sys(K_SetAlarm, 60000, (u32)rings, 0, 0);
        if (ids[made] < 0) {
            break;
        }
        if (ids[made] < 32) {
            got |= 1u << ids[made];
        }
    }
    SAY("free: %s-made %d\n", when, made);
    SAY("free: %s-first-number %d\n", when, made ? (int)ids[0] : -1);
    SAY("free: %s-numbers-got 0x%08x\n", when, (unsigned)got);
    for (i = 0; i < made; ++i) {
        sys(K_ReleaseAlarm, (u32)ids[i], 0, 0, 0);
    }
}

int main(void) {
    SAY("free: timer-3-mode 0x%x\n", (unsigned)(T3_MODE & 0x3FF));
    SAY("free: timer-3-compare-less-count %u\n", (unsigned)((T3_COMP - T3_COUNT) & 0xFFFF));
    SAY("free: mask-line-12 %u\n", (unsigned)(I_MASK >> 12 & 1));
    count("at-first");
    pair("then");
    count("after");
    pair("again");
    for (char* line = strtok(said, "\n"); line; line = strtok(NULL, "\n")) { // A line a write
        printf("%s\n", line);
        fflush(stdout);
    }
    printf("free: finished\n");
    fflush(stdout);
    SleepThread();
    return 0;
}
