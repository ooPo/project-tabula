// The IOP's core: what runs on the IOP in place of Sony's kernel and modules. So far it is one
// flow and its interrupts, with no threads: it brings up the link to the EE and then answers
// what comes over it, one thing at a time (sif.c), which is what a program's start and its
// printing need. Threads and loaded modules come with the first thing that needs them
// (docs/history/sif-and-iop.md).

#include "core.h"
#include "handed.h"

extern const u8 again_copy[], again_copy_end[];

#define CONSOLE (*(volatile u8*)0xBF802023) // The emulator's form's port (docs/history/sif-and-iop.md)

// Handed an IOP that isn't an emulator's, there's no such port, and nothing is written.
static int quiet(void) {
    return HANDED->magic == WAS_HANDED && !HANDED->console;
}

// Asked by the kernel before a reboot (handed.h): the restart that follows is the reset's.
static int given_back;
void give_back(void) {
    given_back = 1;
}

void say_byte(char byte) {
    if (!quiet()) {
        CONSOLE = (u8)byte;
    }
}

void say(const char* text) {
    while (*text && !quiet()) {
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
// request says to start with is boot.c's to read, before this.
void restart(void) {
    interrupts_off();
    I_MASK = 0;
    REGISTER(0xBF8010B8) = 0; // The drive's channel
    REGISTER(0xBF801528) = 0; // The link's two
    REGISTER(0xBF801538) = 0;
    say("tabula: the IOP starts again\n");
    if (HANDED->magic == WAS_HANDED && !given_back) { // The reset's address isn't the core's (handed.h)
        u32 size = 0;
        const u8* core = carried_file("IOPCORE", &size);
        if (!core) {
            stop("handed an IOP with no copy of the core to start again from");
        }
        HANDED->commands = 0; // Whoever asked for this asks the link where commands go next
        copy((void*)AGAIN_CODE, again_copy, (u32)(again_copy_end - again_copy));
        ((void (*)(const u8*, u32))AGAIN_CODE)(core, size);
    }
    HANDED->magic = 0; // Whatever starts at the reset's address was handed nothing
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
    run_interrupts();
    return scheduled(frame);
}

int main(void) {
    say("tabula: the IOP's core is up\n");
    I_MASK = 0;
    I_STAT = 0;
    set_exceptions();
    boot_first();
    I_CTRL = 1;
    interrupts_on();
    boot_rest();
    for (;;) { // The core's own thread, under all the others: it only lets them run
        threads_idle();
    }
}
