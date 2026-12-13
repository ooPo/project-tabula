// What a program finds of a disc's files: `cdrom0:`, asked through the file service as a
// program's library asks it, case by case, each answer on a line. Run under Sony's BIOS in
// Project Emotion's emulator to see what it does, and under Tabula's to be held to that
// (scripts/disc-test). The disc is nobody's: tools/mkiso makes it from what scripts/disc-test
// writes, and the program knows what's on it.
//
//   HELLO.TXT     "Hello from a disc of nobody's.\n", 31 bytes
//   BIG.BIN       100,000 bytes, byte n being (n * 7 + n / 251) & 0xFF
//   DIR/DEEP.BIN  5,000 bytes, byte n being (n * 3 + 1) & 0xFF
//   DIR/IN/LAST.BIN  10 bytes, 0 to 9

#define NEWLIB_PORT_AWARE
#include <fileio.h>
#include <kernel.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

static unsigned char buffer[100016] __attribute__((aligned(64)));

static unsigned sum(const unsigned char* at, int size) {
    unsigned total = 0;
    for (int i = 0; i < size; ++i) {
        total = total * 31 + at[i];
    }
    return total;
}

static void name(const char* what, const char* path) {
    int fd = fioOpen(path, FIO_O_RDONLY);
    printf("disc: open-%s %d\n", what, fd < 0 ? fd : 1);
    if (fd >= 0) {
        memset(buffer, 0xEE, 64);
        int got = fioRead(fd, buffer, 16);
        printf("disc: first-of-%s %d %08x\n", what, got, got > 0 ? sum(buffer, got) : 0);
        fioClose(fd);
    }
}

