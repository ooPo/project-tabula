// What the kernel leaves the EE's hardware as before it starts a program: only what a console
// and BIOS 1.60 in the emulator were both found to have, by probes/hardware.c, which reads the
// registers a program can (docs/ee-kernel/hardware.md). What differed between the two, or
// looked like a loader's leavings, is left as the reset has it.

#include "kernel.h"

#define REGISTER(address) (*(volatile u32*)(address))

// Codes for a VIF, given through its FIFO a quadword at a time.
enum { NOP = 0x00000000, STCYCL = 0x01000000, MARK = 0x07000000, STCOL = 0x31000000 };

static void give(u32 fifo, const u32* quadword) {
    __asm__ volatile("lq $8, 0(%0)\nsq $8, 0(%1)" : : "r"(quadword), "r"(fifo) : "$8", "memory");
}

void set_hardware(void) {
    // Every timer's compare is at its top
    for (u32 timer = 0xB0000020; timer <= 0xB0001820; timer += 0x800) {
        REGISTER(timer) = 0xFFFF;
    }

    // Both VIFs unpack with a cycle of 4 and 4. VIF1's mark has been set, to 0, and the last
    // code it took is STCOL, with a column of zeros.
    static const u32 vif0[4] __attribute__((aligned(16))) = {STCYCL | 0x0404, NOP, NOP, NOP};
    static const u32 vif1[8] __attribute__((aligned(16))) = {STCYCL | 0x0404, MARK, NOP, STCOL,
                                                             0, 0, 0, 0};
    give(0xB0004000, vif0);
    give(0xB0005000, vif1);
    give(0xB0005000, vif1 + 4);

    // The channels that only go one way say so: VIF0's, the IPU's way in and the
    // scratchpad's way in send from memory
    REGISTER(0xB0008000) = 1;
    REGISTER(0xB000B400) = 1;
    REGISTER(0xB000D400) = 1;

    // The link's interrupt and SIF2's channel are let through, with no handler: a mask's bits
    // are turned over by writing them, and both are off as this is reached
    REGISTER(0xB000F010) = 1u << 1;
    REGISTER(0xB000E010) = 1u << (16 + 7);
}
