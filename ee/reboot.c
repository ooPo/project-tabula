// Reboot: the machine started again from its ROM, as its reset button nearly does, by a call
// or by the watch (watch.c). docs/ee-kernel/reboot.md.
//
// A real reset starts both processors. The kernel can only start itself, so it asks the IOP
// first, with the words EELOAD sends (sif.c), and then goes to the processor's reset vector
// with Status as a reset leaves it. Whatever BIOS is in the ROM starts: Tabula's own, or on
// a console handed to Tabula's kernel, the console's.

#include "kernel.h"

void reboot(void) {
    say("tabula: reboot\n");
    restart_iop();
    __asm__ volatile(".set push\n.set noreorder\n"
                     "lui $8, 0x0040\n" // The ROM's vectors, and the error level
                     "ori $8, $8, 0x0004\n"
                     "mtc0 $8, $12\n"
                     "sync.p\n"
                     "lui $8, 0xBFC0\n"
                     "jr $8\n"
                     "nop\n.set pop\n");
    __builtin_unreachable();
}

static s64 reboot_call(void) {
    reboot();
}

void set_reboot_calls(void) {
    static const struct Call calls[] = {
        {REBOOT_CALL, LEAVES, LONG, CALL(reboot_call), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