int main(void) {
    setbuf(stdout, NULL);
    SifInitRpc(0);
    fioInit();

    // --- How a file can be named
    name("as-written", "cdrom0:\\HELLO.TXT;1");
    name("no-version", "cdrom0:\\HELLO.TXT");
    name("lower-case", "cdrom0:\\hello.txt;1");
    name("forward-slash", "cdrom0:/HELLO.TXT;1");
    name("no-slash", "cdrom0:HELLO.TXT;1");
    name("no-unit", "cdrom:\\HELLO.TXT;1");
    name("unit-one", "cdrom1:\\HELLO.TXT;1");
    name("version-two", "cdrom0:\\HELLO.TXT;2");
    name("in-a-folder", "cdrom0:\\DIR\\DEEP.BIN;1");
    name("in-a-folder-forward", "cdrom0:\\DIR/DEEP.BIN;1");
    name("two-deep", "cdrom0:\\DIR\\IN\\LAST.BIN;1");
    name("two-slashes", "cdrom0:\\\\HELLO.TXT;1");
    name("missing", "cdrom0:\\NONE.TXT;1");
    name("missing-in-a-folder", "cdrom0:\\DIR\\NONE.BIN;1");
    name("missing-folder", "cdrom0:\\NODIR\\X.BIN;1");
    name("a-folder", "cdrom0:\\DIR");
    name("the-root", "cdrom0:\\");
    name("nothing", "cdrom0:");
    int fd = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_WRONLY);
    printf("disc: open-to-write %d\n", fd < 0 ? fd : 1);
    if (fd >= 0) {
        int got = fioRead(fd, buffer, 5);
        printf("disc: read-what-was-opened-to-write %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
        fioClose(fd);
    }
    printf("disc: open-to-create %d\n", fioOpen("cdrom0:\\NEW.TXT;1", FIO_O_WRONLY | FIO_O_CREAT));

    // --- Reading and moving in a small file
    fd = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_RDONLY);
    int got = fioRead(fd, buffer, 5);
    printf("disc: read-five %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    got = fioRead(fd, buffer, 1000);
    printf("disc: read-the-rest %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    printf("disc: read-at-the-end %d\n", fioRead(fd, buffer, 10));
    printf("disc: seek-to-start %d\n", fioLseek(fd, 0, SEEK_SET));
    printf("disc: seek-to-seven %d\n", fioLseek(fd, 7, SEEK_SET));
    got = fioRead(fd, buffer, 4);
    printf("disc: read-from-seven %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    printf("disc: seek-on-by-two %d\n", fioLseek(fd, 2, SEEK_CUR));
    printf("disc: seek-back-by-three %d\n", fioLseek(fd, -3, SEEK_CUR));
    printf("disc: seek-to-end %d\n", fioLseek(fd, 0, SEEK_END));
    printf("disc: seek-before-end %d\n", fioLseek(fd, -4, SEEK_END));
    got = fioRead(fd, buffer, 100);
    printf("disc: read-before-end %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    printf("disc: seek-past-end %d\n", fioLseek(fd, 100, SEEK_SET));
    printf("disc: read-past-end %d\n", fioRead(fd, buffer, 10));
    printf("disc: seek-before-start %d\n", fioLseek(fd, -5, SEEK_SET));
    printf("disc: seek-a-bad-way %d\n", fioLseek(fd, 0, 7));
    printf("disc: read-nothing %d\n", fioRead(fd, buffer, 0));
    // What Sony's does with it is on the console: the bytes come out there, before this line
    printf("disc: write %d\n", fioWrite(fd, "WXYZ", 4));
    printf("disc: close %d\n", fioClose(fd) < 0 ? -1 : 1);
    // The number is 2, which is the console's while no file has it: a read there gets nothing
    printf("disc: read-after-close %d\n", fioRead(fd, buffer, 4));
    printf("disc: close-again %d\n", fioClose(fd) < 0 ? -1 : 1);

    // --- A file of many sectors
    fd = fioOpen("cdrom0:\\BIG.BIN;1", FIO_O_RDONLY);
    got = fioRead(fd, buffer, 100000);
    printf("disc: big-whole %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    printf("disc: big-size %d\n", fioLseek(fd, 0, SEEK_END));
    fioLseek(fd, 1000, SEEK_SET);
    got = fioRead(fd, buffer, 3000);
    printf("disc: big-across-sectors %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    fioLseek(fd, 2047, SEEK_SET);
    got = fioRead(fd, buffer, 2);
    printf("disc: big-over-an-edge %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    fioLseek(fd, 4096, SEEK_SET);
    got = fioRead(fd, buffer, 2048);
    printf("disc: big-one-sector %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    fioLseek(fd, 99990, SEEK_SET);
    got = fioRead(fd, buffer, 100);
    printf("disc: big-over-the-end %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    got = fioRead(fd, buffer + 3, 5000); // To a buffer that isn't aligned, from the end
    printf("disc: big-after-the-end %d\n", got);
    fioLseek(fd, 50001, SEEK_SET);
    got = fioRead(fd, buffer + 3, 4099);
    printf("disc: big-unaligned %d %08x\n", got, sum(buffer + 3, got > 0 ? got : 0));

    // --- Two at once, and how many
    int other = fioOpen("cdrom0:\\DIR\\DEEP.BIN;1", FIO_O_RDONLY);
    printf("disc: second-open %d\n", other < 0 ? other : other - fd);
    fioLseek(fd, 10, SEEK_SET);
    got = fioRead(other, buffer, 5000);
    printf("disc: second-whole %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    got = fioRead(fd, buffer, 10);
    printf("disc: first-kept-its-place %d %08x\n", got, sum(buffer, got > 0 ? got : 0));
    fioClose(other);
    fioClose(fd);
    int many[40], count = 0;
    while (count < 40 && (many[count] = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_RDONLY)) >= 0) {
        ++count;
    }
    printf("disc: opens-at-once %d\n", count);
    printf("disc: one-too-many %d\n", count < 40 ? many[count] : 0);
    for (int i = 0; i < count; ++i) {
        fioClose(many[i]);
    }
    fd = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_RDONLY);
    printf("disc: open-after-closing-them %d\n", fd < 0 ? fd : 1);
    fioClose(fd);

    printf("disc: all finished\n");
    SleepThread();
    return 0;
}
