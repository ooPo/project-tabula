// The driver of the disc drive: Tabula's own, built into the core, under the name and the
// numbers of Sony's CDVDMAN (PS2SDK's public cdvdman.h). docs/iop/cdvdman.md has what was
// watched of Sony's, which this does: what each call writes to the drive's registers and
// the DMA's, in what order, and what it returns.
//
// So far it's the calls that read a disc, and the one that sends an S command. The only S
// commands the core sends of itself are the four that read and write the console's settings
// and the two that read and set the clock, when the drive's server is asked for them
// (cdvdfsv.c): none of MagicGate's.

#include "core.h"

#define DRIVE(offset) (*(volatile u8*)(0xBF402000 + (offset)))
#define DMA_ADDRESS REGISTER(0xBF8010B0)
#define DMA_BLOCKS REGISTER(0xBF8010B4)
#define DMA_CONTROL REGISTER(0xBF8010B8)
#define DMA_CHANNELS REGISTER(0xBF8010F0)
enum {
    COMMAND = 0x04,    // An N command's number: writing it starts it
    N_STATUS = 0x05,   // Read: whether the drive takes a command. Written: a parameter's byte
    ERROR = 0x06,      // Read: the last command's error. Written: what a transfer is to be
    INTERRUPT = 0x08,  // Why the drive interrupts, put down by writing it back
    STATUS = 0x0A,
    DISC_TYPE = 0x0F,

    N_READY_MASK = 0xC0,
    N_READY = 0x40,

    N_STANDBY = 0x02,
    N_STOP = 0x03,
    N_PAUSE = 0x04,
    N_SEEK = 0x05,
    N_READ = 0x06,
    N_TOC = 0x09,

    FOR_SECTORS = 0x80, // What Sony's writes to ERROR ahead of a read, and of the contents
    FOR_CONTENTS = 0x84,
    DMA_GO = 0x41000200,
    DMA_CHANNEL_ON = 0x8000,

    COMPLETE = 2, // What sceCdDiskReady answers
    NOT_READY = 6,
};

static volatile u32 done;       // The last command has ended: nothing has, at first
static volatile u32 on_its_way; // One is with the drive
static volatile u32 error;

void cdvd_interrupt(void) {
    error = DRIVE(ERROR);
    DRIVE(INTERRUPT) = DRIVE(INTERRUPT);
    on_its_way = 0;
    done = 1;
}

static int ready(void) {
    return (DRIVE(N_STATUS) & N_READY_MASK) == N_READY;
}

static s32 send(u32 command, const u8* bytes, u32 count) {
    if (!ready()) {
        return 0;
    }
    const u32 status = interrupts_off();
    for (u32 i = 0; i < count; ++i) {
        DRIVE(N_STATUS) = bytes[i];
    }
    done = 0;
    on_its_way = 1;
    DRIVE(COMMAND) = (u8)command;
    (void)DRIVE(COMMAND);
    interrupts_back(status);
    return 1;
}

static void to_memory(void* to, u32 blocks, u32 words) {
    DMA_CONTROL = 0;
    DMA_ADDRESS = (u32)to & 0x00FFFFFF;
    DMA_BLOCKS = blocks << 16 | words;
    DMA_CONTROL = DMA_GO;
    (void)DMA_CONTROL;
}

s32 lib_cd_standby(void) { return send(N_STANDBY, 0, 0); }
s32 lib_cd_stop(void) { return send(N_STOP, 0, 0); }
s32 lib_cd_pause(void) { return send(N_PAUSE, 0, 0); }

s32 lib_cd_seek(u32 sector) {
    const u8 bytes[4] = {(u8)sector, (u8)(sector >> 8), (u8)(sector >> 16), (u8)(sector >> 24)};
    return send(N_SEEK, bytes, sizeof bytes);
}

// What the drive is told for each speed a read may ask for, as Sony's was seen to tell it
// with a DVD in the drive, the disc's type 0x14, and with a CD, type 0x12
// (docs/iop/cdvdman.md). Any type but a DVD's is taken as a CD's here.
static u8 speed_byte(u8 asked, int dvd) {
    switch (asked) {
    case 0: return dvd ? 0x03 : 0x05;
    case 2: return 0x01;
    case 3: return 0x02;
    case 4: return 0x03;
    case 5: return dvd ? 0x03 : 0x04;
    case 10: return 0x40;
    default: return dvd ? 0x83 : 0x85;
    }
}

