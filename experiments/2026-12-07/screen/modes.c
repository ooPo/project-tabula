// The displays Sony's kernel will set, for a person and a scaler to look at: the test picture
// of pattern.c, with as many white squares at the top left as the stage's number. The stages
// go round for ever, ten seconds each, and only call the kernel's SetGsCrt:
//   1  NTSC, interlaced: what's known
//   2  PAL, interlaced
//   3  PAL, not interlaced (the top half of the picture)
//   4  480p
//   5  1080i
//   6  720p
//   7  VGA, 640 by 480 at 60 Hz
// Where the picture is put for each is PS2SDK's public table's place (ee/graph/src/graph_mode.c).
//
// For each it also prints what the program can count: the horizontal blanks timer 1 counts
// between every other vertical blank, the processor's cycles they took, and the GS's FIELD
// at three blanks running.
//
// A kernel that doesn't know a display may stop: run with a hand near the reset button.

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

#define GS(offset) (*(volatile u64*)(0x12000000 + (offset)))
#define PMODE GS(0x00)
#define SMODE1 GS(0x10)
#define SMODE2 GS(0x20)
#define SRFSH GS(0x30)
#define SYNCH1 GS(0x40)
#define SYNCH2 GS(0x50)
#define SYNCV GS(0x60)
#define DISPFB2 GS(0x90)
#define DISPLAY2 GS(0xA0)
#define BGCOLOR GS(0xE0)
#define CSR GS(0x1000)
#define IMR GS(0x1010)
#define D2_CHCR (*(volatile u32*)0x1000A000)
#define D2_MADR (*(volatile u32*)0x1000A010)
#define D2_QWC (*(volatile u32*)0x1000A020)

static u64 packet[2 * 80] __attribute__((aligned(16)));
static int used;

static void put(u64 value, u64 reg) {
    packet[used++] = value;
    packet[used++] = reg;
}

static void box(int x0, int y0, int x1, int y1, u32 rgb) {
    put(6, 0x00);                                   // PRIM: a sprite
    put(rgb | 0x80000000ull | (0x3F800000ull << 32), 0x01); // RGBAQ
    put(((u64)x0 << 4) | ((u64)y0 << 20), 0x05);    // XYZ2
    put(((u64)x1 << 4) | ((u64)y1 << 20), 0x05);
}

static void draw(int stage) {
    static const u32 bars[7] = {0xC0C0C0, 0x00C0C0, 0xC0C000, 0x00C000, 0xC000C0, 0x0000C0, 0xC00000};
    int i;
    used = 2;
    put(10ull << 16, 0x4C);                         // FRAME_1: at 0, 640 wide, 32 bits
    put(1ull << 32, 0x4E);                          // ZBUF_1: not written
    put(0, 0x18);                                   // XYOFFSET_1
    put((639ull << 16) | (447ull << 48), 0x40);     // SCISSOR_1
    put(1, 0x1A);                                   // PRMODECONT
    put(0, 0x47);                                   // TEST_1: every pixel passes
    box(0, 0, 640, 448, 0xFFFFFF);                  // The frame: white, then black inside it
    box(4, 4, 636, 444, 0x000000);
    for (i = 0; i < 7; ++i) {
        box(40 + i * 80, 120, 120 + i * 80, 360, bars[i]);
    }
    box(318, 60, 322, 420, 0xFFFFFF);               // The cross
    box(20, 222, 620, 226, 0xFFFFFF);
    for (i = 0; i < stage; ++i) {
        box(24 + i * 40, 24, 48 + i * 40, 48, 0xFFFFFF);
    }
    packet[0] = (u64)(used / 2 - 1) | (1ull << 15) | (1ull << 60); // A+D, the last, one register
    packet[1] = 0xE;
    FlushCache(0);
    D2_MADR = (u32)packet;
    D2_QWC = (u32)(used / 2);
    D2_CHCR = 0x101;
    while (D2_CHCR & 0x100) {
    }
}

#define T1_COUNT (*(volatile u32*)0x10000800)
#define T1_MODE (*(volatile u32*)0x10000810)

struct Display {
    const char* name;
    int interlaced, mode, dx, dy, magh, dw, lines;
};
static const struct Display displays[7] = {
    {"NTSC interlaced", 1, 0x02, 652, 50, 4, 2560, 448},
    {"PAL interlaced", 1, 0x03, 680, 72, 4, 2560, 448},
    {"PAL not interlaced", 0, 0x03, 680, 37, 4, 2560, 224},
    {"480p", 0, 0x50, 232, 35, 2, 1440, 448},
    {"1080i", 1, 0x51, 300, 238, 3, 1920, 448},
    {"720p", 0, 0x52, 420, 40, 2, 1280, 448},
    {"VGA 640x480 at 60 Hz", 0, 0x1A, 280, 18, 2, 1280, 448},
};

static u32 count_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

// Waits for the next vertical blank, a second at most. Returns whether it came.
static int blank(void) {
    const u32 start = count_now();
    CSR = 8;
    while (!(CSR & 8)) {
        if (count_now() - start > 294912000u) {
            return 0;
        }
    }
    return 1;
}

static void measure(void) {
    u32 lines[4], cycles[4], field[4];
    int i;
    for (i = 0; i < 4; ++i) {
        if (!blank()) {
            printf("screen:   no vertical blank in a second\n");
            return;
        }
        lines[i] = T1_COUNT & 0xFFFF;
        cycles[i] = count_now();
        field[i] = (u32)(CSR >> 13) & 1;
    }
    printf("screen:   %u lines and %u cycles in two fields, fields of %u and %u, FIELD %u %u %u\n",
           (unsigned)((lines[3] - lines[1]) & 0xFFFF), (unsigned)(cycles[3] - cycles[1]),
           (unsigned)((lines[2] - lines[1]) & 0xFFFF), (unsigned)((lines[3] - lines[2]) & 0xFFFF),
           (unsigned)field[1], (unsigned)field[2], (unsigned)field[3]);
}

int main(void) {
    int stage, second;
    CSR = 0x200; // Resets the GS
    IMR = 0xFF00;
    T1_MODE = 0x83; // Counting horizontal blanks
    for (;;) {
        for (stage = 1; stage <= 7; ++stage) {
            const struct Display* display = &displays[stage - 1];
            printf("screen: stage %d, %s: calling\n", stage, display->name);
            SetGsCrt(display->interlaced, display->mode, 0);
            printf("screen:   returned\n");
            draw(stage);
            DISPFB2 = 10ull << 9;
            DISPLAY2 = (u64)display->dx | ((u64)display->dy << 12) | ((u64)(display->magh - 1) << 23)
                       | ((u64)(display->dw - 1) << 32) | ((u64)(display->lines - 1) << 44);
            BGCOLOR = 0x600000; // Blue
            PMODE = 0x8026;     // The second circuit alone
            blank(), blank(), blank();
            measure();
            for (second = 0; second < SECONDS; ++second) {
                const u32 start = count_now();
                while (count_now() - start < 294912000u) {
                }
            }
        }
    }
    return 0;
}
