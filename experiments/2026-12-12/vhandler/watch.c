// What SetVTLBRefillHandler (0x0D) and SetVCommonHandler (0x0E) return under Sony's kernel,
// seen in the emulator: nothing is raised, the handlers are only set and put back. Watched,
// not measured (docs/design.md). Emotion's cause probe is what a console was asked of the
// handlers at work.

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\nmove $3, $4\nmove $4, $5\n"
    "move $5, $6\nmove $6, $7\nmove $7, $8\nsyscall\njr $31\nnop\n.set pop\n");

int main(void) {
    static const int numbers[] = {0, 1, 2, 3, 4, 8, 10, 13, 14, 15, 16, 31, 32, -1};
    static u32 first[2][14], second[2][14], back[2][14];
    unsigned i, call;
    for (call = 0; call < 2; ++call) {
        for (i = 0; i < 14; ++i) {
            if (numbers[i] == 0 || numbers[i] == 8) {
                continue; // Interrupts and system calls are left as they are
            }
            first[call][i] = (u32)sys(0x0D + call, (u32)numbers[i], 0x00123450, 0, 0);
            second[call][i] = (u32)sys(0x0D + call, (u32)numbers[i], 0x00123460, 0, 0);
            // Put back what was there, if the first call said
            back[call][i] = (u32)sys(0x0D + call, (u32)numbers[i], first[call][i], 0, 0);
        }
    }
    for (call = 0; call < 2; ++call) {
        for (i = 0; i < 14; ++i) {
            printf("watch: %s %d first %08x second %08x back %08x\n",
                   call ? "common" : "refill", numbers[i], (unsigned)first[call][i],
                   (unsigned)second[call][i], (unsigned)back[call][i]);
        }
    }
    printf("watch: finished\n");
    for (;;) {
        SleepThread();
    }
    return 0;
}
