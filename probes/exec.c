// What ExecPS2 does: a program names where another starts, with its `gp` and its arguments,
// and the kernel starts it in place of the program that asked. Here the other program is this
// one again, entered at a place of its own that keeps the registers and goes on to PS2SDK's
// start, so the program's second run can say what the first left and what it was given.
//
// What's asked: the registers the new program starts with, the arguments its main gets, which thread it is and at what
// priority, and what's left of the old program's threads, semaphores and interrupt handler.
//
// What's kept between the runs is in .data, which the start-up code leaves alone.
//
// ExecPS2 ends whatever else runs on the EE, a loader's own threads among them: on a console
// it's run with a hand near the reset button.

#include "probe.h"

enum {
    K_ExecPS2 = 0x07, K_AddSbusIntcHandler = 0x0A, K_RemoveSbusIntcHandler = 0x0B, K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_CreateThread = 0x20, K_StartThread = 0x22, K_ChangeThreadPriority = 0x29,
    K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30, K_CreateSema = 0x40,
    K_ReferSemaStatus = 0x47, K_EndOfHeap = 0x3E, K_GetMemorySize = 0x7F,
};
enum { VBLANK_START = 2, SBUS_CAUSE = 2 }; // The cause probes/sbus.c adds one for

extern void* _gp;

// --- Kept from the first run to the second
int run = 1;
u64 at_entry[32] = {1};
s32 first_me = -1, first_sema = -1, first_dormant = -1, first_ready = -1, first_handler = -1;
s32 first_priority = -1;
u32 first_sp = 1;
volatile int handler_calls = 1;
char argument_0[] = "probe:exec";
char argument_1[] = "second";
char* arguments[3] = {argument_0, argument_1, 0};
u8 stacks[2][0x1000] __attribute__((aligned(16))) = {{1}};

void second_entry(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n"
    ".globl second_entry\nsecond_entry:\n"
    "lui $26, %hi(at_entry)\n"
    "addiu $26, $26, %lo(at_entry)\n"
    "sd $1, 8($26)\n sd $2, 16($26)\n sd $3, 24($26)\n"
    "sd $4, 32($26)\n sd $5, 40($26)\n sd $6, 48($26)\n sd $7, 56($26)\n"
    "sd $28, 224($26)\n sd $29, 232($26)\n sd $30, 240($26)\n sd $31, 248($26)\n"
    "mfc0 $27, $12\n"
    "sd $27, 0($26)\n"
    "lui $26, %hi(__start)\n"
    "addiu $26, $26, %lo(__start)\n"
    "jr $26\n"
    "nop\n.set pop\n");

static int on_vblank(int cause) {
    (void)cause;
    ++handler_calls;
    return 0;
}

static void never_runs(void* argument) {
    (void)argument;
    for (;;) {
    }
}

static s32 make(int stack, int priority) {
    ee_thread_t thread = {0};
    thread.func = (void*)never_runs;
    thread.stack = stacks[stack];
    thread.stack_size = sizeof stacks[stack];
    thread.gp_reg = &_gp;
    thread.initial_priority = priority;
    return SYS1(K_CreateThread, &thread);
}

static int same_text(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a, ++b;
    }
    return *a == *b;
}

static void first_run(void) {
    ee_sema_t sema = {0};
    ee_thread_status_t status;
    first_me = SYS0(K_GetThreadId);
    SYS2(K_ChangeThreadPriority, first_me, 64);
    SYS2(K_ReferThreadStatus, first_me, &status);
    first_priority = status.current_priority;
    sema.max_count = 1;
    sema.option = 0x1A7AB; // To know it by: the start-up code makes semaphores of its own
    first_sema = SYS1(K_CreateSema, &sema);
    first_dormant = make(0, 80);
    first_ready = make(1, 80);
    SYS2(K_StartThread, first_ready, 0);
    first_handler = sys(K_AddIntcHandler, VBLANK_START, (u32)on_vblank, 0, 0);
    SYS1(K_EnableIntc, VBLANK_START);
    SYS2(K_AddSbusIntcHandler, SBUS_CAUSE, on_vblank); // Never called: nothing raises the cause
    run = 2;
    {
        register u32 sp __asm__("$29");
        first_sp = sp;
    }
    sys(K_ExecPS2, (u32)second_entry, (u32)&_gp, 2, (u32)arguments);
    run = 3; // ExecPS2 came back
}

