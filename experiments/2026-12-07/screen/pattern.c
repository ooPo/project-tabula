// A picture for a person to look at, to check SetGsCrt's numbers by a screen: a white frame
// round the edge of a 640 by 448 picture, colour bars, a cross at the centre, and at the top
// left as many white squares as the number of the stage being shown. Behind it the display's
// background is blue, so the picture's edge shows against it.
//
// The stages go round for ever, eight seconds each. The first round of them, 2026-12-07, had
// Tabula's numbers without SMODE1's GCONT, and a screen on a component cable lost the signal
// for every stage but Sony's own and the one with GCONT: so all have it now.
//   1  Sony's kernel's SetGsCrt, NTSC interlaced: what to compare with
//   2  Tabula's numbers for the same, written to the GS's registers by this program
//   3  Sony's kernel's SetGsCrt, NTSC not interlaced
//   4  Tabula's numbers for the same
//   5  stage 2 with 32 clock ticks moved from the line's back porch to its front porch
//   6  stage 2 with 12 lines moved from the frame's back porch to its front porch
//   7  stage 1 after the kernel's configuration is given the other video output (bit 3 of
//      what SetOsdConfigParam takes; the kernel's copy alone, put back for the next round):
//      whether that's where the kernel has GCONT from
//
// It writes the GS's sync registers itself, which could stop a console or lose a screen's
// picture: run with a hand near the reset button.

#include <kernel.h>
#include <osd_config.h>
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

static void show(int lines) {
    DISPFB2 = 10ull << 9;
    // PS2SDK's place for a television's picture: 652 across, 26 lines down a field
    DISPLAY2 = 652ull | ((lines == 448 ? 50ull : 26ull) << 12) | (3ull << 23) | (2559ull << 32)
               | ((u64)(lines - 1) << 44);
    BGCOLOR = 0x600000; // Blue
    PMODE = 0x8026;     // The second circuit alone
}

// Tabula's numbers (ee/display.c), with what a stage changes of them.
static void tabula(int interlaced, u64 gcont, u32 line_moved, u32 frame_moved) {
    const u64 smode1 = 4 | (32 << 3) | (1 << 10) | (2 << 13) | (4 << 21) | (gcont << 25)
                       | (1ull << 30) | (1ull << 32) | (1ull << 33) | (1ull << 34);
    PMODE = 0x8024;
    SMODE1 = smode1 | (1 << 16) | (1 << 17);
    SYNCH1 = (64 + line_moved) | ((u64)(222 - line_moved) << 11) | (124ull << 22)
             | (1462ull << 32) | (254ull << 43);
    SYNCH2 = 1240 | (1652 << 11);
    SYNCV = ((interlaced ? 1 : 2) + frame_moved) | (6 << 10) | ((u64)(26 - frame_moved) << 20)
            | (6ull << 32) | (480ull << 42) | (6ull << 53);
    SMODE2 = interlaced ? 1 : 0; // Fields: each reads every other line of the 448
    SRFSH = 8;
    SMODE1 = smode1 | (1 << 16);
}

static void hold(int seconds) {
    while (seconds--) {
        u32 start, now;
        __asm__ volatile("mfc0 %0, $9" : "=r"(start));
        do {
            __asm__ volatile("mfc0 %0, $9" : "=r"(now));
        } while (now - start < 294912000u);
    }
}

int main(void) {
    int stage;
    ConfigParam config, other;
    GetOsdConfigParam(&config);
    other = config;
    other.videoOutput ^= 1;
    {
        u32 word;
        __builtin_memcpy(&word, &config, sizeof(word));
        printf("screen: configuration %08x\n", word);
    }
    CSR = 0x200; // Resets the GS
    IMR = 0xFF00;
    for (;;) {
        for (stage = 1; stage <= STAGES; ++stage) {
            printf("screen: stage %d\n", stage);
            switch (stage) {
            case 1: SetOsdConfigParam(&config); SetGsCrt(1, 2, 0); break;
            case 2: tabula(1, 1, 0, 0); break;
            case 3: SetGsCrt(0, 2, 0); break;
            case 4: tabula(0, 1, 0, 0); break;
            case 5: tabula(1, 1, 32, 0); break;
            case 6: tabula(1, 1, 0, 12); break;
            case 7: SetOsdConfigParam(&other); SetGsCrt(1, 2, 0); break;
            }
            draw(stage);
            show(stage == 3 || stage == 4 ? 224 : 448);
            hold(SECONDS);
        }
    }
    return 0;
}
