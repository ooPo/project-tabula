// The starter: what starts the IOP when a restart's image has its own SYSMEM and LOADCORE
// (docs/iop/corestart.md, docs/history/milestone-4.md). The core copies it to 0x00100000 and jumps
// to it, with the image; from there nothing of the core is used, because the first module
// is loaded where the core lies. It does what Sony's start was watched to do, with its
// places for things:
//
//   - the image is copied to 0x00101D00, and a list made at 0x00101920 of where each of
//     the boot list's modules has its file: the image's, or Tabula's ROM's, if either has one;
//   - SYSMEM's is loaded at 0x800 and started with the size of memory;
//   - LOADCORE's is loaded where SYSMEM answers, and started with the address of a record
//     at 0x00101900 that has the list. Whoever that is loads the rest.
//
// A name neither the image nor Tabula's ROM has a file for is left out of the list: most of
// what Tabula's core does isn't a module yet, and an image has to bring those.

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

#include "../irx.h"

#define CONSOLE (*(volatile u8*)0xBF802023) // The emulator's form's port
#define I_CTRL (*(volatile u32*)0xBF801078)

enum {
    MEMORY = 0x00200000,
    FIRST = 0x800,  // Where the first module's record goes: its code is 0x30 after
    RECORD = 0x00101900,
    LIST = 0x00101920,
    IMAGE = 0x00101D00,
    ROM = 0xBFC00000,
};

u32 enter(u32 function, u32 first, u32 second);

static const char* const names[] = {
    "SYSMEM",  "LOADCORE", "EXCEPMAN", "INTRMANP",  "INTRMANI", "SSBUSC",    "DMACMAN", "TIMEMANP",
    "TIMEMANI", "SYSCLIB", "HEAPLIB",  "EECONF",    "THREADMAN", "VBLANK",   "IOMAN",   "MODLOAD",
    "ROMDRV",  "STDIO",    "SIFMAN",   "IGREETING", "SIFCMD",   "REBOOT",    "LOADFILE", "CDVDMAN",
    "CDVDFSV", "SIFINIT",  "FILEIO",   "SECRMAN",   "EESYNC",
};
enum { NAMES = sizeof names / sizeof names[0] };

static void say(const char* text) {
    while (*text) {
        CONSOLE = (u8)*text++;
    }
}

static void stop(const char* why) {
    say("tabula: the starter stops: ");
    say(why);
    say("\n");
    for (;;) {
    }
}

static int named(const u8* entry, const char* name) {
    u32 i = 0;
    while (i < 10 && name[i] && entry[i] == (u8)name[i]) {
        ++i;
    }
    return !name[i] && (i == 10 || !entry[i]);
}

// A file by name in a directory of the ROM's kind, whose files lie from `base`: where it is
// and the version the directory gives it, 0 if none. 0 if it isn't there.
static const u8* file_in(const u8* directory, const u8* base, const char* name, u32* version) {
    const u8* about = 0;
    u32 offset = 0;
    for (const u8* entry = directory; entry[0]; entry += 16) {
        if (named(entry, "EXTINFO")) {
            about = base + offset;
        }
        offset += (word(entry + 12) + 15) & ~15u;
    }
    offset = 0;
    u32 about_at = 0;
    for (const u8* entry = directory; entry[0]; entry += 16) {
        const u32 about_size = (u32)entry[10] | (u32)entry[11] << 8;
        if (named(entry, name)) {
            *version = 0;
            for (u32 at = 0; about && at + 4 <= about_size;) { // Kind 2 is a version
                const u8* said = about + about_at + at;
                if (said[3] == 2) {
                    *version = (u32)said[0] | (u32)said[1] << 8;
                }
                at += 4 + said[2];
            }
            return base + offset;
        }
        offset += (word(entry + 12) + 15) & ~15u;
        about_at += about_size;
    }
    return 0;
}

