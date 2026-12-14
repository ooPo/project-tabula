// What Sony's IOP does with a module's interrupt handlers, seen in the emulator: watched, not
// measured (docs/design.md). The module takes the line of one of the IOP's timers, the third,
// which nothing else was seen to use, sets the timer going by its registers so that the line
// is raised about every 54 microseconds, and says what a handler is called with, what its
// answer does, and what each of intrman's calls returns. The EE's half, loader.c, loads it.

#include <intrman.h>
#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>

#define TIMER_MODE (*(volatile unsigned short*)0xBF801124)
#define TIMER_TARGET (*(volatile unsigned short*)0xBF801128)
enum {
    LINE = 6,          // The third timer's (PS2SDK's public IOP_IRQ_RTC2)
    ROUND_AGAIN = 0x58 // Back to 0 at the target, the line raised there, again and again
};

static volatile int calls, seen_arg, seen_context, answer = 1;
static volatile int wake, woke_returned;
static int sleeper;
static volatile int wakeups;

static int handler(void* arg) {
    ++calls;
    seen_arg = (int)arg;
    seen_context = QueryIntrContext();
    if (wake) {
        woke_returned = iWakeupThread(sleeper);
    }
    return answer;
}

static void sleeps(void* arg) {
    for (;;) {
        SleepThread();
        ++wakeups;
    }
}

static int a_while(void) { // Five thousandths of a second, and how often the handler ran in it
    calls = 0;
    DelayThread(5000);
    return calls;
}

int _start(int argc, char* argv[]) {
    int was = -1;
    printf("watch: register-a-line-there-isn't %d\n", RegisterIntrHandler(99, 1, handler, 0));
    printf("watch: register %d\n", RegisterIntrHandler(LINE, 1, handler, (void*)0x1234));
    printf("watch: register-again %d\n", RegisterIntrHandler(LINE, 1, handler, (void*)0x5678));
    TIMER_TARGET = 2000;
    TIMER_MODE = ROUND_AGAIN;
    printf("watch: calls-before-the-line-is-let-through %d\n", a_while());
    printf("watch: enable %d\n", EnableIntr(LINE));
    printf("watch: calls-in-a-while-over-50 %d\n", a_while() > 50);
    printf("watch: handler-given %x in-interrupt %d\n", seen_arg, seen_context);
    printf("watch: in-interrupt-outside %d\n", QueryIntrContext());

    answer = 0; // A handler that answers 0
    DelayThread(1000);
    printf("watch: calls-in-a-while-after-answering-0 %d\n", a_while());
    printf("watch: enable-after-answering-0 %d\n", EnableIntr(LINE));
    DelayThread(1000);
    printf("watch: calls-in-a-while-after-that %d\n", a_while());
    answer = 1;
    printf("watch: enable-with-answer-1 %d\n", EnableIntr(LINE));
    printf("watch: calls-in-a-while-over-50 %d\n", a_while() > 50);

    printf("watch: disable %d", DisableIntr(LINE, &was));
    printf(" was %d\n", was);
    printf("watch: calls-in-a-while-disabled %d\n", a_while());
    was = -1;
    printf("watch: disable-again %d", DisableIntr(LINE, &was));
    printf(" was %d\n", was);
    was = -1;
    printf("watch: disable-a-line-with-no-handler %d", DisableIntr(5, &was));
    printf(" was %d\n", was);
    printf("watch: disable-a-line-there-isn't %d\n", DisableIntr(99, &was));
    printf("watch: enable-a-line-there-isn't %d\n", EnableIntr(99));

    static iop_thread_t thread = {TH_C, 0, sleeps, 0x800, 20};
    sleeper = CreateThread(&thread);
    StartThread(sleeper, 0);
    wake = 1;
    EnableIntr(LINE);
    a_while();
    DisableIntr(LINE, &was);
    wake = 0;
    printf("watch: a-thread-woken-from-the-handler-over-50-times %d wakeup-returned %d\n",
           wakeups > 50, woke_returned);

    // A line's number with higher bits added, as Sony's own modules were seen to pass
    printf("watch: enable-with-0x200-added %d", EnableIntr(LINE | 0x200));
    printf(" calls-in-a-while-over-50 %d\n", a_while() > 50);
    was = -1;
    printf("watch: disable-with-0x200-added %d", DisableIntr(LINE | 0x200, &was));
    printf(" was %d\n", was);
    printf("watch: enable-with-0x100-added %d", EnableIntr(LINE | 0x100));
    DisableIntr(LINE, &was);
    printf(" with-0x400 %d", EnableIntr(LINE | 0x400));
    DisableIntr(LINE, &was);
    printf(" register-with-0x200 %d\n", RegisterIntrHandler(LINE | 0x200, 1, handler, 0));
    printf("watch: release %d\n", ReleaseIntrHandler(LINE));
    printf("watch: release-again %d\n", ReleaseIntrHandler(LINE));
    printf("watch: release-a-line-there-isn't %d\n", ReleaseIntrHandler(99));
    printf("watch: enable-with-no-handler-and-the-timer-stopped ");
    TIMER_MODE = 0;
    printf("%d\n", EnableIntr(LINE));
    DisableIntr(LINE, &was);
    for (int mode = 0; mode <= 3; ++mode) {
        printf("watch: register-with-mode-%d %d", mode, RegisterIntrHandler(LINE, mode, handler, 0));
        printf(" release %d\n", ReleaseIntrHandler(LINE));
    }
    static const int lines[] = {-1, 26, 31, 43, 44, 45, 46, 47, 48, 62, 63, 64}; // Which numbers are lines
    for (unsigned i = 0; i < sizeof lines / sizeof lines[0]; ++i) {
        const int got = RegisterIntrHandler(lines[i], 1, handler, 0);
        printf("watch: register-line-%d %d\n", lines[i], got);
        if (got == 0) {
            ReleaseIntrHandler(lines[i]);
        }
    }
    // A DMA channel's line: what letting it through and stopping it change in its
    // controller's word, with each of the bits Sony's own modules add to the number. On
    // channels with nothing going: PIO's on the first controller, the expansion bay's and
    // the pad port's way out on the second. The word is put back after each.
    static const int channels[] = {37, 41, 45};
    static const int added[] = {0, 0x100, 0x200, 0x400};
    for (unsigned i = 0; i < sizeof channels / sizeof channels[0]; ++i) {
        volatile unsigned* word = (volatile unsigned*)(channels[i] < 39 ? 0xBF8010F4 : 0xBF801574);
        for (unsigned j = 0; j < sizeof added / sizeof added[0]; ++j) {
            const unsigned before = *word & 0x00FFFFFF;
            const int enabled = EnableIntr(channels[i] | added[j]);
            const unsigned during = *word & 0x00FFFFFF;
            const int disabled = DisableIntr(channels[i] | added[j], &was);
            const unsigned after = *word & 0x00FFFFFF;
            *word = before;
            printf("watch: dma-line-%d with-%x: enable %d sets %06x; disable %d leaves-set %06x\n",
                   channels[i], added[j], enabled, during & ~before, disabled, after & ~before);
        }
    }
    printf("watch: all-interrupts-off %d", CpuDisableIntr());
    printf(" off-again %d", CpuDisableIntr());
    printf(" on %d", CpuEnableIntr());
    printf(" on-again %d\n", CpuEnableIntr());
    return MODULE_RESIDENT_END;
}
