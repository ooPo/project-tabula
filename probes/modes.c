// The displays SetGsCrt sets other than the two televisions' plain ones: 480p, 1080i, 720p
// and a VGA display, each asked for interlaced and not, with what a program can count of
// them: the horizontal blanks timer 1 counts in two fields, whether the two fields differ, and
// whether the GS's FIELD turns over. The televisions are there to compare. How long the
// fields take is left to experiments/2026-12-07/screen/modes.c, which the emulator doesn't
// give a console's answers to yet.
//
// Then numbers that no display has, 0, 1, 4 and 0x7F, each asked for after PAL not interlaced,
// whose 628 lines nothing else has: whether the display is left as it was. They might stop a
// console. NTSC interlaced is set again at the end.

#include "probe.h"

enum {
    K_SetGsCrt = 0x02, K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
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

static char names[6][2][3][56];

static const char* name(int display, int interlace, int which, const char* called, const char* end) {
    char* to = names[display][interlace][which];
    const char* start = interlace ? "-asked-interlaced" : "-asked-not";
    while (*called) {
        *to++ = *called++;
    }
    while (*start) {
        *to++ = *start++;
    }
    while (*end) {
        *to++ = *end++;
    }
    *to = 0;
    return names[display][interlace][which];
}

int main(void) {
    static const struct {
        const char* called;
        u32 number;
    } displays[6] = {{"ntsc", 0x02}, {"pal", 0x03}, {"480p", 0x50}, {"1080i", 0x51},
                     {"720p", 0x52}, {"vga-640x480-60", 0x1A}};
    s32 handler;
    int display, interlace;

    T1_MODE = 0x83; // Counting horizontal blanks
    handler = sys(K_AddIntcHandler, VBLANK_START, (u32)on_vblank, 0, 0);
    SYS1(K_EnableIntc, VBLANK_START);

    for (display = 0; display < 6; ++display) {
        for (interlace = 1; interlace >= 0; --interlace) {
            const char* called = displays[display].called;
            u32 first, second;
            sys(K_SetGsCrt, (u32)interlace, displays[display].number, 0, 0);
            wait_blanks(2); // Let the display settle
            wait_blanks(KEPT);
            first = (lines_at[2] - lines_at[1]) & 0xFFFF;
            second = (lines_at[3] - lines_at[2]) & 0xFFFF;
            note(name(display, interlace, 0, called, "-lines-in-two-fields"), (s32)(first + second));
            note(name(display, interlace, 1, called, "-fields-differ"), first != second);
            note(name(display, interlace, 2, called, "-field-bit-turns-over"),
                 field_at[1] != field_at[2] && field_at[2] != field_at[3]);
        }
    }
    {
        static const struct {
            u32 number;
            const char* lines;
            const char* differ;
        } unknown[4] = {
            {0x00, "after-pal-not-interlaced-0-lines-in-two-fields", "after-pal-not-interlaced-0-fields-differ"},
            {0x01, "after-pal-not-interlaced-1-lines-in-two-fields", "after-pal-not-interlaced-1-fields-differ"},
            {0x04, "after-pal-not-interlaced-4-lines-in-two-fields", "after-pal-not-interlaced-4-fields-differ"},
            {0x7F, "after-pal-not-interlaced-0x7f-lines-in-two-fields", "after-pal-not-interlaced-0x7f-fields-differ"},
        };
        int i;
        for (i = 0; i < 4; ++i) {
            u32 first, second;
            sys(K_SetGsCrt, 0, 0x03, 0, 0);
            wait_blanks(3);
            sys(K_SetGsCrt, 1, unknown[i].number, 0, 0);
            wait_blanks(2);
            wait_blanks(KEPT);
            first = (lines_at[2] - lines_at[1]) & 0xFFFF;
            second = (lines_at[3] - lines_at[2]) & 0xFFFF;
            note(unknown[i].lines, (s32)(first + second));
            note(unknown[i].differ, first != second);
        }
    }
    sys(K_SetGsCrt, 1, 0x02, 0, 0);

    SYS2(K_RemoveIntcHandler, VBLANK_START, handler);
    report("modes");
    for (;;) {
        SleepThread();
    }
    return 0;
}
