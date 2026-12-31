// How long the kernel's calls take, in the EE's Count, under whatever BIOS runs it: the least
// of 16 tries of each. It began as a few calls, to see what of a remote call's time is the
// kernel's, and has since the rest of those Tabula's kernel answers by its shorter ways and
// the ones that take a second thread. `run` builds it and runs it under Sony's BIOS and on
// Tabula's image; watched.txt has what came, and docs/ee-kernel/speed.md what was made of it.
// Watched in the emulator, not measured: never run on a console.

#include <kernel.h>
#include <sifrpc.h>
#include <stdio.h>
#include <tamtypes.h>

static u32 count(void) {
    u32 value;
    asm volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

#define TIME(name, code)                                                                           \
    do {                                                                                           \
        u32 best = ~0u;                                                                            \
        for (int round = 0; round < 16; ++round) {                                                 \
            const u32 before = count();                                                            \
            code;                                                                                  \
            const u32 took = count() - before;                                                     \
            if (took < best) {                                                                     \
                best = took;                                                                       \
            }                                                                                      \
        }                                                                                          \
        printf("time: %s %u\n", name, (unsigned)best);                                             \
    } while (0)

// A call by its number, as the probes make them (probes/probe.h): the kernel's own, where
// PS2SDK's function of the name may do more.
s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\n"
    "sys:\n"
    "move $3, $4\n"
    "move $4, $5\n"
    "move $5, $6\n"
    "move $6, $7\n"
    "move $7, $8\n"
    "syscall\n"
    "jr $31\n"
    "nop\n.set pop\n");

extern void* _gp;
static void runs(void* given) {
    (void)given;
}

// The rest of the calls Tabula's kernel answers by its short way (ee/syscall.c), each by its
// number and each leaving things as they were. Two interrupts and a channel are given a
// handler first: Sony's kernel stops at an interrupt that comes with none.
static int nothing(int cause) {
    (void)cause;
    return 0;
}
// The link's sending, SifSetDma: 64 bytes, and then 2,048, to memory the IOP lent, each
// waited out before the next so that the call finds the channel idle. Only the call is timed.
#include <iopheap.h>
static void sending(void) {
    static u8 sent[2048] __attribute__((aligned(64)));
    static const struct { const char* name; int size; } cases[] = {
        {"call-sif-set-dma-64-bytes", 64}, {"call-sif-set-dma-2048-bytes", 2048}};
    SifInitRpc(0);
    SifInitIopHeap();
    void* lent = SifAllocIopHeap(2048);
    if (!lent) {
        printf("time: call-sif-set-dma none-lent\n");
        return;
    }
    for (unsigned which = 0; which < 2; ++which) {
        struct { void* from; void* to; int size; int attributes; } transfer = {sent, lent, cases[which].size, 0};
        u32 best = ~0u;
        for (int round = 0; round < 16; ++round) {
            const u32 before = count();
            const s32 id = sys(0x77, (u32)&transfer, 1, 0, 0);
            const u32 took = count() - before;
            if (took < best) {
                best = took;
            }
            for (int waited = 0; waited < 1000000 && sys(0x76, (u32)id, 0, 0, 0) >= 0; ++waited) {
            }
        }
        printf("time: %s %u\n", cases[which].name, (unsigned)best);
    }
}

static void more(int sema) {
    static u8 stack[4096] __attribute__((aligned(16)));
    static ee_thread_status_t status;
    static ee_sema_t about;
    ee_thread_t thread = {0};
    thread.func = runs;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 32;
    const s32 me = sys(0x2F, 0, 0, 0, 0);
    const s32 for_line = sys(0x10, 3, (u32)nothing, 0, 0);
    const s32 for_channel = sys(0x12, 8, (u32)nothing, 0, 0);
    const s32 line_was_off = sys(0x14, 3, 0, 0, 0);
    const s32 channel_was_off = sys(0x16, 8, 0, 0, 0);
    TIME("call-get-thread-id", sys(0x2F, 0, 0, 0, 0));
    TIME("call-get-memory-size", sys(0x7F, 0, 0, 0, 0));
    TIME("call-gs-get-imr", sys(0x70, 0, 0, 0, 0));
    TIME("call-gs-put-imr-as-it-was", sys(0x71, (u32)sys(0x70, 0, 0, 0, 0), 0, 0, 0));
    TIME("call-sif-get-reg", sys(0x7A, 4, 0, 0, 0));
    TIME("call-sif-dma-stat", sys(0x76, 0, 0, 0, 0));
    TIME("call-flush-cache-0", sys(0x64, 0, 0, 0, 0));
    TIME("call-disable-and-enable-intc", sys(0x15, 3, 0, 0, 0); sys(0x14, 3, 0, 0, 0));
    TIME("call-idisable-and-ienable-intc", sys(-0x1B, 3, 0, 0, 0); sys(-0x1A, 3, 0, 0, 0));
    TIME("call-disable-and-enable-dmac", sys(0x17, 8, 0, 0, 0); sys(0x16, 8, 0, 0, 0));
    TIME("call-idisable-and-ienable-dmac", sys(-0x1D, 8, 0, 0, 0); sys(-0x1C, 8, 0, 0, 0));
    TIME("call-refer-thread-status", sys(0x30, (u32)me, (u32)&status, 0, 0));
    TIME("call-irefer-thread-status", sys(-0x31, (u32)me, (u32)&status, 0, 0));
    TIME("call-change-priority-to-what-it-is", sys(0x29, (u32)me, (u32)status.current_priority, 0, 0));
    TIME("call-create-and-delete-thread", sys(0x21, (u32)sys(0x20, (u32)&thread, 0, 0, 0), 0, 0, 0));
    // Not timed: waking and sleeping. A thread can't wake itself, and stopped here for good
    // under both kernels when it slept after trying.
    TIME("call-signal-and-poll", sys(0x42, (u32)sema, 0, 0, 0); sys(0x45, (u32)sema, 0, 0, 0));
    TIME("call-isignal-and-ipoll", sys(-0x43, (u32)sema, 0, 0, 0); sys(-0x46, (u32)sema, 0, 0, 0));
    TIME("call-signal-and-wait", sys(0x42, (u32)sema, 0, 0, 0); sys(0x44, (u32)sema, 0, 0, 0));
    TIME("call-refer-sema-status", sys(0x47, (u32)sema, (u32)&about, 0, 0));
    TIME("call-irefer-sema-status", sys(-0x48, (u32)sema, (u32)&about, 0, 0));
    TIME("call-create-and-delete-sema", sys(0x41, (u32)sys(0x40, (u32)&about, 0, 0, 0), 0, 0, 0));
    if (line_was_off) {
        sys(0x15, 3, 0, 0, 0);
    }
    if (channel_was_off) {
        sys(0x17, 8, 0, 0, 0);
    }
    sys(0x11, 3, (u32)for_line, 0, 0);
    sys(0x13, 8, (u32)for_channel, 0, 0);
}

