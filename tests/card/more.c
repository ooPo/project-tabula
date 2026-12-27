// What a program gets from the rest of the memory card's calls, by both of the ROM's
// protocols: the older (MCMAN and MCSERV; built with -DOLDER) and the newer (XMCMAN and
// XMCSERV). PS2SDK's libmc is asked to flush, to count a folder's free entries, to rename,
// to set a file's times and mode, to write more than there's room for, to unformat and to
// format, and what an empty slot answers. scripts/card-test runs it in Project Emotion's emulator, under Sony's
// BIOS to make the record and on Tabula's image to hold it to that, and holds the card
// afterwards to the card Sony's left. Never for a console's card.

#include <kernel.h>
#include <timer.h>
#include <libmc.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

// The card library's own numbers for a file's opening, which aren't the C library's
enum { READ = 1, WRITE = 2, CREATE = 0x200 };

static sceMcTblGetDir entries[16] __attribute__((aligned(64)));
static unsigned char data[70000] __attribute__((aligned(64)));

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

static void close_file(int file) {
    mcClose(file);
    printf("files: close: %d\n", done());
}

static sceMcTblGetDir set __attribute__((aligned(64)));

// Sets what `flags` name of a file's entry: 1 when it was made, 2 when it was changed, 4 its
// mode, 0x10 its name. The newer library's mcRename is this call with 0x10, as watched.
static void set_info(const char* what, const char* path, unsigned flags, unsigned mode, const char* name) {
    memset(&set, 0, sizeof set);
    set._Create.Year = 1999, set._Create.Month = 3, set._Create.Day = 4;
    set._Create.Hour = 5, set._Create.Min = 6, set._Create.Sec = 7;
    set._Modify.Year = 2001, set._Modify.Month = 8, set._Modify.Day = 9;
    set._Modify.Hour = 10, set._Modify.Min = 11, set._Modify.Sec = 12;
    set.AttrFile = mode;
    strcpy((char*)set.EntryName, name);
    mcSetFileInfo(0, 0, path, &set, flags);
    printf("files: %s: %d\n", what, done());
}

static void entries_free(const char* path) {
#ifndef OLDER
    mcGetEntSpace(0, 0, path);
    printf("files: entries free in %s: %d\n", path, done());
#endif
}

static void make_file(const char* path, unsigned seed, int size) {
    const int file = open_file(path, WRITE | CREATE);
    write_file(file, seed, size);
    close_file(file);
}

// Waits two seconds, says so and waits two more. Sony's modules go on writing to the card
// after a call is answered, and a run that stops here to keep the card stops a little after
// the words are printed.
static void wait_seconds(int seconds) {
    for (int i = 0; i < seconds * 120; ++i) {
        const unsigned from = cpu_ticks();
        while (cpu_ticks() - from < 294912000 / 120) {
        }
    }
}

static void pause(const char* what) {
    wait_seconds(2);
    printf("files: paused %s\n", what);
    wait_seconds(2);
}

