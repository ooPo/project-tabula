// OSDSYS: the program the kernel starts. On a console it's what shows the browser and starts a
// disc. Tabula's starts the disc's program if a disc names one, and says what it found on
// the EE's serial port either way; with no disc to start, an image that has the card's and
// the pad's modules shows screens of its own (screens.c, docs/osdsys.md).
//
// The name is part of the interface: programs start `rom0:OSDSYS` to go back to it, and
// Project Emotion's emulator swaps a program given with --elf in where the image's starts.
//
// A PlayStation 2 disc has a text file, SYSTEM.CNF, with a line `BOOT2 = ` and the program's
// name. It's read through the IOP's file service as a program's library reads a file
// (PS2SDK's public fileio-common.h), and the program is started with LoadExecPS2.

// The program is compiled as one file: its parts are included here, in the order each needs.
// The card's parts are for an image that stands alone, with the card's and the
// controllers' modules in it (the Makefile's STANDS_ALONE)
#include "../eeload/link.h"
#include "settings.c"
#ifdef STANDS_ALONE
#include "history.c"
#include "screens.c"
#endif

enum { OPEN = 0, CLOSE = 1, READ = 2, FOR_READING = 1, TEXT = 1024 };

struct Ends { // What a read sends back of the bytes that don't fill 16 at either end
    u32 size1, size2;
    u32 to1, to2;
    u8 bytes1[16], bytes2[16];
};

static u32 asked[16] __attribute__((aligned(64)));
static struct Ends ends __attribute__((aligned(64)));
static char text[TEXT] __attribute__((aligned(64)));
static char name[128];

// A file's first bytes, into `text`: the disc's SYSTEM.CNF, or the ROM's ROMVER. How many
// bytes, or less than 0.
static s32 read_text(const char* path) {
    u32 buffer;
    const u32 server = bind(FILE_SERVICE, &buffer);
    if (!server) {
        return -1;
    }
    u32* sent = AROUND_THE_CACHE(asked);
    for (u32 i = 0; i < 16; ++i) {
        sent[i] = 0;
    }
    sent[0] = FOR_READING;
    for (u32 i = 0; path[i]; ++i) {
        ((char*)&sent[1])[i] = path[i];
    }
    const s32 file = (s32)call(server, buffer, OPEN, asked, 64, 4)[0];
    if (file < 0) {
        return file;
    }
    sent[0] = (u32)file;
    sent[1] = (u32)text;
    sent[2] = TEXT - 16;
    sent[3] = (u32)&ends;
    s32 size = (s32)call(server, buffer, READ, asked, 16, 4)[0];
    const struct Ends* at_ends = (const struct Ends*)((u32)&ends | 0x20000000);
    char* around = AROUND_THE_CACHE(text);
    if (size > 0) { // What didn't fill a last 16 comes apart from the rest
        for (u32 i = 0; i < at_ends->size2 && i < 16; ++i) {
            around[at_ends->to2 - (u32)text + i] = (char)at_ends->bytes2[i];
        }
        around[size] = 0;
    }
    sent[0] = (u32)file;
    call(server, buffer, CLOSE, asked, 16, 4);
    return size;
}

// The value of the line `key = value` in the settings, into `name`. 0 if there's no such line.
static int value_of(const char* key) {
    const char* at = AROUND_THE_CACHE(text);
    while (*at) {
        const char* k = key;
        while (*k && *at == *k) {
            ++at, ++k;
        }
        while (!*k && (*at == ' ' || *at == '\t')) {
            ++at;
        }
        if (!*k && *at == '=') {
            ++at;
            while (*at == ' ' || *at == '\t') {
                ++at;
            }
            u32 length = 0;
            while (*at && *at != '\r' && *at != '\n' && *at != ' ' && length < sizeof name - 1) {
                name[length++] = *at++;
            }
            name[length] = 0;
            return length > 0;
        }
        while (*at && *at != '\n') {
            ++at;
        }
        if (*at) {
            ++at;
        }
    }
    return 0;
}

void osdsys_main(void) {
    // At a reset the IOP starts as this does, and is waited for. Handed a console's EE, it
    // has been up since before the kernel was, as the link's word 2 says, and its flag for
    // having started may have been put down long ago (docs/history/console-iop.md).
    const int handed = sys(K_SifGetReg, 0x80000002, 0, 0, 0) != 0;
    while (!sys(K_SifGetReg, 0x80000002, 0, 0, 0) && !(sys(K_SifGetReg, IOP_FLAGS, 0, 0, 0) & STARTED)) {
    }
    start_link(0);
    if (!handed) {
        read_console_settings(); // Of Tabula's own drive server: an IOP that was running has Sony's
    }
    if (read_text("cdrom0:\\SYSTEM.CNF;1") <= 0) {
        say("tabula: OSDSYS has nothing to start: no disc with a SYSTEM.CNF\n");
    } else if (!value_of("BOOT2")) {
        say("tabula: OSDSYS has nothing to start: the disc's SYSTEM.CNF has no BOOT2\n");
    } else {
        say("tabula: OSDSYS starts ");
        say(name);
        say("\n");
#ifdef STANDS_ALONE
        if (!handed) {
            keep_history(name);
        }
#else
        (void)handed;
#endif
        sys(K_LoadExecPS2, (u32)name, 0, 0, 0);
    }
#ifdef STANDS_ALONE
    if (!handed) {
        if (read_text("rom0:ROMVER") >= 14) { // What the image says of itself, for the version's screen
            const char* around = AROUND_THE_CACHE(text);
            for (u32 i = 0; i < 14; ++i) {
                rom_version[i] = around[i];
            }
        }
        show_screens(); // Comes back only when the image hasn't the modules for them
    }
#endif
    for (;;) {
        sys(K_SleepThread, 0, 0, 0, 0);
    }
}
