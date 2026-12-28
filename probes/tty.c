// What the IOP's file service answers for the terminal, `tty00:`, which one game of the census
// opens: asked through the C library's calls, as probes/file.c asks for the ROM's files, a call
// that fails noted as the error's number, negative. What's written is a line of text that
// comes out on the IOP's console, and nothing else is changed.

#include "probe.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

// What a call returned, or the error it left, negative.
#define R(call) (errno = 0, result = (int)(call), result < 0 ? -errno : result)
static int result;

// In 32 bytes: the C library's `errno` came right after this in memory, and at an odd
// address its first use stopped the program.
static char text[32] = "written to the terminal\n";
static u8 back[16] __attribute__((aligned(64)));

int main(void) {
    int file, other, closed, rom;

    rom = R(open("rom0:ROMDIR", O_RDONLY));
    file = R(open("tty00:", O_WRONLY));
    note("open-is-not-negative", file >= 0);
    note("open-minus-a-rom-file's", file - rom);
    note("write-24", R(write(file, text, 24)));
    note("write-0", R(write(file, text, 0)));
    note("read-16", R(read(file, back, 16)));
    note("seek-start", R(lseek(file, 0, SEEK_SET)));
    note("seek-end", R(lseek(file, 0, SEEK_END)));
    other = R(open("tty00:", O_WRONLY));
    note("second-open-minus-first", other - file);
    closed = R(close(file));
    note("close-minus-open", closed - file);
    note("close-again", R(close(file)));
    note("write-after-close", R(write(file, text, 24)));
    note("close-other-minus-open", R(close(other)) - other);
    file = R(open("tty00:", O_RDONLY));
    note("open-for-reading-is-not-negative", file >= 0);
    note("read-16-of-one-opened-for-reading", R(read(file, back, 16)));
    close(file);
    file = R(open("tty00:", O_RDWR));
    note("open-for-both-is-not-negative", file >= 0);
    close(file);
    file = R(open("tty:", O_WRONLY));
    note("open-with-no-digits", file >= 0 ? 1 : file);
    close(file);
    file = R(open("tty0:", O_WRONLY));
    note("open-with-one-digit", file >= 0 ? 1 : file);
    close(file);
    file = R(open("tty01:", O_WRONLY));
    note("open-unit-1", file >= 0 ? 1 : file);
    close(file);
    file = R(open("tty00:name", O_WRONLY));
    note("open-with-a-name-after", file >= 0 ? 1 : file);
    close(file);
    close(rom);

    report("tty");
    for (;;) {
        SleepThread();
    }
    return 0;
}
