// ResetEE, 0x01, and _InitTLB, 0x82, asked of Sony's. ResetEE takes a bit for each piece of
// the machine to set again: before each call a mark is left in registers and memory of every
// piece, and what's noted is which of them the call changed, as a sum of the numbers below.
// _InitTLB is asked with an entry the kernel doesn't use written and the wired count changed.
//
// The marks keep clear of the link's two channels, the controller's interrupts and the
// timers, which are the kernel's and the library's to use while this runs.
//
// Built with PROBE_CONSOLE (build/probes/console) it asks only the last part, what ResetEE
// does to the vertical blank's interrupt lines, and leaves them as it found them: the marks
// are written into the DMA controller and the TLB is written in kernel mode, either of
// which could cost a console its link to the loader.

#include "probe.h"

#ifdef PROBE_CONSOLE // Which leaves most of this unused
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#endif

enum { K_ResetEE = 0x01, K_InitTLB = 0x82 };

#define R(address) (*(volatile u32*)(address))

static const struct {
    u32 at, mark;
} marks[] = {
    {0x10009000, 0x4},        // 0x000001: VIF1's channel: its control,
    {0x10009010, 0x00133330}, // 0x000002: its address,
    {0x10009020, 0x12},       // 0x000004: its count,
    {0x10009030, 0x00122220}, // 0x000008: its tag's address,
    {0x10009040, 0x00123470}, // 0x000010: and the first address it keeps
    {0x10008010, 0x00111110}, // 0x000020: VIF0's channel's address
    {0x1000A010, 0x00144440}, // 0x000040: the GIF's
    {0x1000B010, 0x00155550}, // 0x000080: the IPU's way out's
    {0x1000B410, 0x00166660}, // 0x000100: the IPU's way in's
    {0x1000D010, 0x00177770}, // 0x000200: the scratchpad's way out's
    {0x1000D410, 0x00188880}, // 0x000400: the scratchpad's way in's
    {0x1000D080, 0x120},      // 0x000800: the scratchpad's way out's address there
    {0x1000E000, 0x701},      // 0x001000: the controller's control
    {0x1000E020, 0xFFFFFFFF}, // 0x002000: its priorities
    {0x1000E030, 0x00040004}, // 0x004000: its interleave
    {0x1000E040, 0x000FFFF0}, // 0x008000: its ring's size
    {0x1000E050, 0x00100000}, // 0x010000: its ring's address
    {0x1000E060, 0x00123450}, // 0x020000: its stall address
    {0x10003830, 0x1234},     // 0x040000: VIF0's mark
    {0x10003820, 0x6},        // 0x080000: VIF0's errors' mask
    {0x10003C30, 0x2345},     // 0x100000: VIF1's mark
    {0x10003C20, 0x6},        // 0x200000: VIF1's errors' mask
    {0x10002010, 0x00830000}, // 0x400000: the IPU's control
};
enum {
    MARKS = sizeof marks / sizeof marks[0],
    GIF_MASKED = 1 << 23,    // 0x0800000: the GIF's third path masked, as its status shows
    VU0_REGISTER = 1 << 24,  // 0x1000000: an integer register of VU0's, which the VIFs' bit clears too
    VU0_MEMORY = 1 << 25,    // 0x2000000: a word of VU0's data and one of its code
    VU1_MEMORY = 1 << 26,    // 0x4000000: a word of VU1's data and one of its code
};

static s32 call(s32 number, u32 a) {
    register s32 v1 __asm__("$3") = number;
    register u32 a0 __asm__("$4") = a;
    register s32 v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0) : "memory");
    return v0;
}

static u32 before[MARKS];

static void mark(void) {
    int i;
    for (i = 0; i < MARKS; ++i) {
        R(marks[i].at) = marks[i].mark;
    }
    R(0x10003010) = 1;
    __asm__ volatile("ctc2 %0, $vi5" : : "r"(0x1357));
    R(0x11004000) = 0xC0DE0001, R(0x11000000) = 0xC0DE0002;
    R(0x1100C000) = 0xC0DE0003, R(0x11008000) = 0xC0DE0004;
    for (i = 0; i < MARKS; ++i) {
        before[i] = R(marks[i].at);
    }
}

static s32 changed(void) {
    s32 which = 0;
    u32 vi5;
    int i;
    for (i = 0; i < MARKS; ++i) {
        which |= (R(marks[i].at) != before[i]) << i;
    }
    __asm__ volatile("cfc2 %0, $vi5" : "=r"(vi5));
    which |= (R(0x10003020) & 1) ? 0 : GIF_MASKED;
    which |= vi5 != 0x1357 ? VU0_REGISTER : 0;
    which |= R(0x11004000) != 0xC0DE0001 || R(0x11000000) != 0xC0DE0002 ? VU0_MEMORY : 0;
    which |= R(0x1100C000) != 0xC0DE0003 || R(0x11008000) != 0xC0DE0004 ? VU1_MEMORY : 0;
    return which;
}

static u32 entries[2][48][4], wired[2];

