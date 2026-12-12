// SetGsCrt: sets the GS's display going for a television, NTSC's or PAL's.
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

enum { NTSC = 2, PAL = 3 };

struct Television {
    // The clock: 13.5 MHz times LC over RC, halved when T1248 is 1, is 54 MHz, four times the
    // 13.5 MHz that both standards' digital form samples a line at. SPML divides it back to that.
    u32 rc, lc, t1248, spml; // PS2SDK, and standard: they give 54 MHz
    u32 cmod;                // PS2SDK: the colour carrier, 2 NTSC's and 3 PAL's
    // A line, in ticks of the clock. The five that aren't the two halves' own add up to it.
    u32 hs;                // standard: the sync pulse, 4.7 microseconds
    u32 hseq;              // standard: an equalising pulse, 2.3 and 2.35 microseconds
    u32 hsvs;              // standard: a half line less a sync pulse, the vertical sync's
    u32 hfp, hbp, hf, hb;  // watched; standard only for their sum, the line less its pulse
    // A frame, in lines
    u32 vs;                    // standard: the vertical sync's lines in a frame's two fields
    u32 vfpe, vbpe;            // standard: the equalising lines before it and after
    u32 vdp;                   // standard: the lines of picture
    u32 vbp;                   // watched; standard only for the frame's sum with vfp
    u32 vfp, vfp_not_interlaced; // watched; NTSC's sum of 526 not interlaced is measured
    u32 srfsh;                 // watched
};

static const struct Television televisions[2] = {
    {.rc = 4, .lc = 32, .t1248 = 1, .spml = 4, .cmod = 2,
     .hs = 254, .hseq = 124, .hsvs = 3432 / 2 - 254, .hfp = 64, .hbp = 222, .hf = 1240, .hb = 1652,
     .vs = 6, .vfpe = 6, .vbpe = 6, .vdp = 480, .vbp = 26, .vfp = 1, .vfp_not_interlaced = 2,
     .srfsh = 8},
    {.rc = 4, .lc = 32, .t1248 = 1, .spml = 4, .cmod = 3,
     .hs = 254, .hseq = 127, .hsvs = 3456 / 2 - 254, .hfp = 48, .hbp = 262, .hf = 1212, .hb = 1680,
     .vs = 5, .vfpe = 5, .vbpe = 5, .vdp = 576, .vbp = 33, .vfp = 1, .vfp_not_interlaced = 4,
     .srfsh = 8},
};

// SMODE1's other bits, all PS2SDK: PRST (bit 16) and SINT (17) hold the clock while it's set;
// CLKSEL (30) 1, NVCK (32), SLCK2 (33), VCKSEL (34) 1.
// GCONT (25) is the number SetGsVParam was last given: watched, in every television's SMODE1
// after it; and screen, since an SCPH-30001 that started with 1 needed GCONT for its
// component cable to carry a picture, and its VGA display, which never has it, came out as
// red, green and blue. So 1 is a component cable's signal and 0 an RGB cable's.
enum { PRST = 1u << 16, SINT = 1u << 17, GCONT = 1u << 25 };
#define SMODE1_REST ((1ull << 30) | (1ull << 32) | (1ull << 33) | (1ull << 34))

// 0 as Sony's kernel has it before anything sets it. A program's start sets it, from the
// console's settings it's supposed.
static u32 video_output;

static s64 set_gs_v_param(u64 output) {
    video_output = (u32)output & 1;
    return (s64)calling->gpr[2].lo;
}

// The lowest bit is the number set. The 4 above it is BIOS 1.10's, whatever it means.
static s64 get_gs_v_param(void) {
    return 4 | video_output;
}

// Other displays than the two televisions aren't there yet: the call does nothing for them.
// A display that isn't interlaced has no fields or frames to choose, and the choice isn't kept.
static s64 set_gs_crt(u64 interlaced, u64 display, u64 frames) {
    if ((u32)display != NTSC && (u32)display != PAL) {
        return (s64)calling->gpr[2].lo;
    }
    const struct Television* tv = &televisions[(u32)display - NTSC];
    const u64 smode1 = tv->rc | (tv->lc << 3) | (tv->t1248 << 10) | (tv->cmod << 13)
                       | (tv->spml << 21) | (video_output ? GCONT : 0) | SMODE1_REST;

    GS_SMODE1 = smode1 | PRST | SINT;
    GS_SYNCH1 = tv->hfp | (tv->hbp << 11) | (tv->hseq << 22) | ((u64)tv->hsvs << 32)
                | ((u64)tv->hs << 43);
    GS_SYNCH2 = tv->hf | (tv->hb << 11);
    GS_SYNCV = (interlaced & 1 ? tv->vfp : tv->vfp_not_interlaced) | (tv->vfpe << 10)
               | (tv->vbp << 20) | ((u64)tv->vbpe << 32) | ((u64)tv->vdp << 42)
               | ((u64)tv->vs << 53);
    GS_SMODE2 = interlaced & 1 ? 1 | ((frames & 1) << 1) : 0;
    GS_SRFSH = tv->srfsh;
    GS_SMODE1 = smode1 | PRST; // watched: PRST is left set for a television
    return (s64)calling->gpr[2].lo;
}

void set_display_calls(void) {
    system_calls[0x02] = CALL(set_gs_crt);
    system_calls[0x4D] = CALL(get_gs_v_param);
    system_calls[0x4F] = CALL(set_gs_v_param);
}
