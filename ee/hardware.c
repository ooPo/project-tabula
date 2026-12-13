// The start state: what the kernel sets the EE's hardware to before it starts a program, the
// first and every one after, so that a program finds nothing of the one before
// (docs/start-state.md has the table, and tests/results/leftover.txt is it as a probe reads
// it). Where a console's kernel and BIOS 1.60 in the emulator were both found to leave a
// value, by probes/hardware.c, it's that value (docs/ee-kernel/hardware.md); the rest is
// zero. The link to the IOP, its three channels and the interrupt masks aren't this
// file's: the link goes on from program to program, and the masks are the handlers'
// (interrupt.c). Timer 3 is the alarms'.

#include "kernel.h"

#define REGISTER(address) (*(volatile u32*)(address))

// Codes for a VIF, given through its FIFO a quadword at a time.
enum {
    NOP = 0x00000000, STCYCL = 0x01000000, OFFSET = 0x02000000, BASE = 0x03000000,
    ITOP = 0x04000000, STMOD = 0x05000000, MARK = 0x07000000, STMASK = 0x20000000,
    STROW = 0x30000000, STCOL = 0x31000000,
};

static void give(u32 fifo, const u32* quadword) {
    __asm__ volatile("lq $8, 0(%0)\nsq $8, 0(%1)" : : "r"(quadword), "r"(fifo) : "$8", "memory");
}

void set_hardware(void) {
    // The first three timers stopped at zero, with nothing reached or held, and every
    // timer's compare at its top
    for (u32 timer = 0xB0000000; timer <= 0xB0001000; timer += 0x800) {
        REGISTER(timer + 0x10) = 0xC00; // Stopped; writing the two flags clears them
        REGISTER(timer + 0x00) = 0;
    }
    REGISTER(0xB0000030) = 0;
    REGISTER(0xB0000830) = 0;
    for (u32 timer = 0xB0000020; timer <= 0xB0001820; timer += 0x800) {
        REGISTER(timer) = 0xFFFF;
    }

    // The data channels that aren't the link's: stopped, with no address or count. The ones
    // that only go one way say so: VIF0's, the IPU's way in and the scratchpad's way in send
    // from memory.
    static const u32 channels[] = {0xB0008000, 0xB0009000, 0xB000A000, 0xB000B000,
                                   0xB000B400, 0xB000D000, 0xB000D400};
    for (u32 i = 0; i < sizeof channels / sizeof channels[0]; ++i) {
        const u32 channel = channels[i];
        REGISTER(channel + 0x00) = 0;
        REGISTER(channel + 0x10) = 0;
        REGISTER(channel + 0x20) = 0;
        REGISTER(channel + 0x30) = 0;
        REGISTER(channel + 0x40) = 0;
        REGISTER(channel + 0x50) = 0;
        REGISTER(channel + 0x80) = 0;
    }
    REGISTER(0xB0008000) = 1;
    REGISTER(0xB000A000) = 1; // The GIF's too: on a console it reads 1 whatever is written
    REGISTER(0xB000B400) = 1;
    REGISTER(0xB000D400) = 1;
    REGISTER(0xB000E000) = 1; // The controller on, and nothing else of its control
    REGISTER(0xB000E020) = 0; // No priorities
    REGISTER(0xB000E030) = 0; // No interleave
    REGISTER(0xB000E040) = 0; // No ring
    REGISTER(0xB000E050) = 0;
    REGISTER(0xB000E060) = 0; // No stall address

    // The GIF, the IPU and both VIFs reset, and no error of a VIF's masked. A VIF's reset
    // leaves its mark as it was: VIF0's is written, which sets no flag as a MARK code does.
    REGISTER(0xB0003000) = 1;
    REGISTER(0xB0002010) = 0x40000000;
    REGISTER(0xB0003810) = 1;
    REGISTER(0xB0003C10) = 1;
    REGISTER(0xB0003830) = 0;
    REGISTER(0xB0003820) = 0;
    REGISTER(0xB0003C20) = 0;

    // Both VIFs unpack with a cycle of 4 and 4, no mask, no mode, and a row and a column of
    // zeros. VIF0's last code is a NOP. VIF1's mark has been set, to 0, and the last code it
    // took is STCOL.
    static const u32 vif0[16] __attribute__((aligned(16))) = {
        STCYCL | 0x0404, STMASK, 0, STMOD, STROW, 0, 0, 0, 0, STCOL, 0, 0, 0, 0, ITOP, NOP};
    static const u32 vif1[20] __attribute__((aligned(16))) = {
        STMASK, 0, STMOD, BASE, OFFSET, ITOP, NOP, STROW, 0, 0, 0, 0,
        STCYCL | 0x0404, MARK, NOP, STCOL, 0, 0, 0, 0};
    for (u32 i = 0; i < sizeof vif0 / sizeof vif0[0]; i += 4) {
        give(0xB0004000, vif0 + i);
    }
    for (u32 i = 0; i < sizeof vif1 / sizeof vif1[0]; i += 4) {
        give(0xB0005000, vif1 + i);
    }
}

// The link's interrupt and SIF2's channel are let through, with no handler. A mask's bits are
// turned over by writing them, and both are off as this is reached: after reset_handlers.
void set_masks(void) {
    REGISTER(0xB000F010) = 1u << 1;
    REGISTER(0xB000E010) = 1u << (16 + 7);
}