static void read_tlb(int which) {
    u32 hi, index;
    int i;
    DI();
    ee_kmode_enter();
    __asm__ volatile("mfc0 %0, $6" : "=r"(wired[which]));
    __asm__ volatile("mfc0 %0, $10" : "=r"(hi));
    __asm__ volatile("mfc0 %0, $0" : "=r"(index));
    for (i = 0; i < 48; ++i) {
        __asm__ volatile("mtc0 %0, $0\nsync.p\ntlbr\nsync.p" : : "r"(i));
        __asm__ volatile("mfc0 %0, $5" : "=r"(entries[which][i][0]));
        __asm__ volatile("mfc0 %0, $10" : "=r"(entries[which][i][1]));
        __asm__ volatile("mfc0 %0, $2" : "=r"(entries[which][i][2]));
        __asm__ volatile("mfc0 %0, $3" : "=r"(entries[which][i][3]));
    }
    __asm__ volatile("mtc0 %0, $10\nmtc0 %1, $0\nsync.p" : : "r"(hi), "r"(index));
    ee_kmode_exit();
    EI();
}

// Entry 45, which the kernel leaves empty, made a page nothing reaches, and 20 entries wired
static void spoil_tlb(void) {
    u32 hi;
    DI();
    ee_kmode_enter();
    __asm__ volatile("mfc0 %0, $10" : "=r"(hi));
    __asm__ volatile("mtc0 %0, $0\nmtc0 $0, $5\nmtc0 %1, $10\nmtc0 %2, $2\nmtc0 %2, $3\nsync.p\n"
                     "tlbwi\nsync.p\nmtc0 %3, $6\nmtc0 %4, $10\nsync.p"
                     :
                     : "r"(45), "r"(0x60000000), "r"(0x0001001F), "r"(20), "r"(hi));
    ee_kmode_exit();
    EI();
}

static s32 differing(void) {
    s32 count = 0;
    int i, part;
    read_tlb(1);
    for (i = 0; i < 48; ++i) {
        for (part = 0; part < 4; ++part) {
            if (entries[1][i][part] != entries[0][i][part]) {
                ++count;
                break;
            }
        }
    }
    return count;
}

static s32 quiet(s32 cause) {
    (void)cause;
    return 0;
}

int main(void) {
    static const u32 bits[] = {0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x7F, 0xFFFFFF80};
    static char names[2 * sizeof bits / sizeof bits[0]][40];
    int i;

#ifndef PROBE_CONSOLE
    for (i = 0; i < (int)(sizeof bits / sizeof bits[0]); ++i) {
        s32 answer;
        mark();
        answer = call(K_ResetEE, bits[i]);
        snprintf(names[2 * i], sizeof names[0], "reset-ee-0x%x-returns", (unsigned)bits[i]);
        note(names[2 * i], answer);
        snprintf(names[2 * i + 1], sizeof names[0], "reset-ee-0x%x-changed", (unsigned)bits[i]);
        note(names[2 * i + 1], changed());
    }
    mark();
    call(K_ResetEE, 0x7F);
    note("after-all-of-it-the-controller's-control", (s32)R(0x1000E000));
    note("its-priorities-from-every-bit-set", (s32)R(0x1000E020));
    note("vif1's-channel's-count", (s32)R(0x10009020));
    note("vif1's-status", (s32)R(0x10003C00));
    note("vif1's-cycle", (s32)R(0x10003C40));
    note("vif1's-errors'-mask", (s32)R(0x10003C20));
    note("the-gif's-third-path-masked", (s32)(R(0x10003020) & 1)); // The rest is what ran before
    note("the-ipu's-control", (s32)R(0x10002010));
    R(0x10003C20) = 0;
    R(0x1000E020) = 0;
    R(0x1000E060) = 0;
    R(0x10009020) = 0;

    read_tlb(0);
    note("tlb-wired-to-begin-with", (s32)wired[0]);
    spoil_tlb();
    note("tlb-entries-differing-once-one-is-written", differing());
    note("tlb-wired-once-changed", (s32)wired[1]);
    note("init-tlb-returns", call(K_InitTLB, 0));
    note("tlb-entries-differing-after-it", differing());
    note("tlb-wired-after-it", (s32)wired[1]);
    note("init-tlb-given-minus-1-returns", call(K_InitTLB, (u32)-1));
    note("tlb-entries-differing-after-that", differing());

#endif
    // The interrupt lines of the vertical blank's start and end, 2 and 3, with a timer's for
    // one that isn't theirs: ResetEE of nothing at all, and of the bit that does nothing
    {
        static const int lines[3] = {2, 3, 10};
        s32 ids[3], was_off[3];
        for (i = 0; i < 3; ++i) {
            ids[i] = sys(0x10, (u32)lines[i], (u32)quiet, 0, 0); // AddIntcHandler
            was_off[i] = sys(0x14, (u32)lines[i], 0, 0, 0);      // EnableIntc
        }
        note("reset-ee-0x0-with-the-blank's-two-lines-on-returns", call(K_ResetEE, 0));
        note("the-blank's-lines-on-after-it", (s32)(R(0x1000F010) & 0xC));
        note("a-timer's-line-on-after-it", (s32)(R(0x1000F010) >> 10 & 1));
        sys(0x14, 2, 0, 0, 0);
        note("reset-ee-0x20-with-the-start's-line-on-returns", call(K_ResetEE, 0x20));
        note("the-blank's-lines-on-after-that", (s32)(R(0x1000F010) & 0xC));
        note("enable-intc-of-the-start's-line-after-that-returns", sys(0x14, 2, 0, 0, 0));
        for (i = 0; i < 3; ++i) {
            if (was_off[i]) { // A loader may have had the start's on, and hear by it
                sys(0x15, (u32)lines[i], 0, 0, 0); // DisableIntc
            } else {
                sys(0x14, (u32)lines[i], 0, 0, 0);
            }
            sys(0x11, (u32)lines[i], (u32)ids[i], 0, 0);
        }
    }

    report("reset");
    for (;;) {
        SleepThread();
    }
    return 0;
}