// The calls that take a second thread. One below the caller's priority is started and never
// runs, to be suspended, resumed, woken and ended. Two above it take over the moment they
// can: one sleeps and one waits on a semaphore, so waking or signalling goes to it and
// comes back when it sleeps or waits again, which is two changes of thread.
static int waited_on;
static void sleeps(void* given) {
    (void)given;
    for (;;) {
        sys(0x32, 0, 0, 0, 0);
    }
}
static void waits(void* given) {
    (void)given;
    for (;;) {
        sys(0x44, (u32)waited_on, 0, 0, 0);
    }
}
static s32 made(void (*function)(void*), int priority) {
    static u8 stacks[3][4096] __attribute__((aligned(16)));
    static int count;
    ee_thread_t thread = {0};
    thread.func = function;
    thread.stack = stacks[count++];
    thread.stack_size = sizeof stacks[0];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    return sys(0x20, (u32)&thread, 0, 0, 0);
}
static void with_others(void) {
    static ee_thread_status_t status;
    ee_sema_t sema = {0};
    sema.max_count = 1;
    waited_on = CreateSema(&sema);
    sys(0x30, 0, (u32)&status, 0, 0);
    const int mine = status.current_priority;
    const s32 below = made(runs, mine + 1);
    TIME("call-start-and-terminate-one-below", sys(0x22, (u32)below, 0, 0, 0); sys(0x25, (u32)below, 0, 0, 0));
    sys(0x22, (u32)below, 0, 0, 0);
    TIME("call-suspend-and-resume-one-below", sys(0x37, (u32)below, 0, 0, 0); sys(0x39, (u32)below, 0, 0, 0));
    TIME("call-wakeup-and-cancel-one-below", sys(0x33, (u32)below, 0, 0, 0); sys(0x35, (u32)below, 0, 0, 0));
    TIME("call-iwakeup-and-cancel-one-below", sys(-0x34, (u32)below, 0, 0, 0); sys(0x35, (u32)below, 0, 0, 0));
    const s32 sleeper = made(sleeps, mine - 1);
    sys(0x22, (u32)sleeper, 0, 0, 0); // Runs at once, and sleeps
    TIME("call-wakeup-one-above-and-back", sys(0x33, (u32)sleeper, 0, 0, 0));
    const s32 waiter = made(waits, mine - 1);
    sys(0x22, (u32)waiter, 0, 0, 0); // Runs at once, and waits
    TIME("call-signal-one-above-and-back", sys(0x42, (u32)waited_on, 0, 0, 0));
    sys(0x25, (u32)below, 0, 0, 0);
    sys(0x25, (u32)sleeper, 0, 0, 0);
    sys(0x25, (u32)waiter, 0, 0, 0);
}

int main(void) {
    ee_sema_t sema = {0};
    sema.max_count = 1;
    static u8 buffer[64] __attribute__((aligned(64)));
    int id = CreateSema(&sema);
    TIME("nothing", );
    TIME("get-thread-id", GetThreadId());
    TIME("signal-and-poll", SignalSema(id); PollSema(id));
    TIME("signal-and-wait", SignalSema(id); WaitSema(id));
    TIME("create-and-delete", DeleteSema(CreateSema(&sema)));
    TIME("write-back-64", SifWriteBackDCache(buffer, 64));
    TIME("di-ei", DI(); EI());
    TIME("flush-cache-0", FlushCache(0));
    TIME("sif-get-reg", SifGetReg(4));
    more(id);
    with_others();
    sending();
    printf("time: finished\n");
    fflush(stdout); // Under BIOS 2.00 nothing is printed until then
    SleepThread();
    return 0;
}
