// A disc's program: what it's started with, and that it can read its own disc. The disc is
// nobody's (scripts/boot-test makes it): SYSTEM.CNF names this program as TEST_000.01, and
// HELLO.TXT is beside it. Run in Project Emotion's emulator under Sony's BIOS, which starts
// it as it starts a game, and under Tabula's, which is held to that.
//
// It prints on the EE's serial port and not through the IOP: started this way under Sony's
// BIOS 1.60, a write to the console through the file service printed its first eight bytes
// and answered 0 (docs/discoveries.md).

#define NEWLIB_PORT_AWARE
#include <fileio.h>
#include <kernel.h>
#include <sifrpc.h>
#include <stdio.h>

static char buffer[64] __attribute__((aligned(64)));
static char line[160];

static void say(void) {
    for (const char* at = line; *at; ++at) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*at;
    }
}

// A kernel call by its number, in assembly as a library's is: Sony's kernel doesn't keep the
// registers a call's arguments come in, and a compiler that sees into a call written in C
// counts on them afterwards.
int call(int number, unsigned a, unsigned b, unsigned c);
__asm__(".text\n.globl call\n.ent call\ncall:\n"
        "    move $3, $4\n    move $4, $5\n    move $5, $6\n    move $6, $7\n"
        "    syscall\n    jr $31\n    nop\n.end call\n");

int main(int argc, char* argv[]) {
    SifInitRpc(0);
    fioInit();
    sprintf(line, "boot: arguments %d\n", argc);
    say();
    for (int i = 0; i < argc; ++i) {
        sprintf(line, "boot: argument-%d %.100s\n", i, argv[i]);
        say();
    }
    sprintf(line, "boot: thread %d\n", GetThreadId());
    say();
    int fd = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_RDONLY);
    int got = fd < 0 ? fd : fioRead(fd, buffer, 63);
    buffer[got > 0 ? got : 0] = 0; // Sony's leaves more in the memory than the file has
    sprintf(line, "boot: read-own-disc %d %s", got, got > 0 ? buffer : "\n");
    say();
    // The kernel's calls by their numbers, not PS2SDK's own for them, which choose between
    // the two by what the first says
    static unsigned settings = 0xFFFFFFFF;
    static unsigned char more[128] __attribute__((aligned(16)));
    call(0x4B, (unsigned)&settings, 0, 0);
    sprintf(line, "boot: settings %08x\n", settings);
    say();
    // The second pair of calls, 0x6E and 0x6F: bytes kept by the kernel, by a size and a place
    for (unsigned i = 0; i < sizeof more; ++i) {
        more[i] = 0xEE;
    }
    int returned = call(0x6F, (unsigned)more, 16, 0);
    sprintf(line, "boot: more-settings %d %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x\n", returned, more[0],
            more[1], more[2], more[3], more[4], more[5], more[6], more[7], more[8], more[9], more[10], more[11]);
    say();
    for (unsigned i = 0; i < sizeof more; ++i) {
        more[i] = 0xEE;
    }
    returned = call(0x6F, (unsigned)more, sizeof more, 0);
    int written = 0;
    for (unsigned i = 0; i < sizeof more; ++i) {
        written += more[i] != 0xEE;
    }
    sprintf(line, "boot: more-settings-asked-128 %d wrote %d\n", returned, written);
    say();
    for (unsigned i = 0; i < 8; ++i) {
        more[i] = (unsigned char)(0x11 * (i + 1));
    }
    returned = call(0x6E, (unsigned)more, 8, 0);
    for (unsigned i = 0; i < sizeof more; ++i) {
        more[i] = 0xEE;
    }
    int again = call(0x6F, (unsigned)more, 4, 4);
    sprintf(line, "boot: more-settings-set-8 %d then-4-at-4 %d %02x %02x %02x %02x %02x\n", returned, again, more[0], more[1],
            more[2], more[3], more[4]);
    say();
    sprintf(line, "boot: all finished\n");
    say();
    SleepThread();
    return 0;
}
