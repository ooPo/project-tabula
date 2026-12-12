// What SetGsVParam does: a call with one number that every game's start makes. Asked: what it
// and GetGsVParam return, and what a display set afterwards has that it didn't: its lines,
// its time and its FIELD, for NTSC and PAL, interlaced and not, after SetGsVParam with 0 and
// with 1. The kernel is left with the number it started with, and NTSC interlaced: a
// console on a component cable has no picture with the other.
//
// Timer 1 counts the display's lines. PAL is asked of an NTSC console too: its kernel sets it.

#include "probe.h"

enum {
    K_SetGsCrt = 0x02, K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_GetGsVParam = 0x4D, K_SetGsVParam = 0x4F,
};
enum { VBLANK_START = 2 };

#define T1_COUNT (*(volatile u32*)0x10000800)
#define T1_MODE (*(volatile u32*)0x10000810)
#define GS_CSR (*(volatile u64*)0x12001000)

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

enum { KEPT = 5 };
static volatile int blanks;
static volatile u32 lines_at[KEPT], cycles_at[KEPT], field_at[KEPT];

static int on_vblank(int cause) {
    (void)cause;
    if (blanks < KEPT) {
        lines_at[blanks] = T1_COUNT & 0xFFFF;
        cycles_at[blanks] = count_now();
        field_at[blanks] = (u32)(GS_CSR >> 13) & 1;
    }
    ++blanks;
    return 0;
}

// Waits for `wanted` vertical blanks from now, two seconds at most.
static void wait_blanks(int wanted) {
    const u32 start = count_now();
    blanks = 0;
    while (blanks < wanted && count_now() - start < 600000000u) {
    }
}

static char names[2][4][4][80];

static const char* name(int param, int display, int which, const char* called, const char* end) {
    char* to = names[param][display][which];
    const char* start = param ? "after-1-" : "after-0-";
    while (*start) {
        *to++ = *start++;
    }
    while (*called) {
        *to++ = *called++;
    }
    while (*end) {
        *to++ = *end++;
    }
    *to = 0;
    return names[param][display][which];
}

static void ask(int param, int display, const char* called, s32 interlace, s32 mode) {
    u32 first, second;
    sys(K_SetGsCrt, (u32)interlace, (u32)mode, 0, 0);
    wait_blanks(2); // Let the mode settle
    wait_blanks(KEPT);
    first = (lines_at[2] - lines_at[1]) & 0xFFFF;
    second = (lines_at[3] - lines_at[2]) & 0xFFFF;
    note(name(param, display, 0, called, "-lines-in-two-fields"), (s32)(first + second));
    note(name(param, display, 1, called, "-fields-differ-in-lines"), first != second);
    note(name(param, display, 2, called, "-field-bit-turns-over"),
         field_at[1] != field_at[2] && field_at[2] != field_at[3]);
    note(name(param, display, 3, called, "-cycles-in-two-fields-in-ten-thousands"),
         (s32)((cycles_at[3] - cycles_at[1] + 5000) / 10000));
}

int main(void) {
    s32 handler;
    int param;
    s32 started;

    T1_MODE = 0x83; // Counting the display's lines
    handler = sys(K_AddIntcHandler, VBLANK_START, (u32)on_vblank, 0, 0);
    SYS1(K_EnableIntc, VBLANK_START);

    started = SYS0(K_GetGsVParam);
    note("get-as-started", started);
    for (param = 0; param < 2; ++param) {
        // What the call returns isn't its own: BIOS 1.10 and 1.60 differ in it
        note(param ? "set-1-returns-as-started" : "set-0-returns-as-started",
             SYS1(K_SetGsVParam, param));
        // GetGsVParam's lowest bit is the number set; the bits above differ between BIOSes
        note(param ? "get-after-set-1-as-started" : "get-after-set-0-as-started",
             SYS0(K_GetGsVParam));
        note(param ? "get-after-set-1-lowest-bit" : "get-after-set-0-lowest-bit",
             SYS0(K_GetGsVParam) & 1);
        ask(param, 0, "ntsc-interlaced", 1, 2);
        ask(param, 1, "ntsc-not-interlaced", 0, 2);
        ask(param, 2, "pal-interlaced", 1, 3);
        ask(param, 3, "pal-not-interlaced", 0, 3);
    }
    SYS1(K_SetGsVParam, started & 1);
    sys(K_SetGsCrt, 1, 2, 0, 0);

    SYS2(K_RemoveIntcHandler, VBLANK_START, handler);
    report("vparam");
    for (;;) {
        SleepThread();
    }
    return 0;
}
