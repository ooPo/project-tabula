// What the IOP's file service answers for the ROM's files, asked through the C library's
// calls, which PS2SDK passes to it and is how a program asks: a call that fails is noted as
// the error's number, negative. The file read is the ROM's directory, which every
// image has, and nothing depends on what's in it: a read is held to another read of the same
// bytes. Nothing is written but to a file that can't be, and the memory card isn't touched.

#include "probe.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

// What a call returned, or the error it left, negative.
#define R(call) (errno = 0, result = (int)(call), result < 0 ? -errno : result)
static int result;

static u8 plain[64] __attribute__((aligned(64)));
static u8 odd[128] __attribute__((aligned(64)));

static int same(const u8* a, const u8* b, int count) {
    int i;
    for (i = 0; i < count; ++i) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    int file, other, size, closed, i;

    note("open-missing-file", R(open("rom0:NOSUCHFILE", O_RDONLY)));
    note("open-missing-device", R(open("nodevice:file", O_RDONLY)));
    note("close-never-opened", R(close(40)));
    note("read-never-opened", R(read(40, plain, 16)));
    note("seek-never-opened", R(lseek(40, 0, SEEK_SET)));

    file = R(open("rom0:ROMDIR", O_RDONLY));
    note("open-is-not-negative", file >= 0);
    other = R(open("rom0:ROMDIR", O_RDONLY));
    note("second-open-minus-first", other - file);
    size = lseek(file, 0, SEEK_END);
    note("seek-end-is-at-least-96", size >= 96);
    note("seek-end-is-whole-entries", size % 16);
    note("seek-start", R(lseek(file, 0, SEEK_SET)));
    note("read-48", R(read(file, plain, 48)));
    note("seek-current-after-read", R(lseek(file, 0, SEEK_CUR)));

    // The same bytes into memory that starts and ends off the 16s
    for (i = 0; i < 128; ++i) {
        odd[i] = 0xEE;
    }
    lseek(file, 0, SEEK_SET);
    note("read-48-to-odd-address", R(read(file, odd + 5, 48)));
    note("odd-read-is-the-same-bytes", same(odd + 5, plain, 48));
    note("odd-read-leaves-before-alone", odd[4] == 0xEE);
    note("odd-read-leaves-after-alone", odd[53] == 0xEE);
    lseek(file, 7, SEEK_SET);
    note("read-9-from-7", R(read(file, odd + 64, 9)));
    note("read-from-7-is-the-same-bytes", same(odd + 64, plain + 7, 9));
    note("the-other-open-is-still-at-0", R(lseek(other, 0, SEEK_CUR)));

    // The file's end
    note("seek-5-before-end-minus-size", R(lseek(file, -5, SEEK_END)) - size);
    note("read-16-at-5-before-end", R(read(file, plain, 16)));
    note("read-at-end", R(read(file, plain, 16)));
    note("seek-past-end-minus-size", R(lseek(file, size + 100, SEEK_SET)) - size);
    note("read-past-end", R(read(file, plain, 16)));
    note("seek-before-start-minus-size", R(lseek(file, -10, SEEK_SET)) - size);
    note("seek-current-after-that-minus-size", R(lseek(file, 0, SEEK_CUR)) - size);
    note("seek-whence-3", R(lseek(file, 0, 3)));
    note("read-0", R(read(file, plain, 0)));

    note("write-to-rom-file", R(write(file, plain, 16)));
    closed = R(close(file));
    note("close-returns-id", closed);
    note("close-again", R(close(file)));
    note("read-after-close", R(read(file, plain, 16)));
    note("close-other-minus-first-close", R(close(other)) - closed);
    note("open-for-writing", R(open("rom0:ROMDIR", O_WRONLY)));

    report("file");
    for (;;) {
        SleepThread();
    }
    return 0;
}
