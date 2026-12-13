// What Sony's CDVDMAN does with the calls that read a disc, seen in the emulator: watched,
// not measured (docs/design.md). The drive that answers is the emulator's, which Project
// Emotion holds to a console's; what's asked here is the driver's part: what each call
// returns, what it leaves the error and the status as, and who waits for whom. The disc is
// one of nobody's, made by scripts/module-test from disc.txt: every sector it has says
// which sector it is.

#include <cdvdman.h>
#include <loadcore.h>
#include <stdio.h>
#include <sysclib.h>
#include <thbase.h>

static u8 sectors[32 * 2048 + 16] __attribute__((aligned(16)));
static sceCdRMode mode = {0, SCECdSpinNom, SCECdSecS2048, 0};

static void say_drive(const char* when) {
    const int type = sceCdGetDiskType();
    const int status = sceCdStatus();
    const int error = sceCdGetError();
    printf("watch: %s: disc type %02x, status %02x, error %02x, ready %d, sync %d\n", when, type,
           status, error, sceCdDiskReady(1), sceCdSync(1));
}

// Whether `count` sectors from `first` are in the buffer as the disc has them, and whether
// the 16 bytes past them are as they were left.
static int as_on_disc(u32 first, u32 count) {
    const u32* words = (const u32*)sectors;
    for (u32 s = 0; s < count; ++s) {
        for (u32 i = 0; i < 512; ++i) {
            if (words[s * 512 + i] != (first + s) * 0x9E3779B1u + i) {
                return 0;
            }
        }
    }
    for (u32 i = 0; i < 16; ++i) {
        if (sectors[count * 2048 + i] != 0xEE) {
            return -1;
        }
    }
    return 1;
}

static void read(const char* what, u32 first, u32 count) {
    memset(sectors, 0xEE, sizeof sectors);
    const int returned = sceCdRead(first, count, sectors, &mode);
    const int at_once = sceCdSync(1);
    const int error_at_once = sceCdGetError();
    const int waited = sceCdSync(0);
    printf("watch: %s: returned %d, sync at once %d with error %02x, sync that waits %d, then "
           "error %02x status %02x, as on the disc %d\n",
           what, returned, at_once, error_at_once, waited, sceCdGetError(), sceCdStatus(),
           as_on_disc(first, count));
}

static void command(const char* what, int returned) {
    const int at_once = sceCdSync(1);
    const int waited = sceCdSync(0);
    printf("watch: %s: returned %d, sync at once %d, sync that waits %d, then error %02x "
           "status %02x\n",
           what, returned, at_once, waited, sceCdGetError(), sceCdStatus());
}

static volatile int below_ran;

static void below(void* arg) {
    (void)arg;
    below_ran = 1;
}

int _start(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    say_drive("at the start");
    printf("watch: ready, waiting: %d\n", sceCdDiskReady(0));

    command("standby", sceCdStandby());
    say_drive("after standby");
    command("seek to 1000", sceCdSeek(1000));
    read("16 sectors at 1000", 1000, 16);
    read("the same again", 1000, 16);
    read("1 sector at 0", 0, 1);
    read("32 sectors far off", 300000, 32);
    read("the disc's last 16", 599984, 16);
    read("no sectors", 1000, 0);
    read("16 past the disc's end", 600000, 16);
    say_drive("after reading past the end");
    read("16 at 1016 after that", 1016, 16);

    // A seek while a read is on its way. (A second read was tried too: it returned 0, and
    // under Sony's the sync that waits then never returned, so it isn't asked here.)
    memset(sectors, 0xEE, sizeof sectors);
    const int first = sceCdRead(300000, 16, sectors, &mode);
    const int seek = sceCdSeek(1000);
    const int waited = sceCdSync(0);
    printf("watch: a read returned %d, a seek at once %d, sync that waits %d, error %02x, the "
           "read's sectors as on the disc %d\n",
           first, seek, waited, sceCdGetError(), as_on_disc(300000, 16));

    // Who runs while a thread waits for the drive: a thread below this one, started just
    // before a read.
    iop_thread_info_t info;
    ReferThreadStatus(0, &info);
    iop_thread_t lower = {TH_C, 0, below, 0x800, info.currentPriority + 1};
    StartThread(CreateThread(&lower), 0);
    sceCdRead(300000, 16, sectors, &mode);
    const int before_wait = below_ran;
    sceCdSync(0);
    printf("watch: a thread below ran before the wait %d, and by its end %d\n", before_wait,
           below_ran);

    // The speeds a read may ask for, and tries: what the drive is told for each is seen in
    // the emulator's log of its registers.
    static const u8 speeds[] = {0, 1, 2, 3, 4, 5, 10, 11, 20, 6, 255};
    for (unsigned i = 0; i < sizeof speeds; ++i) {
        mode.spindlctrl = speeds[i];
        mode.trycount = (u8)(i == 3 ? 5 : i == 4 ? 255 : 0);
        memset(sectors, 0xEE, sizeof sectors);
        const int returned = sceCdRead(1000 + i, 1, sectors, &mode);
        const int waited = sceCdSync(0);
        printf("watch: a read at speed %d with %d tries: returned %d, sync %d, error %02x, as "
               "on the disc %d\n",
               speeds[i], mode.trycount, returned, waited, sceCdGetError(),
               as_on_disc(1000 + i, 1));
    }
    mode.spindlctrl = SCECdSpinNom;
    mode.trycount = 0;

    command("pause", sceCdPause());
    command("stop", sceCdStop());
    say_drive("after stop");
    read("16 at 1000 from stopped", 1000, 16);

    static u8 toc[2064 + 16];
    memset(toc, 0xEE, sizeof toc);
    const int got = sceCdGetToc(toc);
    u32 sum = 0;
    for (u32 i = 0; i < 2064; ++i) {
        sum = sum * 31 + toc[i];
    }
    printf("watch: the table of contents: returned %d, error %02x, sum %08x, starts %02x %02x "
           "%02x %02x, and past its 2064 bytes %02x\n",
           got, sceCdGetError(), (unsigned)sum, toc[0], toc[1], toc[2], toc[3], toc[2064]);
    say_drive("at the end");
    printf("watch: start returns\n");
    return MODULE_RESIDENT_END;
}