int main(int argc, char** argv) {
    ee_sema_t sema = {0};
    ee_thread_status_t status;
    volatile int spin;
    int before;
    s32 me;
    u32 memory;

    if (run == 1) {
        first_run();
    }
    note("exec-returned", run == 3);
    if (run == 3) {
        report("exec");
        for (;;) {
            SleepThread();
        }
    }

    // --- The registers the second run started with
    memory = (u32)SYS0(K_GetMemorySize);
    note("entry-status", (s32)at_entry[0]);
    // $a0 to $a3 as ExecPS2 was called with them: where to start, gp, the count, the arguments
    note("entry-a0-is-where-it-starts", (u32)at_entry[4] == (u32)second_entry);
    note("entry-a1-is-the-gp-given", (u32)at_entry[5] == (u32)&_gp);
    note("entry-a2-is-the-count-given", (u32)at_entry[6] == 2);
    note("entry-a3-is-the-arguments-given", (u32)at_entry[7] == (u32)arguments);
    note("entry-gp-as-given", (u32)at_entry[28] == (u32)&_gp);
    note("entry-sp-under-memory's-top-as-started", (s32)(memory - (u32)at_entry[29]));
    note("entry-sp-is-zero", (u32)at_entry[29] == 0);
    note("entry-sp-is-the-caller's", (u32)at_entry[29] == first_sp);
    note("entry-ra-is-zero", (u32)at_entry[31] == 0);
    note("entry-ra-in-the-program", (u32)at_entry[31] >= 0x00100000 && (u32)at_entry[31] < memory);
    note("entry-ra-is-where-it-starts", (u32)at_entry[31] == (u32)second_entry);
    note("entry-ra-is-what-the-start-up-code-gave", (u32)at_entry[31] == (u32)ExitThread);

    // --- What the start-up code got for main: the kernel gives InitMainThread the arguments
    note("main-count", argc);
    note("main-first-argument-reads-as-given", argc >= 1 && same_text(argv[0], argument_0));
    note("main-second-argument-reads-as-given", argc >= 2 && same_text(argv[1], argument_1));
    note("main-first-argument-is-the-one-given", argc >= 1 && argv[0] == argument_0);

    // --- Which thread it is
    me = SYS0(K_GetThreadId);
    note("thread-is-the-same-number", me == first_me);
    SYS2(K_ReferThreadStatus, me, &status);
    note("priority-before-exec", first_priority);
    note("priority-after", status.current_priority);
    note("first-priority-after", status.initial_priority);
    note("wakeups-after", (s32)status.wakeupCount);

    // --- What's left of the first run's
    note("old-dormant-thread-status", (SYS2(K_ReferThreadStatus, first_dormant, &status), status.status));
    note("old-ready-thread-status", (SYS2(K_ReferThreadStatus, first_ready, &status), status.status));
    // Its number may be a new semaphore's by now, so it's known by what it was made with.
    sema.option = 0;
    note("old-sema-still-there",
         SYS2(K_ReferSemaStatus, first_sema, &sema) == first_sema && sema.option == 0x1A7AB);
    before = handler_calls;
    for (spin = 0; spin < 30000000; ++spin) {
    }
    note("old-handler-still-called", handler_calls != before);
    // Adding answers -1 for a cause that has a handler (probes/sbus.c)
    note("old-sbus-handler-still-there", SYS2(K_AddSbusIntcHandler, SBUS_CAUSE, on_vblank) == -1);
    SYS1(K_RemoveSbusIntcHandler, SBUS_CAUSE);

    report("exec");
    for (;;) {
        SleepThread();
    }
    return 0;
}
