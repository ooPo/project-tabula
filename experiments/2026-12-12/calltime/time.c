// How long a few of the kernel's calls take, in the EE's Count, under whatever BIOS runs it:
// to see what of a remote call's time is the kernel's. Watched in the emulator, not measured.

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
    printf("time: finished\n");
    fflush(stdout); // Under BIOS 2.00 nothing is printed until then
    SleepThread();
    return 0;
}
