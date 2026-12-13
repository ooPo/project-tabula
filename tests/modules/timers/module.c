// What Sony's IOP answers when a module asks for one of the six timers, seen in the
// emulator: watched, not measured (docs/design.md). A timer is asked for by what it counts
// (1 the IOP's clock, 2 the picture's dots, 4 its lines), how wide it is (16 or 32 bits) and
// the most it must divide by. The module asks, says what number each ask got and which
// interrupt's line that number has, and gives every timer back. The EE's half, loader.c,
// loads it.

#include <loadcore.h>
#include <stdio.h>
#include <timrman.h>

int _start(int argc, char* argv[]) {
    static const int asks[][3] = {{1, 32, 1}, {1, 32, 1}, {1, 32, 1},   {1, 32, 1},  {1, 16, 1},
                                  {1, 16, 1}, {1, 16, 1}, {1, 16, 256}, {1, 32, 256}, {2, 16, 1},
                                  {4, 16, 1}, {4, 32, 1}, {3, 16, 1},   {1, 8, 1},   {1, 32, 16},
                                  {1, 16, 16}, {1, 32, 257}};
    enum { ASKS = sizeof asks / sizeof asks[0] };
    static int got[ASKS];
    printf("watch: refer-with-none-taken source-1-32 %d source-1-16 %d source-4-16 %d\n",
           ReferHardTimer(1, 32, 0, 0), ReferHardTimer(1, 16, 0, 0), ReferHardTimer(4, 16, 0, 0));
    for (int i = 0; i < ASKS; ++i) {
        got[i] = AllocHardTimer(asks[i][0], asks[i][1], asks[i][2]);
        printf("watch: ask source %d bits %d divide %d: %d", asks[i][0], asks[i][1], asks[i][2], got[i]);
        if (got[i] > 0) {
            printf(" line %d", GetHardTimerIntrCode(got[i]));
            if (i >= 4) { // Given back at once, but for the first four of the clock's 32 bits
                printf(" back %d", FreeHardTimer(got[i]));
            }
        }
        printf("\n");
    }
    printf("watch: refer-with-those-taken source-1-32 %d, modes 1-of-1 %d 0-of-1 %d\n",
           ReferHardTimer(1, 32, 0, 0), ReferHardTimer(1, 32, 1, 1), ReferHardTimer(1, 32, 0, 1));
    for (int i = 0; i < 4; ++i) {
        if (got[i] > 0) {
            printf("watch: back %d", FreeHardTimer(got[i]));
            printf(" again %d\n", FreeHardTimer(got[i]));
        }
    }
    printf("watch: back-a-number-never-given %d, its line %d\n", FreeHardTimer(77), GetHardTimerIntrCode(77));
    // A timer's registers by the library's calls: the mode, the count and what it counts to
    const int timer = AllocHardTimer(1, 32, 1);
    volatile unsigned* registers = (volatile unsigned*)((unsigned)timer << 2);
    SetTimerMode(timer, 0);
    SetTimerCompare(timer, 0x00123456);
    printf("watch: compare-set: read-by-the-call %x, in-the-register %x\n",
           (unsigned)GetTimerCompare(timer), registers[2]);
    SetTimerCounter(timer, 0x40000000);
    printf("watch: counter-set: read-by-the-call-is-a-little-more %d\n",
           GetTimerCounter(timer) - 0x40000000u < 0x100000);
    SetTimerMode(timer, 0x50);
    printf("watch: mode-0x50: status-by-the-call %x\n", (unsigned)GetTimerStatus(timer));
    SetTimerMode(timer, 0);
    printf("watch: mode-0: status-by-the-call %x\n", (unsigned)GetTimerStatus(timer));
    printf("watch: of-a-number-never-given: status %x compare %x counter %x\n",
           (unsigned)GetTimerStatus(77), (unsigned)GetTimerCompare(77), (unsigned)GetTimerCounter(77));
    FreeHardTimer(timer);
    return MODULE_RESIDENT_END;
}
