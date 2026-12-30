// Whether Sony's kernel leaves the FPU off for a thread that hasn't used it, and turns it on
// at the thread's first FPU instruction: what a kernel does that keeps the FPU's registers
// only for the threads that use them. A thread reads Status as it starts, before any FPU
// instruction of its own, and again after another thread that has used the FPU has run;
// then it uses the FPU itself and reads Status once more. Bit 29 is the FPU's.
// `run` builds it and runs it under Sony's BIOS in the emulator. Watched, not measured.
#include <kernel.h>
#include <stdio.h>
static unsigned status(void) {
    unsigned value;
    __asm__ volatile("mfc0 %0, $12" : "=r"(value));
    return value;
}
static int gate, back;
static unsigned seen[4];
static volatile float number = 1.5f;
static void quiet(void* arg) {
    seen[0] = status();
    WaitSema(gate);
    seen[1] = status();
    number = number * 3.0f; // Its first FPU instruction
    seen[2] = status();
    SignalSema(back);
    ExitDeleteThread();
}
int main(void) {
    static char stack[0x2000] __attribute__((aligned(16)));
    ee_sema_t sema = {0};
    ee_thread_t thread = {0};
    unsigned first = status(), after;
    sema.max_count = 1;
    gate = CreateSema(&sema);
    back = CreateSema(&sema);
    thread.func = quiet;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 0x20;
    ChangeThreadPriority(GetThreadId(), 0x40);
    StartThread(CreateThread(&thread), 0); // Above this one: it runs to its wait
    number = number * 2.0f + 0.25f;        // This thread uses the FPU
    SignalSema(gate);
    WaitSema(back);
    after = status();
    printf("fpu: the first thread as it started %08x, and at the end %08x\n", first, after);
    printf("fpu: a new thread before any FPU instruction %08x\n", seen[0]);
    printf("fpu: the same after another thread used the FPU %08x\n", seen[1]);
    printf("fpu: the same after its own first FPU instruction %08x\n", seen[2]);
    printf("fpu: finished\n");
    for (;;) SleepThread();
}
