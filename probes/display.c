// What the display's calls do, as far as a program can see without looking at the screen. The
// GS's registers for a display mode can't be read back, so what SetGsCrt leaves is asked by
// its effects: how many of the display's lines a field has, how long a field takes, and
// whether the GS's FIELD bit turns over.
//
// The modes asked for are NTSC's alone, interlaced and not: what this console's display is.
// Timer 1 counts lines for it.

#include "probe.h"

enum {
    K_SetGsCrt = 0x02, K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
};
enum { VBLANK_START = 2, NTSC = 2 };

#define T1_COUNT (*(volatile u32*)0x10000800)
#define T1_MODE (*(volatile u32*)0x10000810)
#define GS_CSR (*(volatile u64*)0x12001000)

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

enum { KEPT = 6 };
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

static char names[4][6][64];

static const char* name(int mode, int which, const char* start, const char* end) {
    char* to = names[mode][which];
    while (*start) {
        *to++ = *start++;
    }
    while (*end) {
        *to++ = *end++;
    }
    *to = 0;
    return names[mode][which];
}

static void ask(int mode, const char* called, s32 interlace, s32 field) {
    u32 first, second;
    note(name(mode, 0, called, "-returns-as-started"), sys(K_SetGsCrt, (u32)interlace, NTSC, (u32)field, 0));
    wait_blanks(2); // Let the mode settle
    wait_blanks(KEPT);
    first = (lines_at[2] - lines_at[1]) & 0xFFFF;
    second = (lines_at[3] - lines_at[2]) & 0xFFFF;
    note(name(mode, 1, called, "-lines-in-two-fields"), (s32)(first + second));
    note(name(mode, 2, called, "-fields-differ-in-lines"), first != second);
    note(name(mode, 3, called, "-field-bit-turns-over"),
         field_at[1] != field_at[2] && field_at[2] != field_at[3]);
    note(name(mode, 4, called, "-field-bit-stays"),
         field_at[1] == field_at[2] && field_at[2] == field_at[3]);
    // A field of NTSC's is 4,921 thousand cycles
    note(name(mode, 5, called, "-cycles-in-two-fields-in-hundred-thousands"),
         (s32)((cycles_at[3] - cycles_at[1] + 50000) / 100000));
}

int main(void) {
    s32 handler;

    note("timer-1-mode-as-started", (s32)(T1_MODE & 0x3FF));
    T1_MODE = 0x83; // Counting the display's lines
    handler = sys(K_AddIntcHandler, VBLANK_START, (u32)on_vblank, 0, 0);
    SYS1(K_EnableIntc, VBLANK_START);

    ask(0, "interlaced-field", 1, 0);
    ask(1, "interlaced-frame", 1, 1);
    ask(2, "not-interlaced-field", 0, 0);
    ask(3, "not-interlaced-frame", 0, 1);

    // --- Where FIELD stays, for a display that isn't interlaced: asked after an interlaced one
    // has shown 2, 3, 4 and 5 fields, so that it's left in both of its states
    {
        static const char* const after[4] = {
            "field-bit-not-interlaced-after-2-fields", "field-bit-not-interlaced-after-3-fields",
            "field-bit-not-interlaced-after-4-fields", "field-bit-not-interlaced-after-5-fields"};
        int fields;
        for (fields = 0; fields < 4; ++fields) {
            sys(K_SetGsCrt, 1, NTSC, 0, 0);
            wait_blanks(2 + fields);
            sys(K_SetGsCrt, 0, NTSC, 0, 0);
            wait_blanks(4);
            note(after[fields], (s32)field_at[3]);
        }
    }
    sys(K_SetGsCrt, 1, NTSC, 0, 0);

    SYS2(K_RemoveIntcHandler, VBLANK_START, handler);
    report("display");
    for (;;) {
        SleepThread();
    }
    return 0;
}
