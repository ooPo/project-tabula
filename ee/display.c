// SetGsCrt: sets the GS's display going: a television, NTSC's or PAL's, 480p, 1080i, 720p, or
// a VGA display of 640 by 480 at 60 Hz.
//
// The GS's registers for this can't be read back from a console, so where each number comes
// from is said beside it, and docs/ee-kernel/display.md has the reasoning:
//   standard  worked out from the television standard and the GS's 54 MHz clock
//   PS2SDK    PS2SDK's public table for the register (ee/graph/src/graph_mode.c)
//   measured  counted on a console by probes/display.c
//   screen    seen on a screen, from a console (experiments/2026-12-07/screen)
//   watched   none of those settle it: it's what Sony's kernel was seen to leave in the
//             register in an emulator (experiments/2026-12-07/gscrt)

#include "kernel.h"

#define GS_SMODE1 (*(volatile u64*)0xB2000010)
#define GS_SMODE2 (*(volatile u64*)0xB2000020)
#define GS_SRFSH (*(volatile u64*)0xB2000030)
#define GS_SYNCH1 (*(volatile u64*)0xB2000040)
#define GS_SYNCH2 (*(volatile u64*)0xB2000050)
#define GS_SYNCV (*(volatile u64*)0xB2000060)

enum { NTSC = 2, PAL = 3, VGA_640_60 = 0x1A, DTV_480P = 0x50, DTV_1080I = 0x51, DTV_720P = 0x52 };
enum { TELEVISION, PROGRESSIVE, ALWAYS_INTERLACED };

struct Display {
    u32 number, kind;
    // The clock: 13.5 MHz times LC over RC, halved when T1248 is 1. For a television that's
    // 54 MHz, four times the 13.5 MHz both standards' digital form samples a line at, and
    // twice 480p's 27; 74.25 MHz is the high-definition standards' own; the VGA display's
    // 50.625 is twice the nearest these numbers come to its 25.175. SPML divides it back.
    u32 rc, lc, t1248, spml; // PS2SDK, and standard for the clock they give
    u32 cmod;                // PS2SDK: the colour carrier, 2 NTSC's and 3 PAL's
    u32 vcksel, vhp;         // PS2SDK
    u32 prst_stays;          // watched
    u32 rgb_only;            // watched, and screen: no GCONT for the VGA display
    // A line, in ticks of the clock. The five that aren't the two halves' own add up to it.
    u32 hs;                // standard for the televisions (4.7 microseconds) and VGA; else watched
    u32 hseq;              // standard: an equalising pulse, or the standard's own sync pulse
    u32 hsvs;              // standard: a half line less hseq's pulse, or hs's for a television
    u32 hfp, hbp, hf, hb;  // watched; standard only for their sum, the line less its pulse
    // A frame, in lines: all standard but the televisions' split of vfp and vbp
    u32 vs, vfpe, vbpe, vdp, vbp;
    u32 vfp, vfp_not_interlaced; // watched for a television; NTSC's 526 is measured
    u32 srfsh;                   // watched
};

