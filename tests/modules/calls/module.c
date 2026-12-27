// What Sony's IOP gives a module as it's started and answers to the few calls Project
// Emotion's timing module makes, seen in the emulator: watched, not measured
// (docs/design.md). The EE's half, loader.c, loads it from host:.

#include <intrman.h>
#include <loadcore.h>
#include <modload.h>
#include <stdio.h>
#include <sysclib.h>
#include <timrman.h>

static u32 status(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $12" : "=r"(value));
    return value;
}

int _start(int argc, char* argv[]) {
    register u32 gp __asm__("gp");
    u32 sp;
    int state = 0x1234, again = 0x1234, i;
    char text[64];
    __asm__ volatile("move %0, $sp" : "=r"(sp));

    printf("watch: start-is-at %08x\n", (unsigned)_start);
    printf("watch: gp %08x sp %08x status %08x\n", (unsigned)gp, (unsigned)sp, (unsigned)status());
    printf("watch: argc %d\n", argc);
    for (i = 0; i < argc; ++i) {
        printf("watch: argv-%d at %08x is '%s'\n", i, (unsigned)argv[i], argv[i]);
    }
    // Started with arguments, it loads itself once more with another and says its own
    // again: whether a module's arguments outlast the start of another
    if (argc == 4) {
        int result = 0;
        const int id = LoadStartModule("host:module.irx", 3, "in", &result);
        printf("watch: a-module-loaded-from-a-start is-above-0 %d result %d\n", id > 0, result);
        for (i = 0; i < argc; ++i) {
            printf("watch: argv-%d after is '%s'\n", i, argv[i]);
        }
    }
    i = printf("watch: twelve\n");
    printf("watch: printf-returns %d\n", i);
    i = sprintf(text, "%d %u %x %08X %s %c %5d|%-5d|%05d", -1, 2u, 0xABCu, 0xABCu, "s", 'c', 42, 42, 42);
    printf("watch: sprintf-returns %d '%s'\n", i, text);

    i = CpuSuspendIntr(&state);
    printf("watch: suspend-returns %d state %08x status %08x\n", i, (unsigned)state, (unsigned)status());
    i = CpuSuspendIntr(&again);
    printf("watch: suspend-again-returns %d state %08x\n", i, (unsigned)again);
    i = CpuResumeIntr(again);
    printf("watch: resume-inner-returns %d status %08x\n", i, (unsigned)status());
    i = CpuResumeIntr(state);
    printf("watch: resume-returns %d status %08x\n", i, (unsigned)status());

    static const int asks[][3] = {{1, 32, 1}, {1, 32, 1}, {1, 32, 1}, {1, 32, 1},
                                  {1, 16, 1}, {1, 16, 1}, {3, 16, 1}, {3, 16, 1},
                                  {2, 16, 1}, {2, 16, 1}, {1, 32, 256}, {1, 16, 8},
                                  {0, 32, 1}, {1, 8, 1}};
    for (i = 0; i < 14; ++i) {
        const int timer = AllocHardTimer(asks[i][0], asks[i][1], asks[i][2]);
        printf("watch: alloc source %d size %d prescale %d returns %d\n", asks[i][0], asks[i][1],
               asks[i][2], timer);
        if (timer >= 0 && i < 4) {
            SetTimerMode(timer, 0);
            const u32 before = GetTimerCounter(timer);
            const u32 after = GetTimerCounter(timer);
            printf("watch:   counts %d\n", after != before);
        }
    }
    printf("watch: counter-of-none %08x\n", (unsigned)GetTimerCounter(99));
    printf("watch: finished\n");
    return 1; // Not kept
}
