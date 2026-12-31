// Four calls with little to them, asked of Sony's: the kernel's own print, 0x75, which prints
// nothing on a console as sold; Interrupt2Iop, 0x0C; and 0x09 and 0x3B, which have no names.
//
// Interrupt2Iop sets a flag for the IOP that the EE can't clear again, so the link is left
// with flags 14 and 15 set, which nothing is known to read.
//
// Built with PROBE_CONSOLE (build/probes/console) it sets no flag and reads none: under
// ps2mcp flag 14 is the loader's own word that the EE is its to stop, and a flag set stays
// set. What's left is the print, the two with no names, and Interrupt2Iop refusing 16 and -1.

#include "probe.h"

enum { K_Call09 = 0x09, K_Interrupt2Iop = 0x0C, K_Call3B = 0x3B, K_Print = 0x75 };
enum { MARK = 0x5A5A5A5A };

#define MSFLG (*(volatile u32*)0x1000F220)
#define LINK_CONTROL (*(volatile u32*)0x1000F240)

// The call, with $v0 holding a mark first: a call that says nothing gives the mark back
s32 marked(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl marked\nmarked:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\n"
    "lui $2, 0x5A5A\nori $2, $2, 0x5A5A\nsyscall\njr $31\nnop\n.set pop\n");

int main(void) {
    static const char text[] = "misc: printed by the kernel with %d\n";
    static u32 block[4];
    u32 flags;

    note("print-says-nothing", marked(K_Print, (u32)text, 7, 0, 0) == MARK);
    note("call-0x09-returns", marked(K_Call09, 0, 0, 0, 0));
    note("call-0x09-given-four-addresses-returns",
         marked(K_Call09, (u32)&block[0], (u32)&block[1], (u32)&block[2], (u32)&block[3]));
    note("call-0x3b-returns", marked(K_Call3B, 0, 0, 0, 0));
    note("call-0x3b-given-four-addresses-returns",
         marked(K_Call3B, (u32)&block[0], (u32)&block[1], (u32)&block[2], (u32)&block[3]));
    note("those-wrote-nothing", (block[0] | block[1] | block[2] | block[3]) == 0);

#ifndef PROBE_CONSOLE
    flags = MSFLG;
    note("flags-14-and-15-clear-to-begin-with", (flags & 0xC000) == 0);
    note("interrupt-2-iop-14-returns", marked(K_Interrupt2Iop, 14, 0, 0, 0));
    note("flags-it-set", (s32)((MSFLG ^ flags) & 0xFFFF));
    note("the-link's-control-reads", (s32)LINK_CONTROL);
    note("interrupt-2-iop-15-returns", marked(K_Interrupt2Iop, 15, 0, 0, 0));
    note("flags-the-two-set", (s32)((MSFLG ^ flags) & 0xFFFF));
    note("interrupt-2-iop-14-again-returns", marked(K_Interrupt2Iop, 14, 0, 0, 0));
    note("flags-after-that", (s32)((MSFLG ^ flags) & 0xFFFF));
#else
    (void)flags;
#endif
    note("interrupt-2-iop-16-returns", marked(K_Interrupt2Iop, 16, 0, 0, 0));
    note("interrupt-2-iop-minus-1-returns", marked(K_Interrupt2Iop, (u32)-1, 0, 0, 0));
#ifndef PROBE_CONSOLE
    note("flags-at-the-end", (s32)((MSFLG ^ flags) & 0xFFFF));
#endif

    report("misc");
    for (;;) {
        SleepThread();
    }
    return 0;
}
