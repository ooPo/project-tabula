// What Sony's IOP does with the vertical blank's library, seen in the emulator: watched, not
// measured (docs/design.md). The blank is the time between two pictures, about sixty times
// a second; a module asks for a function to be called at its start or its end, or waits for
// either. The module registers handlers, counts their calls over a tenth of a second, and
// says in what order two are called and what each call returns. The EE's half, loader.c,
// loads it.

#include <intrman.h>
#include <loadcore.h>
#include <stdio.h>
#include <thbase.h>
#include <vblank.h>

static volatile int starts, ends, others, seen_arg, seen_context, answer = 1;
static volatile int order[8], ordered;
static volatile unsigned start_at, start_to_end; // The second in the clock's counts

static int at_start(void* arg) {
    iop_sys_clock_t now;
    ++starts;
    seen_arg = (int)arg;
    seen_context = QueryIntrContext();
    GetSystemTime(&now);
    start_at = now.lo;
    if (ordered < 8) {
        order[ordered++] = 1;
    }
    return answer;
}

static int at_end(void* arg) {
    iop_sys_clock_t now;
    ++ends;
    GetSystemTime(&now);
    start_to_end = now.lo - start_at; // Taken here, so whichever came last doesn't matter
    return 1;
}

static int other(void* arg) { // Given 0 at the start, and something else at the end
    ++others;
    if (!arg && ordered < 8) {
        order[ordered++] = 2;
    }
    return 1;
}

static void a_tenth(void) {
    starts = ends = others = 0;
    DelayThread(100000);
}

static unsigned thousandths(void (*wait)(void)) { // How long a wait took
    iop_sys_clock_t before, after;
    GetSystemTime(&before);
    wait();
    GetSystemTime(&after);
    return (after.lo - before.lo) / 36864;
}

int _start(int argc, char* argv[]) {
    printf("watch: register-at-start %d\n", RegisterVblankHandler(0, 0x40, at_start, (void*)0x1234));
    printf("watch: register-the-same-again %d\n", RegisterVblankHandler(0, 0x40, at_start, (void*)0x1234));
    printf("watch: register-at-end %d\n", RegisterVblankHandler(1, 0x40, at_end, 0));
    printf("watch: register-at-neither %d\n", RegisterVblankHandler(2, 0x40, other, (void*)1));
    a_tenth();
    printf("watch: in-a-tenth-of-a-second starts-5-to-7 %d ends-5-to-7 %d\n", starts >= 5 && starts <= 7,
           ends >= 5 && ends <= 7);
    printf("watch: handler-given %x in-interrupt %d\n", seen_arg, seen_context);
    // From a start to the end after it, in thousandths of a second
    const unsigned gap = start_to_end / 36864;
    printf("watch: start-to-end under-3-ms %d, or over-13 %d\n", gap < 3, gap > 13 && gap < 18);

    // Two at the start: one of a better priority registered after, and the order they go in
    printf("watch: register-another-with-a-lower-number %d\n", RegisterVblankHandler(0, 0x20, other, 0));
    ordered = 0;
    a_tenth();
    printf("watch: the-order-they-ran %d %d %d %d\n", order[0], order[1], order[2], order[3]);
    printf("watch: release-it %d\n", ReleaseVblankHandler(0, other));
    printf("watch: register-it-with-a-higher-number %d\n", RegisterVblankHandler(0, 0x60, other, 0));
    ordered = 0;
    a_tenth();
    printf("watch: the-order-they-ran %d %d %d %d\n", order[0], order[1], order[2], order[3]);

    // A handler that answers 0, with another after it at the start only
    printf("watch: release-the-other-at-the-end %d\n", ReleaseVblankHandler(2, other));
    answer = 0;
    a_tenth();
    printf("watch: answering-0 it-ran %d times, and the-one-after-it 5-to-7 %d\n", starts,
           others >= 5 && others <= 7);
    answer = 1;

    // The four waits, which answer nothing: how long each takes after a start
    WaitVblankStart();
    printf("watch: start-to-start took-15-to-18-ms %d\n", thousandths(WaitVblankStart) >= 15 &&
                                                              thousandths(WaitVblankStart) <= 18);
    WaitVblankStart();
    const unsigned to_end = thousandths(WaitVblankEnd);
    printf("watch: start-to-end under-3-ms %d, or over-13 %d\n", to_end < 3, to_end > 13 && to_end < 18);
    WaitVblankStart();
    const unsigned in_blank = thousandths(WaitVblank);
    WaitVblankStart();
    const unsigned out_of_blank = thousandths(WaitNonVblank);
    printf("watch: after-a-start wait-for-blank under-1-ms %d, for-no-blank under-3-ms %d\n", in_blank < 1,
           out_of_blank < 3);
    printf("watch: release %d", ReleaseVblankHandler(0, at_start));
    printf(" again %d", ReleaseVblankHandler(0, at_start));
    printf(" the-other %d", ReleaseVblankHandler(0, other));
    printf(" at-end %d", ReleaseVblankHandler(1, at_end));
    printf(" one-not-there %d\n", ReleaseVblankHandler(1, other));
    a_tenth();
    printf("watch: after-release starts %d ends %d\n", starts, ends);
    return MODULE_RESIDENT_END;
}