// Sectors of 2,048 bytes: the DMA moves each as 16 blocks of 32 words.
s32 lib_cd_read(u32 sector, u32 count, void* to, const struct ReadMode* mode) {
    if (on_its_way) { // Sony's set the DMA up again here, and the read on its way never ended
        return 0;
    }
    const u8 type = DRIVE(DISC_TYPE);
    DRIVE(ERROR) = FOR_SECTORS;
    to_memory(to, count * 16, 32);
    const u8 bytes[11] = {(u8)sector, (u8)(sector >> 8), (u8)(sector >> 16), (u8)(sector >> 24),
                          (u8)count,  (u8)(count >> 8),  (u8)(count >> 16),  (u8)(count >> 24),
                          mode->tries, speed_byte(mode->speed, type == 0x14 || type == 0xFE), 0};
    return send(N_READ, bytes, sizeof bytes);
}

// The disc's table of contents, 2,064 bytes: it's there when this returns.
s32 lib_cd_contents(void* to) {
    if (on_its_way) {
        return 0;
    }
    (void)DRIVE(DISC_TYPE);
    DRIVE(ERROR) = FOR_CONTENTS;
    to_memory(to, 129, 4);
    const u8 bytes[1] = {0};
    if (!send(N_TOC, bytes, sizeof bytes)) {
        return 0;
    }
    while (!done) {
    }
    return 1;
}

s32 lib_cd_error(void) { return (s32)error; }
s32 lib_cd_disc_type(void) { return DRIVE(DISC_TYPE); }
s32 lib_cd_status(void) { return DRIVE(STATUS); }

// Whether the last command has ended: 0 when it has. The form that waits doesn't sleep, and
// no thread below the caller runs meanwhile, as none did under Sony's.
s32 lib_cd_sync(s32 at_once) {
    if (at_once) {
        return !done;
    }
    while (!done) {
    }
    return 0;
}

s32 lib_cd_disk_ready(s32 at_once) {
    if (!at_once) {
        while (!ready()) {
        }
    }
    return ready() ? COMPLETE : NOT_READY;
}

static s32 handler(void* given) {
    (void)given;
    cdvd_interrupt();
    return 1;
}

void set_cdvd(void) {
    lib_register_handler(2, 1, handler, 0);
    lib_enable_line(2);
    DMA_CHANNELS = DMA_CHANNELS | DMA_CHANNEL_ON;
}

// sceCdApplySCmd: one of the drive's second kind of commands, by its number, with the bytes
// it's given and where its answer goes. The registers are used as Project Emotion's probe
// of them uses them on a console (its tests/hardware/iop): what's left of an old answer is
// read away, the bytes given are queued by writing the status register, the command is
// written, and when the drive is no longer busy its answer is read until there's no more.
// It returned 1 under Sony's BIOS (tests/modules/lists).
s32 lib_cd_s_command(u32 command, const u8* given, u32 size, u8* answer) {
    enum { S_COMMAND = 0x16, S_STATUS = 0x17, S_RESULT = 0x18, S_BUSY = 0x80, S_NO_RESULTS = 0x40 };
    const u32 status = interrupts_off();
    while (!(DRIVE(S_STATUS) & S_NO_RESULTS)) {
        (void)DRIVE(S_RESULT);
    }
    for (u32 i = 0; i < size; ++i) {
        DRIVE(S_STATUS) = given[i];
    }
    DRIVE(S_COMMAND) = (u8)command;
    for (u32 spins = 0; (DRIVE(S_STATUS) & S_BUSY) && spins < 1000000; ++spins) {
    }
    for (u32 got = 0; !(DRIVE(S_STATUS) & S_NO_RESULTS) && got < 16; ++got) {
        answer[got] = DRIVE(S_RESULT);
    }
    interrupts_back(status);
    return 1;
}
