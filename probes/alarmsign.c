// Which of the two libraries' numberings for alarms a call is in, told by its number's sign
// (docs/ee-kernel/alarms.md): 253 made by a thread releases an alarm, as the library in
// games has it, and made from a handler sets one, as PS2SDK's has it; 254 the other way
// round.
//
// This is Tabula's choice and not a console's answer: under Sony's kernel the four numbers
// are whatever code the program's own library put there, and this program's is PS2SDK's.
// So its record is Tabula's, and it isn't for a console or for Sony's kernel (scripts/probe).

#include "probe.h"

enum { K_Set = 0xFC, K_GamesRelease = 0xFD, K_SdkRelease = 0xFE };
enum { LONG = 30000, SHORT = 20 }; // Lines: longer than the probe runs, and a moment

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static volatile int rang[4];
static volatile s32 given[4];

static void rings(s32 id, u16 time, void* argument) {
    (void)id;
    (void)time;
    ++rang[(u32)argument];
}

// Sets another from inside itself, by the number its argument's alarm is to be made with.
static void sets_another(s32 id, u16 time, void* argument) {
    const u32 which = (u32)argument;
    (void)id;
    (void)time;
    ++rang[which];
    given[which] = sys(which == 0 ? -0xFD : -0xFE, SHORT, (u32)rings, which + 2, 0);
}

static void wait_for(volatile int* counter) {
    const u32 start = count_now();
    while (!*counter && count_now() - start < 600000000u) {
    }
}

int main(void) {
    const s32 a = sys(K_Set, LONG, (u32)rings, 2, 0);
    note("253-by-a-thread-releases", SYS1(K_GamesRelease, a) != -1);
    note("a-second-253-finds-it-gone", SYS1(K_GamesRelease, a) == -1);
    const s32 b = sys(K_Set, LONG, (u32)rings, 2, 0);
    note("the-next-set-has-the-number-again", b == a);
    note("254-by-a-thread-releases", SYS1(K_SdkRelease, b) != -1);
    note("a-second-254-finds-it-gone", SYS1(K_SdkRelease, b) == -1);

    sys(K_Set, SHORT, (u32)sets_another, 0, 0);
    wait_for(&rang[2]);
    note("-253-from-a-handler-sets-one", given[0] >= 0);
    note("-253's-rings", rang[2] == 1);
    sys(K_Set, SHORT, (u32)sets_another, 1, 0);
    wait_for(&rang[3]);
    note("-254-from-a-handler-sets-one", given[1] >= 0);
    note("-254's-rings", rang[3] == 1);
    report("alarmsign");
    for (;;) {
        SleepThread();
    }
}
