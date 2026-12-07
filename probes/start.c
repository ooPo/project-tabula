// What a program finds of the kernel's once PS2SDK's start-up code has run, asked with calls
// that change nothing: where its heap ends and its first thread's stack lies, how much memory
// the kernel says there is, and what FlushCache and the settings call return.
//
// The start-up code's own calls, InitMainThread and InitHeap, and SetSyscall, which change
// what the kernel holds, aren't made here: they're for a probe that's run with a hand near the
// console.

#include "probe.h"

enum {
    K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30, K_EndOfHeap = 0x3E,
    K_GetOsdConfigParam = 0x4B, K_FlushCache = 0x64, K_GsGetIMR = 0x70, K_GsPutIMR = 0x71, K_GetMemorySize = 0x7F,
};

extern u8 _end[];
extern void* _gp;

int main(void) {
    ee_thread_status_t status;
    u32 config = 0xFFFFFFFF;
    const u32 memory = (u32)SYS0(K_GetMemorySize);
    const u32 heap_end = (u32)SYS0(K_EndOfHeap);
    const s32 me = SYS0(K_GetThreadId);

    note("memory-size", (s32)memory);
    note("end-of-heap-again-is-the-same", (u32)SYS0(K_EndOfHeap) == heap_end);
    note("end-of-heap-is-over-the-program", heap_end >= (u32)_end);
    note("end-of-heap-under-memory-as-started", (s32)(memory - heap_end));

    SYS2(K_ReferThreadStatus, me, &status);
    note("first-thread-stack-is-the-end-of-heap", (u32)status.stack == heap_end);
    note("first-thread-stack-size-as-started", status.stack_size);
    note("first-thread-stack-top-under-memory-as-started",
         (s32)(memory - ((u32)status.stack + (u32)status.stack_size)));
    note("first-thread-gp-is-the-program's", status.gp_reg == (void*)&_gp);
    note("first-thread-function-as-started", (s32)(u32)status.func);
    note("first-thread-initial-priority-as-started", status.initial_priority);
    note("first-thread-wakeup-count", (s32)status.wakeupCount);

    // FlushCache with 1 isn't asked: it stopped the console (docs/discoveries.md).
    note("flush-cache-0-returns", SYS1(K_FlushCache, 0));
    note("flush-cache-2-returns", SYS1(K_FlushCache, 2));

    note("get-osd-config-returns-as-started", SYS1(K_GetOsdConfigParam, &config));
    note("get-osd-config-wrote", config != 0xFFFFFFFF);
    note("get-osd-config-word-as-started", (s32)config);
    {
        const s32 mask = SYS0(K_GsGetIMR);
        note("gs-get-imr-as-started", mask);
        // Putting the mask it has changes nothing
        note("gs-put-imr-returns-the-mask-there-was", SYS1(K_GsPutIMR, mask) == mask);
        note("gs-get-imr-after-put-is-the-same", SYS0(K_GsGetIMR) == mask);
    }

    report("start");
    for (;;) {
        SleepThread();
    }
    return 0;
}
