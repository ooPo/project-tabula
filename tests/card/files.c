// What a program gets from the memory card's files: the ROM's SIO2MAN, MCMAN and MCSERV
// asked for, then PS2SDK's libmc asked to list, make, write, read and delete on the card
// in the first slot. scripts/card-test runs it in Project Emotion's emulator, under Sony's
// BIOS to make the record and on Tabula's image to hold it to that, and holds the card
// afterwards to the card Sony's left. Never for a console's card.

#include <kernel.h>
#include <libmc.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

// The card library's own numbers for a file's opening, which aren't the C library's
enum { READ = 1, WRITE = 2, CREATE = 0x200 };

static sceMcTblGetDir entries[16] __attribute__((aligned(64)));
static unsigned char data[70000] __attribute__((aligned(64)));
static char where[1024] __attribute__((aligned(64)));

static int done(void) {
    int result = -99;
    mcSync(0, NULL, &result);
    return result;
}

static void fill(unsigned seed, int size) {
    for (int i = 0; i < size; ++i) {
        seed = seed * 1103515245 + 12345;
        data[i] = seed >> 16;
    }
}

static unsigned sum(int size) {
    unsigned all = 0;
    for (int i = 0; i < size; ++i) {
        all = all * 31 + data[i];
    }
    return all;
}

static void info(const char* when) {
    int type = -99, free = -99, format = -99;
    mcGetInfo(0, 0, &type, &free, &format);
    const int result = done();
    printf("files: %s: info %d, type %d, free %d, format %d\n", when, result, type, free, format);
}

static void list(const char* path) {
    memset(entries, 0xEE, sizeof entries);
    mcGetDir(0, 0, path, 0, 16, entries);
    const int count = done();
    printf("files: list %s: %d\n", path, count);
    for (int i = 0; i < count && i < 16; ++i) {
        const sceMcTblGetDir* e = &entries[i];
        printf("files:   %-12s size %u attr %04x, made %04d-%02d-%02d %02d:%02d:%02d, changed "
               "%04d-%02d-%02d %02d:%02d:%02d\n", e->EntryName, (unsigned)e->FileSizeByte, e->AttrFile,
               e->_Create.Year, e->_Create.Month, e->_Create.Day, e->_Create.Hour, e->_Create.Min, e->_Create.Sec,
               e->_Modify.Year, e->_Modify.Month, e->_Modify.Day, e->_Modify.Hour, e->_Modify.Min, e->_Modify.Sec);
    }
}

static int open_file(const char* path, int mode) {
    mcOpen(0, 0, path, mode);
    const int file = done();
    printf("files: open %s mode %x: %d\n", path, mode, file);
    return file;
}

static void write_file(int file, unsigned seed, int size) {
    fill(seed, size);
    mcWrite(file, data, size);
    printf("files: write %d bytes: %d\n", size, done());
}

static void read_file(int file, int size) {
    memset(data, 0xEE, sizeof data);
    mcRead(file, data, size);
    const int got = done();
    printf("files: read %d bytes: %d, sum %08x\n", size, got, got > 0 ? sum(got) : 0);
}

static void seek_file(int file, int offset, int origin) {
    mcSeek(file, offset, origin);
    printf("files: seek %d from %d: %d\n", offset, origin, done());
}

static void close_file(int file) {
    mcClose(file);
    printf("files: close: %d\n", done());
}

