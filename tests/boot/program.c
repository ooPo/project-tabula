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
    sprintf(line, "boot: read-own-disc %d %s", got, got > 0 ? buffer : "\n");
    say();
    sprintf(line, "boot: all finished\n");
    say();
    SleepThread();
    return 0;
}