// Loads a module's file with its record at `at` and its code 0x30 after, and answers where
// it starts. The record is what Sony's start was watched to give: the name's address, the
// version, the start, `$gp`, where the code is, and the sizes of code, data and what's cleared.
static u32 load(const u8* file, u32 at) {
    const struct Elf* elf = (const struct Elf*)file;
    const struct Program* programs = (const struct Program*)(file + elf->programs_at);
    if (word(file) != 0x464C457F || elf->type != MODULE || elf->programs < 2 ||
        programs[0].type != ABOUT || programs[1].type != LOADS) {
        stop("a first module's file isn't a module's");
    }
    const struct About* about = (const struct About*)(file + programs[0].at);
    u8* base = (u8*)(at + 0x30);
    u32 needs = about->text_size + about->data_size + about->bss_size;
    if (needs < programs[1].in_memory) {
        needs = programs[1].in_memory;
    }
    for (u32 i = 0; i < programs[1].in_file; ++i) {
        base[i] = file[programs[1].at + i];
    }
    for (u32 i = programs[1].in_file; i < needs; ++i) {
        base[i] = 0;
    }
    u32 unknown = 0;
    if (!relocate(file, elf, base, &unknown)) {
        stop("a first module has a relocation of a kind not written");
    }
    u32* record = (u32*)at;
    const u32* said = about->info == 0xFFFFFFFF ? 0 : (const u32*)(base + about->info);
    record[0] = 0;
    record[1] = said ? said[0] : 0;
    record[2] = said ? said[1] & 0xFFFF : 0;
    record[3] = 0;
    record[4] = (u32)base + about->entry;
    record[5] = (u32)base + about->gp;
    record[6] = (u32)base;
    record[7] = about->text_size;
    record[8] = about->data_size;
    record[9] = about->bss_size;
    record[10] = 0;
    record[11] = 0;
    return record[4];
}

void starter(const u8* from, u32 size) {
    I_CTRL = 0;
    *(volatile u32*)0xBF8010F4 = 0; // No DMA channel asks for an interrupt, as Sony's was watched to leave them
    *(volatile u32*)0xBF801574 = 0;
    // Below where the core read it to, so copied from the bottom up. Sony's record was
    // watched to give a place 0x20 before the image's first byte, and 0x120 more than its size.
    u8* image = (u8*)IMAGE + 0x20;
    for (u32 i = 0; i < 0x20; ++i) {
        ((u8*)IMAGE)[i] = 0;
    }
    for (u32 i = 0; i < size; ++i) {
        image[i] = from[i];
    }
    const u8* rom = 0; // The ROM's directory is found by its first name
    for (const u8* at = (const u8*)ROM; at < (const u8*)ROM + 0x40000 && !rom; at += 16) {
        if (named(at, "RESET")) {
            rom = at;
        }
    }

    u32* list = (u32*)LIST;
    u32 count = 0;
    for (u32 i = 0; i < NAMES; ++i) {
        u32 version = 0, roms_version = 0;
        const u8* file = file_in(image, image, names[i], &version);
        const u8* roms = rom ? file_in(rom, (const u8*)ROM, names[i], &roms_version) : 0;
        if (roms && (!file || version < roms_version)) { // The image's, at a version no lower
            file = roms;
        }
        // LOADCORE is the image's own, or the core would have gone on itself. SYSMEM may be
        // the ROM's file: two of the census's games bring a LOADCORE and no SYSMEM.
        if (i < 2 && (!file || (i == 1 && file == roms))) {
            stop("there's no SYSMEM, or the image has no LOADCORE");
        }
        if (file) {
            list[count++] = (u32)file;
        }
    }
    list[count] = 0;

    const u32 first = load((const u8*)list[0], FIRST);
    const u32 next = enter(first, MEMORY, FIRST);
    if (!next || next & 3 || next >= IMAGE) {
        stop("the first module didn't say where the second goes");
    }
    u32* record = (u32*)RECORD;
    record[0] = MEMORY >> 20;
    record[1] = 3; // The kind of start: a restart with an image
    record[2] = 0;
    record[3] = FIRST + 0x30;
    record[4] = IMAGE;
    record[5] = size + 0x120;
    record[6] = count;
    record[7] = LIST;
    const u32 second = load((const u8*)list[1], next);
    enter(second, RECORD, next);
    stop("the second module came back");
}