static const struct Display displays[] = {
    {.number = NTSC, .kind = TELEVISION,
     .rc = 4, .lc = 32, .t1248 = 1, .spml = 4, .cmod = 2, .vcksel = 1, .prst_stays = 1,
     .hs = 254, .hseq = 124, .hsvs = 3432 / 2 - 254, .hfp = 64, .hbp = 222, .hf = 1240, .hb = 1652,
     .vs = 6, .vfpe = 6, .vbpe = 6, .vdp = 480, .vbp = 26, .vfp = 1, .vfp_not_interlaced = 2,
     .srfsh = 8},
    {.number = PAL, .kind = TELEVISION,
     .rc = 4, .lc = 32, .t1248 = 1, .spml = 4, .cmod = 3, .vcksel = 1, .prst_stays = 1,
     .hs = 254, .hseq = 127, .hsvs = 3456 / 2 - 254, .hfp = 48, .hbp = 262, .hf = 1212, .hb = 1680,
     .vs = 5, .vfpe = 5, .vbpe = 5, .vdp = 576, .vbp = 33, .vfp = 1, .vfp_not_interlaced = 4,
     .srfsh = 8},
    // 480p: CEA-861's 720 by 480, 858 samples of 27 MHz a line and 525 lines; 6 lines of
    // sync after 9 and before 30
    {.number = DTV_480P, .kind = PROGRESSIVE,
     .rc = 4, .lc = 32, .t1248 = 1, .spml = 2, .vcksel = 1, .vhp = 1, .prst_stays = 1,
     .hs = 128, .hseq = 128, .hsvs = 1716 / 2 - 128, .hfp = 43, .hbp = 105, .hf = 625, .hb = 815,
     .vs = 6, .vdp = 480, .vbp = 30, .vfp = 9, .vfp_not_interlaced = 9, .srfsh = 4},
    // 1080i: SMPTE 274M's 2200 samples of 74.25 MHz a line and 1125 lines; sync pulses of 44
    {.number = DTV_1080I, .kind = ALWAYS_INTERLACED,
     .rc = 2, .lc = 22, .t1248 = 1, .spml = 1,
     .hs = 104, .hseq = 44, .hsvs = 2200 / 2 - 44, .hfp = 41, .hbp = 135, .hf = 867, .hb = 1053,
     .vs = 10, .vbpe = 2, .vdp = 1080, .vbp = 28, .vfp = 5, .vfp_not_interlaced = 5, .srfsh = 4},
    // 720p: SMPTE 296M's 1650 samples a line and 750 lines; sync pulses of 40, 5 lines of
    // sync after 5 and before 20
    {.number = DTV_720P, .kind = PROGRESSIVE,
     .rc = 2, .lc = 22, .t1248 = 1, .spml = 1, .vhp = 1,
     .hs = 104, .hseq = 40, .hsvs = 1650 / 2 - 40, .hfp = 67, .hbp = 199, .hf = 528, .hb = 752,
     .vs = 5, .vdp = 720, .vbp = 20, .vfp = 5, .vfp_not_interlaced = 5, .srfsh = 4},
    // VGA, 640 by 480 at 60 Hz: VESA's 800 dots a line, two ticks each, and 525 lines; a sync
    // pulse of 96 dots, 2 lines of sync after 10 and before 33
    {.number = VGA_640_60, .kind = PROGRESSIVE,
     .rc = 2, .lc = 15, .t1248 = 1, .spml = 2, .vhp = 1, .rgb_only = 1,
     .hs = 192, .hseq = 192, .hsvs = 1600 / 2 - 192, .hfp = 43, .hbp = 85, .hf = 523, .hb = 757,
     .vs = 2, .vdp = 480, .vbp = 33, .vfp = 10, .vfp_not_interlaced = 10, .srfsh = 4},
};

// SMODE1's other bits, all PS2SDK: PRST (bit 16) and SINT (17) hold the clock while it's set;
// CLKSEL (30) 1, NVCK (32), SLCK2 (33). VCKSEL (34) and VHP (36) are each display's.
// GCONT (25) is the number SetGsVParam was last given: watched, in every television's SMODE1
// after it; and screen, since an SCPH-30001 that started with 1 needed GCONT for its
// component cable to carry a picture, and its VGA display, which never has it, came out as
// red, green and blue. So 1 is a component cable's signal and 0 an RGB cable's.
enum { PRST = 1u << 16, SINT = 1u << 17, GCONT = 1u << 25 };
#define SMODE1_REST ((1ull << 30) | (1ull << 32) | (1ull << 33))

// 0 as Sony's kernel has it before anything sets it. A program's start sets it, from the
// console's settings it's supposed.
static u32 video_output;

// On a console, the number the kernel before this one had (handover.h): without it a
// component cable is sent red, green and blue, and the picture is the wrong colours.
void keep_video_output(u32 kept) {
    video_output = kept & 1;
}

static s64 set_gs_v_param(u64 output) {
    video_output = (u32)output & 1;
    return (s64)calling->gpr[2].lo;
}

// The lowest bit is the number set. The 0x84 above it is BIOS 2.00's, as an SCPH-70011 gave
// it, and 1.60's; 1.10's was 4. Whatever it means.
static s64 get_gs_v_param(void) {
    return 0x84 | video_output;
}

// 2.5 milliseconds of the processor's 294.912 MHz, which PS2SDK's code waits for a clock that
// isn't a television's to settle.
static void settle(void) {
    u32 start, now;
    __asm__ volatile("mfc0 %0, $9" : "=r"(start));
    do {
        __asm__ volatile("mfc0 %0, $9" : "=r"(now));
    } while (now - start < 737280);
}

