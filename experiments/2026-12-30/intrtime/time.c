// How long an interrupt takes, in the EE's Count, under whatever BIOS runs it: from the
// program's last instruction before it to a handler's first, a handler's last to the
// program's next, and both together; and how long the calls a handler makes take inside
// one, with one handler on the line and with up to eight. The least of 24 tries of each, with the interrupt moved a cycle or two each try.
// `run` builds it and runs it under Sony's BIOS and on Tabula's image; watched.txt has what
// came, and docs/ee-kernel/speed.md what was made of it. Watched in the emulator, not
// measured: never run on a console.
//
// Then the same for the end of a DMA channel's transfer, a quadword to the scratchpad by
// channel 9; for an alarm, set by the number PS2SDK's library makes SetAlarm with, 0xFC;
// and for the start of the vertical blank, line 2.
//
// The interrupt is timer 1's compare, line 10. The program turns in a loop that reads Count
// into a register, so what it last read before the interrupt is at most a few cycles old.

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

#define T1_COUNT (*(volatile u32*)0x10000800)
#define T1_MODE (*(volatile u32*)0x10000810)
#define T1_COMP (*(volatile u32*)0x10000820)
enum { LINE = 10, TRIES = 24 };

static inline u32 count(void) {
    u32 value;
    asm volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\nsyscall\njr $31\nnop\n.set pop\n");

// Turns until `done` is set, and returns Count as last read before and first read after
// whatever set it.
void spin(volatile u32* done, u32* before, u32* after);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl spin\nspin:\n"
    "lw $10, 0($5)\n"    // What the caller read, if it has come already
    "1: mfc0 $8, $9\n"
    "lw $9, 0($4)\n"
    "beqzl $9, 1b\n"
    "move $10, $8\n"      // Kept only while nothing has come
    "mfc0 $11, $9\n"
    "sw $10, 0($5)\n"
    "jr $31\n"
    "sw $11, 0($6)\n.set pop\n");

static volatile u32 done, entered, left, inside, what;
static s32 sema, sleeper, sleeper_ran;
static volatile u32 sleeper_at;

static int handler(int cause) {
    const u32 in = count();
    (void)cause;
    T1_MODE = 0xC00; // Stopped, and its flags cleared
    if (what == 1) {
        const u32 t = count();
        sys(-0x43, (u32)sema, 0, 0, 0); // iSignalSema, with nobody waiting
        sys(-0x46, (u32)sema, 0, 0, 0); // iPollSema
        inside = count() - t;
    } else if (what == 2) {
        const u32 t = count();
        sys(-0x31, 0, 0, 0, 0); // iReferThreadStatus of the thread interrupted, to nowhere
        inside = count() - t;
    } else if (what == 3) {
        const u32 t = count();
        sys(-0x2F, 0, 0, 0, 0); // GetThreadId, made as a handler would
        inside = count() - t;
    } else if (what == 4) {
        sys(-0x34, (u32)sleeper, 0, 0, 0); // iWakeupThread of a thread above the one interrupted
    }
    entered = in;
    done = 1;
    left = count();
    return 0;
}

// For the other three: nothing of timer 1's.
static int plain(int cause) {
    const u32 in = count();
    (void)cause;
    entered = in;
    done = 1;
    left = count();
    return 0;
}
static void rang(s32 id, u16 time, void* given) {
    const u32 in = count();
    (void)id, (void)time, (void)given;
    entered = in;
    done = 1;
    left = count();
}

static int second(int cause) {
    (void)cause;
    return 0;
}

extern void* _gp;
static void sleeps(void* given) {
    (void)given;
    for (;;) {
        SleepThread();
        sleeper_at = count();
        ++sleeper_ran;
    }
}

#define D9_CHCR (*(volatile u32*)0x1000D400)
#define D9_MADR (*(volatile u32*)0x1000D410)
#define D9_QWC (*(volatile u32*)0x1000D420)
#define D9_SADR (*(volatile u32*)0x1000D480)
static void transfer(int try) {
    static u8 source[16] __attribute__((aligned(16)));
    (void)try;
    done = 0;
    D9_MADR = (u32)source;
    D9_SADR = 0;
    D9_QWC = 1;
    D9_CHCR = 0x100;
}
static void alarm(int try) {
    done = 0;
    sys(0xFC, 2 + (u32)try % 3, (u32)rang, 0, 0); // SetAlarm, in lines of the picture
}
static void blank(int try) {
    (void)try;
    done = 0;
}

