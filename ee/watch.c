// The watch: a way to get the first program back when the program it started can't be asked
// to give the EE up. docs/console.md has why.
//
// Handed a console with ps2mcp's loader as the first program, the kernel is told which bits
// of SMFLG, the link's flags that the IOP sets, mean "stop" and "start again" to it. The
// loader leaves a handler of its own with each program that clears them sixty times a
// second. A program that starts itself again with ExecPS2 loses that handler, and one that
// hangs with interrupts on never gave it a chance. So about twice a second, from timer 3's
// interrupt, which is the kernel's own (alarm.c), the kernel looks: bits that are set at two
// looks running are ones nobody answered, and the first program is started again, at its
// entry, as the loader starts itself again, in place of whatever was running.
//
// A third bit, if the kernel is told one, asks for more: the whole machine started again from
// its ROM (reboot.c), for when the first program itself is no longer to be trusted.
//
// It's the only part of ps2mcp's protocol the kernel knows. With nothing handed over, there's no watch.

#include "kernel.h"

u32 watch_bits;          // 0 for no watch
int restart_wanted;      // Read at an interrupt's end (syscall.c), which is where it's done
static u32 reboot_bit;   // The bit that asks for a reboot (reboot.c) in place of the first program
static u32 seen, pretend, pretend_bits, looks;
static u32 first_entry, first_gp;
static char first_name[64];

void set_watch(u32 bits, u32 reboot, u32 after, u32 entry, u32 gp, const char* name) {
    watch_bits = bits | reboot;
    if (watch_bits) {
        vector_handlers[0] = (u32)exception_entry; // An interrupt's long way (exception.S)
    }
    reboot_bit = reboot;
    pretend = after;
    pretend_bits = reboot && after >> 31 ? reboot : bits; // The test's top bit: as if for a reboot
    pretend &= 0x7FFFFFFF;
    first_entry = entry;
    first_gp = gp;
    for (u32 i = 0; i < sizeof first_name - 1 && name[i]; ++i) {
        first_name[i] = name[i];
    }
}

// From timer 3's interrupt.
void watch_look(void) {
    if (!watch_bits) {
        return;
    }
    const u32 now = pretend && ++looks >= pretend ? pretend_bits : SMFLG & watch_bits;
    if (now) {
        trace(0xEE000000 | now | seen >> 8); // The trace: bits seen at a look, and the look before
    }
    if (now & seen) {
        restart_wanted = now & seen & reboot_bit ? 2 : 1;
        pretend = looks = 0;
        seen = 0;
    } else {
        seen = now;
    }
}

void watch_restart(void) {
    restart_wanted = 0;
    trace(0xEEEE0000 | (u32)current);
    say("tabula: nothing answered the link's flags: the first program again\n");
    restart_program(first_entry, first_gp, first_name);
}