// A number that no display has leaves the display as it was (measured), and so for now do
// the displays that aren't in the table yet. Only a television is interlaced or not as
// asked, and has fields or frames as asked when it is; the rest are what they are (watched).
static s64 set_gs_crt(u64 interlaced, u64 number, u64 frames) {
    const struct Display* display = 0;
    // 0 and 1 are NTSC's television on an NTSC console (measured); a PAL console wasn't asked
    const u32 wanted = (u32)number <= 1 ? NTSC : (u32)number;
    for (u32 i = 0; i < sizeof(displays) / sizeof(displays[0]); ++i) {
        if (displays[i].number == wanted) {
            display = &displays[i];
        }
    }
    if (!display) {
        return (s64)calling->gpr[2].lo;
    }
    const u32 interlace = display->kind == TELEVISION ? (u32)interlaced & 1
                                                      : display->kind == ALWAYS_INTERLACED;
    const u64 smode1 = display->rc | (display->lc << 3) | (display->t1248 << 10)
                       | (display->cmod << 13) | (display->spml << 21)
                       | (video_output && !display->rgb_only ? GCONT : 0) | SMODE1_REST
                       | ((u64)display->vcksel << 34) | ((u64)display->vhp << 36);

    GS_SMODE1 = smode1 | PRST | SINT;
    GS_SYNCH1 = display->hfp | (display->hbp << 11) | (display->hseq << 22)
                | ((u64)display->hsvs << 32) | ((u64)display->hs << 43);
    GS_SYNCH2 = display->hf | (display->hb << 11);
    GS_SYNCV = (interlace ? display->vfp : display->vfp_not_interlaced) | (display->vfpe << 10)
               | (display->vbp << 20) | ((u64)display->vbpe << 32) | ((u64)display->vdp << 42)
               | ((u64)display->vs << 53);
    GS_SMODE2 = display->kind == TELEVISION && interlace ? 1 | ((frames & 1) << 1) : interlace;
    GS_SRFSH = display->srfsh;
    if (!display->prst_stays) {
        GS_SMODE1 = smode1 | SINT; // PS2SDK: the clock runs, and is given time, before the rest
        settle();
    }
    GS_SMODE1 = smode1 | (display->prst_stays ? PRST : 0);
    return (s64)calling->gpr[2].lo;
}

// GetGsHParam, SetGsHParam and GetGsDxDyOffset, as Sony's 2.00 was watched to answer in the
// emulator (probes/small.c, experiments/2026-12-30/smallcalls). The four numbers GetGsHParam
// gives were the same before and after SetGsHParam and after a change of display, and
// SetGsHParam changed nothing a display set afterwards was given: so the numbers are kept as
// they were found, and setting them does nothing. What SetGsHParam returns isn't held.
static s64 get_gs_h_param(u64 first, u64 second, u64 third, u64 fourth) {
    *(s32*)(u32)first = -25;
    *(s32*)(u32)second = 0;
    *(s32*)(u32)third = 0;
    *(s32*)(u32)fourth = 0;
    return 0;
}

static s64 set_gs_h_param(void) {
    return 0;
}

// Where a display's picture is moved to: -4 across for each display Sony's has, with 2 up
// for the one of 1080 lines, and nothing for a number that's no display. The two sizes are
// always 0. What's returned is what Sony's leaves there: -4 for a display, and for a
// number that's none, four times how far it is past 2.
static s64 get_gs_dx_dy_offset(u64 number, u64 dx, u64 dy, u64 dw, u64 dh) {
    static const u8 known[] = {0x02, 0x03, 0x1A, 0x1B, 0x1C, 0x1D, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x3B,
                               0x3C, 0x3D, 0x3E, 0x4A, 0x4B, 0x50, 0x51, 0x52, 0x72, 0x73};
    int is_one = 0;
    for (u32 i = 0; i < sizeof known; ++i) {
        is_one |= known[i] == (u32)number;
    }
    *(s32*)(u32)dx = is_one ? -4 : 0;
    *(s32*)(u32)dy = (u32)number == 0x51 ? -2 : 0;
    *(s32*)(u32)dw = 0;
    *(s32*)(u32)dh = 0;
    return is_one ? -4 : ((s32)number - 2) * 4;
}

void set_display_calls(void) {
    static const struct Call calls[] = {
        {0x02, ANSWERS, LONG, CALL(set_gs_crt), 0},
        {0x4C, ANSWERS, SHORT, CALL(get_gs_h_param), 0},
        {0x4D, ANSWERS, LONG, CALL(get_gs_v_param), 0},
        {0x4E, ANSWERS, SHORT, CALL(set_gs_h_param), 0},
        {0x4F, ANSWERS, LONG, CALL(set_gs_v_param), 0},
        {0x80, ANSWERS, SHORT, CALL(get_gs_dx_dy_offset), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