int main(void) {
    printf("files: starting\n");
    SifInitRpc(0);
    SifLoadFileInit();
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    printf("files: mcInit returned %d\n", mcInit(MC_TYPE_MC));
    info("first");
    info("again");
    list("/*");

    mcMkDir(0, 0, "/TABULA");
    printf("files: make /TABULA: %d\n", done());
    mcMkDir(0, 0, "/TABULA");
    printf("files: make it again: %d\n", done());
    list("/*");
    list("/TABULA/*");
    info("after a folder");

    int file = open_file("/TABULA/A.BIN", WRITE | CREATE);
    write_file(file, 1, 100);
    write_file(file, 2, 3000);
    close_file(file);
    list("/TABULA/*");
    info("after a file");

    file = open_file("/TABULA/A.BIN", READ);
    read_file(file, 50);
    seek_file(file, 1000, 0);
    read_file(file, 200);
    seek_file(file, -10, 2);
    read_file(file, 200);
    read_file(file, 200);
    seek_file(file, 0, 0);
    read_file(file, 4000);
    close_file(file);

    file = open_file("/TABULA/BIG.BIN", WRITE | CREATE);
    write_file(file, 3, 70000);
    close_file(file);
    info("after a big file");
    file = open_file("/TABULA/BIG.BIN", READ);
    read_file(file, 70000);
    seek_file(file, 65000, 0);
    read_file(file, 1000);
    close_file(file);

    file = open_file("/TABULA/A.BIN", READ | WRITE);
    seek_file(file, 50, 0);
    write_file(file, 4, 20);
    seek_file(file, 0, 0);
    read_file(file, 4000);
    close_file(file);

    open_file("/TABULA/NONE.BIN", READ);
    open_file("/NOWHERE/A.BIN", WRITE | CREATE);
    mcChdir(0, 0, "/TABULA", where);
    printf("files: go to /TABULA: %d, from %s\n", done(), where);
    list("*");
    file = open_file("A.BIN", READ);
    close_file(file);
    mcChdir(0, 0, "/", where);
    printf("files: go to /: %d, from %s\n", done(), where);

    mcDelete(0, 0, "/TABULA");
    printf("files: delete /TABULA with files in it: %d\n", done());
    mcDelete(0, 0, "/TABULA/A.BIN");
    printf("files: delete A.BIN: %d\n", done());
    mcDelete(0, 0, "/TABULA/A.BIN");
    printf("files: delete it again: %d\n", done());
    list("/TABULA/*");
    info("after a delete");

    file = open_file("/TABULA/C.BIN", WRITE | CREATE);
    write_file(file, 5, 1500);
    close_file(file);
    list("/TABULA/*");

    // A folder in a folder, and what its two first entries say
    mcMkDir(0, 0, "/TABULA/SUB");
    printf("files: make /TABULA/SUB: %d\n", done());
    mcMkDir(0, 0, "/NOWHERE/SUB");
    printf("files: make /NOWHERE/SUB: %d\n", done());
    file = open_file("/TABULA/SUB/D.BIN", WRITE | CREATE);
    write_file(file, 6, 10);
    close_file(file);
    list("/TABULA/SUB/*");
    list("/TABULA/*");
    info("after a folder in a folder");

    // A file that's there, opened to be made: what's left of it
    file = open_file("/TABULA/C.BIN", WRITE | CREATE);
    write_file(file, 7, 40);
    close_file(file);
    list("/TABULA/C*");
    file = open_file("/TABULA/C.BIN", READ);
    read_file(file, 4000);
    close_file(file);
    info("after making a file again");

    // Memory that doesn't start on sixteen bytes, both ways
    file = open_file("/TABULA/E.BIN", READ | WRITE | CREATE);
    fill(8, 300);
    mcWrite(file, data + 3, 200);
    printf("files: write 200 bytes from an odd address: %d\n", done());
    seek_file(file, 0, 0);
    memset(data, 0xEE, 400);
    mcRead(file, data + 5, 150);
    int got = done();
    printf("files: read 150 bytes to an odd address: %d, sum %08x, before %02x, after %02x\n", got,
           sum(160), data[4], data[155]);
    seek_file(file, 0, 0);
    memset(data, 0xEE, 400);
    mcRead(file, data + 9, 5);
    got = done();
    printf("files: read 5 bytes to an odd address: %d, sum %08x\n", got, sum(32));
    // Two files open at once, and a number that isn't a file's
    const int second = open_file("/TABULA/BIG.BIN", READ);
    read_file(second, 100);
    read_file(file, 100);
    close_file(second);
    close_file(file);
    close_file(file);
    read_file(7, 10);

    // More entries than are asked for, and the rest asked for after
    memset(entries, 0xEE, sizeof entries);
    mcGetDir(0, 0, "/TABULA/*", 0, 2, entries);
    got = done();
    printf("files: list two of /TABULA: %d, %s and %s\n", got, entries[0].EntryName, entries[1].EntryName);
    mcGetDir(0, 0, "/TABULA/*", 1, 2, entries);
    got = done();
    printf("files: and two more: %d, %s and %s\n", got, entries[0].EntryName, entries[1].EntryName);
    mcGetDir(0, 0, "/TABULA/*", 1, 16, entries);
    got = done();
    printf("files: and the rest: %d, %s\n", got, got > 0 ? (char*)entries[0].EntryName : "none");

    // A folder with nothing in it, deleted, and one with something
    mcDelete(0, 0, "/TABULA/SUB");
    printf("files: delete /TABULA/SUB with a file in it: %d\n", done());
    mcDelete(0, 0, "/TABULA/SUB/D.BIN");
    printf("files: delete D.BIN: %d\n", done());
    mcDelete(0, 0, "/TABULA/SUB");
    printf("files: delete /TABULA/SUB: %d\n", done());
    list("/TABULA/*");
    list("/*");
    info("at the end");
    printf("files: all finished\n");
    SleepThread();
    return 0;
}