int main(void) {
    printf("files: starting\n");
    SifInitRpc(0);
    SifLoadFileInit();
#ifdef OLDER
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    printf("files: mcInit returned %d\n", mcInit(MC_TYPE_MC));
#else
    SifLoadModule("rom0:XSIO2MAN", 0, NULL);
    SifLoadModule("rom0:XMCMAN", 0, NULL);
    SifLoadModule("rom0:XMCSERV", 0, NULL);
    printf("files: mcInit returned %d\n", mcInit(MC_TYPE_XMC));
#endif
    info("first");
    info("again");

    // The slot with nothing in it
    int type = -99, free = -99, format = -99;
    mcGetInfo(1, 0, &type, &free, &format);
    int result = done();
    printf("files: empty slot: info %d, type %d, free %d, format %d\n", result, type, free, format);
    mcOpen(1, 0, "/A.BIN", READ);
    printf("files: empty slot: open %d\n", done());
    mcMkDir(1, 0, "/MORE");
    printf("files: empty slot: make a folder %d\n", done());
    mcGetDir(1, 0, "/*", 0, 16, entries);
    printf("files: empty slot: list %d\n", done());
    mcDelete(1, 0, "/A.BIN");
    printf("files: empty slot: delete %d\n", done());

    mcMkDir(0, 0, "/MORE");
    printf("files: make /MORE: %d\n", done());
    int file = open_file("/MORE/A.BIN", WRITE | CREATE);
    write_file(file, 1, 300);
    list("/MORE/*");
    mcFlush(file);
    printf("files: flush: %d\n", done());
    list("/MORE/*");
    mcFlush(7);
    printf("files: flush a file that isn't open: %d\n", done());
    close_file(file);
    list("/MORE/*");
    file = open_file("/MORE/A.BIN", READ);
    read_file(file, 20);
    close_file(file);

    entries_free("/MORE");
    entries_free("/");
    entries_free("/NONE");
    make_file("/MORE/D.BIN", 4, 10);
    entries_free("/MORE");
    make_file("/MORE/E.BIN", 5, 10);
    entries_free("/MORE");
    mcDelete(0, 0, "/MORE/D.BIN");
    printf("files: delete D.BIN: %d\n", done());
    entries_free("/MORE");

    set_info("set nothing", "/MORE/A.BIN", 0, 0x8437, "Z.BIN");
    set_info("set when it was made", "/MORE/A.BIN", 1, 0x8437, "Z.BIN");
    list("/MORE/*");
    set_info("set when it was changed", "/MORE/A.BIN", 2, 0x8437, "Z.BIN");
    list("/MORE/*");
    set_info("set its mode to 8437", "/MORE/A.BIN", 4, 0x8437, "Z.BIN");
    list("/MORE/*");
    file = open_file("/MORE/A.BIN", READ); // Whether a close marks a file that wasn't written
    close_file(file);
    list("/MORE/*");
    file = open_file("/MORE/A.BIN", WRITE);
    close_file(file);
    list("/MORE/*");
    make_file("/MORE/C.BIN", 2, 10);
    set_info("set a mode to ffff", "/MORE/C.BIN", 4, 0xFFFF, "Z.BIN");
    set_info("set a mode to 0", "/MORE/A.BIN", 4, 0, "Z.BIN");
    list("/MORE/*");
    set_info("set three of E.BIN", "/MORE/E.BIN", 7, 0x8415, "F.BIN");
    list("/MORE/*");
    set_info("set the folder's mode to a427", "/MORE", 4, 0xA427, "Z");
    set_info("set when the folder was made and changed", "/MORE", 3, 0, "Z");
    list("/*");
    list("/MORE/*");
    set_info("set one that isn't there", "/NONE", 4, 0xA427, "Z");
    set_info("set one in a folder that isn't there", "/NONE/A.BIN", 4, 0xA427, "Z");

    set_info("rename A.BIN to B.BIN", "/MORE/A.BIN", 0x10, 0, "B.BIN");
    list("/MORE/*");
    set_info("rename one that isn't there", "/MORE/NONE.BIN", 0x10, 0, "C.BIN");
    set_info("rename one in a folder that isn't there", "/NONE/A.BIN", 0x10, 0, "C.BIN");
    set_info("rename to a name that's taken", "/MORE/C.BIN", 0x10, 0, "E.BIN");
    set_info("rename to the name of one deleted", "/MORE/C.BIN", 0x10, 0, "D.BIN");
    set_info("rename and set the rest", "/MORE/E.BIN", 0x17, 0x8497, "F.BIN");
    set_info("rename the folder", "/MORE", 0x10, 0, "LESS");
    list("/*");
    list("/LESS/*");
    list("/MORE/*");
    file = open_file("/EMPTY.BIN", WRITE | CREATE); // Made and never written
    close_file(file);
    list("/*");
    // Files that end where a cluster does
    make_file("/EXACT.BIN", 9, 2048);
    file = open_file("/TWICE.BIN", WRITE | CREATE);
    write_file(file, 10, 1024);
    write_file(file, 11, 1024);
    close_file(file);
    info("before the big write");

    // A write that the card may not have room for
    file = open_file("/BIG.BIN", WRITE | CREATE);
    write_file(file, 3, 70000);
    write_file(file, 6, 100);
    close_file(file);
    info("after the big write");
    list("/*");
    file = open_file("/BIG.BIN", READ);
    read_file(file, 40000);
    close_file(file);
    file = open_file("/SMALL.BIN", WRITE | CREATE);
    write_file(file, 7, 100);
    close_file(file);
    mcMkDir(0, 0, "/LAST");
    printf("files: make /LAST: %d\n", done());
    list("/*");
    // A folder made where an entry is free for it and, on a full card, no cluster is
    mcDelete(0, 0, "/SMALL.BIN");
    printf("files: delete SMALL.BIN: %d\n", done());
    mcMkDir(0, 0, "/FITS");
    printf("files: make /FITS in its entry: %d\n", done());
    list("/*");
    mcDelete(0, 0, "/FITS");
    printf("files: delete /FITS: %d\n", done());
    list("/*");
    // More files open at once than may be, and then one made anew over one that's there
    static const char* const many[6] = {"/EXACT.BIN", "/TWICE.BIN", "/EMPTY.BIN", "/BIG.BIN", "/LESS/C.BIN", "/LESS/B.BIN"};
    int opened[6];
    for (int i = 0; i < 6; ++i) {
        opened[i] = open_file(many[i], READ);
    }
    file = open_file("/LESS/F.BIN", WRITE | CREATE);
    if (file >= 0) {
        close_file(file);
    }
    for (int i = 0; i < 6; ++i) {
        if (opened[i] >= 0) {
            close_file(opened[i]);
        }
    }
    list("/LESS/*");
    info("before the unformat");
    pause("with files");

    mcUnformat(0, 0);
    printf("files: unformat: %d\n", done());
    info("unformatted");
    info("again");
    pause("unformatted");
    mcGetDir(0, 0, "/*", 0, 16, entries);
    printf("files: list an unformatted card: %d\n", done());
    file = open_file("/X.BIN", WRITE | CREATE);
    mcMkDir(0, 0, "/X");
    printf("files: make a folder on it: %d\n", done());
    mcFormat(0, 0);
    printf("files: format: %d\n", done());
    info("formatted");
    info("again");
    list("/*");
    make_file("/Y.BIN", 8, 3000);
    list("/*");
    mcFormat(0, 0);
    printf("files: format a card with a file: %d\n", done());
    info("formatted twice");
    list("/*");
    mcUnformat(0, 0);
    printf("files: unformat: %d\n", done());
    mcUnformat(0, 0);
    printf("files: unformat it again: %d\n", done());
    info("unformatted twice");
    info("again");
    mcFormat(0, 0);
    printf("files: format: %d\n", done());
    info("formatted");
    mcUnformat(0, 0);
    printf("files: unformat: %d\n", done());
    mcFormat(0, 0);
    printf("files: format with nothing asked between: %d\n", done());
    info("after it");
    info("again");
    mcFormat(0, 0);
    printf("files: format: %d\n", done());
    info("formatted");
    list("/*");
    mcFormat(1, 0);
    printf("files: format an empty slot: %d\n", done());
    mcUnformat(1, 0);
    printf("files: unformat an empty slot: %d\n", done());
    printf("files: all finished\n");
    SleepThread();
    return 0;
}
