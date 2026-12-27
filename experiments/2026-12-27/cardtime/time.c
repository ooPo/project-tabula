// How long the card's module takes to write and read a file, by the fields that go by: a
// file of each of three sizes is made and written in pieces of 64 KB, and the largest is read
// back. run.py runs it under Sony's BIOS and on Tabula's image, on a formatted card and on
// one with its first 5,000 clusters taken, and counts the commands sent to the card.
// Never for a console's card.

#include <kernel.h>
#include <libmc.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

enum { READ = 1, WRITE = 2, CREATE = 0x200, PIECE = 65536, VBLANK_START = 2 };

static unsigned char data[PIECE] __attribute__((aligned(64)));
static volatile int fields;

static int on_vblank(int cause) {
    (void)cause;
    ++fields;
    return 0;
}

static int done(void) {
    int result = -99;
    mcSync(0, NULL, &result);
    return result;
}

int main(void) {
    static const int sizes[] = {65536, 262144, 1048576};
    char name[32];
    int type, free, format;
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:MCMAN", 0, NULL);
    SifLoadModule("rom0:MCSERV", 0, NULL);
    mcInit(MC_TYPE_MC);
    mcGetInfo(0, 0, &type, &free, &format);
    printf("time: info %d, free %d\n", done(), free);
    AddIntcHandler(VBLANK_START, on_vblank, 0);
    EnableIntc(VBLANK_START);
    mcMkDir(0, 0, "/TIME");
    printf("time: folder %d\n", done());
    for (int i = 0; i < 3; ++i) {
        sprintf(name, "/TIME/F%d", i);
        memset(data, 0x40 + i, sizeof data);
        const int began = fields;
        mcOpen(0, 0, name, CREATE | WRITE);
        const int file = done();
        int wrote = 0;
        for (int at = 0; file >= 0 && at < sizes[i]; at += PIECE) {
            mcWrite(file, data, PIECE);
            const int got = done();
            wrote += got > 0 ? got : 0;
        }
        mcClose(file);
        done();
        printf("time: wrote %d of %d bytes in %d fields\n", wrote, sizes[i], fields - began);
    }
    const int began = fields;
    mcOpen(0, 0, "/TIME/F2", READ);
    const int file = done();
    int read = 0;
    for (int at = 0; file >= 0 && at < sizes[2]; at += PIECE) {
        mcRead(file, data, PIECE);
        const int got = done();
        read += got > 0 ? got : 0;
    }
    mcClose(file);
    done();
    printf("time: read %d bytes in %d fields\n", read, fields - began);
    printf("time: all finished\n");
    SleepThread();
    return 0;
}
