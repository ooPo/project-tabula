// The IOP's core: what runs on the IOP in place of Sony's kernel and modules. So far it is one
// flow and its interrupts, with no threads: it brings up the link to the EE and then answers
// what comes over it, one thing at a time (sif.c), which is what a program's start and its
// printing need. Threads and loaded modules come with the first thing that needs them
// (docs/sif-and-iop.md).

#include "core.h"

#define CONSOLE (*(volatile u8*)0xBF802023) // The emulator's form's port (docs/sif-and-iop.md)

void say_byte(char byte) {
    CONSOLE = (u8)byte;
}

void say(const char* text) {
    while (*text) {
        CONSOLE = (u8)*text++;
    }
}

void say_hex(u32 value) {
    static const char digits[] = "0123456789abcdef";
    char text[11] = "0x";
    for (int i = 0; i < 8; ++i) {
        text[2 + i] = digits[(value >> (28 - 4 * i)) & 15];
    }
    text[10] = 0;
    say(text);
}

void stop(const char* why) {
    say("tabula: the IOP's core stops: ");
    say(why);
    say("\n");
    interrupts_off();
    for (;;) {
    }
}

void copy(void* to, const void* from, u32 bytes) {
    u8* t = to;
    const u8* f = from;
    if ((((u32)t | (u32)f) & 3) == 0) { // By words while both are on a word's boundary
        for (; bytes >= 4; bytes -= 4, t += 4, f += 4) {
            *(u32*)t = *(const u32*)f;
        }
    }
    while (bytes--) {
        *t++ = *f++;
    }
}

int same_text(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a, ++b;
    }
    return *a == *b;
}

// The EE asks for the IOP to start again (a command, sif.c): everything that could interrupt
// or move memory is stopped, and the core goes to the ROM's reset, which copies it in afresh.
// So nothing of what was loaded or started is left, and the next module's number is the
// first's again, as Sony's IOP was watched to leave it (docs/ee-kernel/loadexec.md). What the
// request says to start with, a list of the ROM's files, isn't read.
void restart(void) {
    interrupts_off();
    I_MASK = 0;
    REGISTER(0xBF8010B8) = 0; // The drive's channel
    REGISTER(0xBF801528) = 0; // The link's two
    REGISTER(0xBF801538) = 0;
    say("tabula: the IOP starts again\n");
    ((void (*)(void))0xBFC00000)();
    for (;;) {
    }
}

u32* interrupt(u32 cause, u32* frame) {
    const u32 kind = (cause >> 2) & 31;
    if (kind == 8) { // A thread giving way: it comes back after its system call
        frame[148 / 4] += 4;
        return scheduled(frame);
    }
    if (kind) {
        say("tabula: the IOP's exception ");
        say_hex(kind);
        say(" at ");
        say_hex(frame[148 / 4]);
        say("\n");
        stop("an exception it has no answer to");
    }
    const u32 lines = I_STAT & I_MASK;
    if (lines & LINE_DMA) {
        // The line is put down, by writing 0 to it, before what raised it is seen to: letting
        // the next command in can raise it again at once
        I_STAT = ~(u32)LINE_DMA;
        in_interrupt = 1;
        sif_interrupt();
        in_interrupt = 0;
    }
    if (lines & LINE_CDVD) {
        I_STAT = ~(u32)LINE_CDVD;
        in_interrupt = 1;
        cdvd_interrupt();
        in_interrupt = 0;
    }
    if (lines & LINE_SIO2) {
        I_STAT = ~(u32)LINE_SIO2;
        in_interrupt = 1;
        sio2_interrupt();
        in_interrupt = 0;
    }
    return scheduled(frame);
}

int main(void) {
    say("tabula: the IOP's core is up\n");
    I_MASK = 0;
    I_STAT = 0;
    set_heap();
    set_threads();
    set_files();
    set_modules();
    set_sif();
    set_cdvd();
    I_MASK = LINE_DMA | LINE_CDVD;
    I_CTRL = 1;
    interrupts_on();
    start_service();
    for (;;) { // The core's own thread, under all the others: it only lets them run
        threads_idle();
    }
}