static void aim(int try) {
    done = 0;
    T1_MODE = 0xC00;
    T1_COUNT = 0;
    T1_COMP = 3000 + (u32)try * 3; // Bus cycles, two of the EE's each: a few thousand on
    T1_MODE = 0x180 | 0xC00;       // Counting the bus clock, the compare's interrupt on
}

static void (*begin)(int) = aim;
static void measure(const char* name) {
    u32 in = ~0u, out = ~0u, whole = ~0u, call = ~0u, to_thread = ~0u;
    int try;
    for (try = 0; try < TRIES; ++try) {
        u32 before, after;
        sleeper_at = 0;
        before = count();
        begin(try);
        spin(&done, &before, &after);
        if (entered - before < in) in = entered - before;
        if (after - left < out) out = after - left;
        if (after - before < whole) whole = after - before;
        if (inside < call) call = inside;
        if (sleeper_at && sleeper_at - left < to_thread) to_thread = sleeper_at - left;
    }
    printf("time: %s-in %u\n", name, (unsigned)in);
    if (what == 4) {
        printf("time: %s-handler-to-the-woken-thread %u\n", name, (unsigned)to_thread);
        printf("time: %s-whole-with-the-thread's-turn %u\n", name, (unsigned)whole);
    } else {
        printf("time: %s-out %u\n", name, (unsigned)out);
        printf("time: %s-whole %u\n", name, (unsigned)whole);
    }
    if (what >= 1 && what <= 3) {
        printf("time: %s-the-calls-inside %u\n", name, (unsigned)call);
    }
}

int main(void) {
    static u8 stack[4096] __attribute__((aligned(16)));
    ee_sema_t made = {0};
    ee_thread_t thread = {0};
    s32 id, other;

    made.max_count = 100;
    sema = CreateSema(&made);
    thread.func = sleeps;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 1;
    ChangeThreadPriority(GetThreadId(), 40);
    sleeper = CreateThread(&thread);
    StartThread(sleeper, 0); // It runs to its sleep at once: it's above this one

    id = sys(0x10, LINE, (u32)handler, 0, 0);
    sys(0x14, LINE, 0, 0, 0);

    what = 0;
    measure("an-interrupt");
    other = sys(0x10, LINE, (u32)second, (u32)-1, 0);
    measure("with-a-second-handler");
    {
        // More of the same on the line, each added after the last
        static const char* const names[] = {"with-three-handlers", "with-four-handlers",
                                            "with-eight-handlers"};
        static const int counts[] = {3, 4, 8};
        s32 more[8];
        int have = 2, i;
        for (i = 0; i < 3; ++i) {
            for (; have < counts[i]; ++have) {
                more[have] = sys(0x10, LINE, (u32)second, (u32)-1, 0);
            }
            measure(names[i]);
        }
        for (i = 2; i < have; ++i) {
            sys(0x11, LINE, (u32)more[i], 0, 0);
        }
    }
    sys(0x11, LINE, (u32)other, 0, 0);
    what = 1;
    measure("isignal-and-ipoll");
    what = 2;
    measure("irefer-thread-status");
    what = 3;
    measure("get-thread-id");
    what = 4;
    measure("iwakeup-of-a-thread-above");
    printf("time: the-thread-above-ran %d\n", (int)sleeper_ran);

    sys(0x15, LINE, 0, 0, 0);
    sys(0x11, LINE, (u32)id, 0, 0);

    what = 0;
    id = sys(0x12, 9, (u32)plain, 0, 0); // AddDmacHandler, EnableDmac
    sys(0x16, 9, 0, 0, 0);
    begin = transfer;
    measure("a-dma-channel's-end");
    sys(0x17, 9, 0, 0, 0);
    sys(0x13, 9, (u32)id, 0, 0);

    begin = alarm;
    measure("an-alarm");

    id = sys(0x10, 2, (u32)plain, 0, 0);
    other = sys(0x14, 2, 0, 0, 0); // 1 if this is what let it through
    begin = blank;
    measure("the-vertical-blank's-start");
    if (other == 1) {
        sys(0x15, 2, 0, 0, 0);
    }
    sys(0x11, 2, (u32)id, 0, 0);
    printf("time: finished\n");
    SleepThread();
    return 0;
}
