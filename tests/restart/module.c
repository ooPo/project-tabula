// What a module finds when the IOP is restarted with an image that has it in place of one of
// the ROM's (docs/iop/restart.md): what it's started with, on which thread, how much memory
// is free, and which libraries are there already, asked by name as a module may ask. The
// same module goes in under several names, and is told nothing of which it is: what it
// finds there says.

#include <intrman.h>
#include <irx.h>
#include <loadcore.h>
#include <stdio.h>
#include <sysclib.h>
#include <sysmem.h>
#include <thbase.h>
#include <thevent.h>

IRX_ID("Tabula_restart_watch", 1, 1);

static const char* const names[] = {
    "sysmem",  "loadcore", "excepman", "intrman", "ssbusc",  "dmacman", "timrman", "sysclib",
    "heaplib", "thbase",   "thevent",  "thsemap", "thmsgbx", "thfpool", "thvpool", "vblank",
    "ioman",   "modload",  "stdio",    "sifman",  "sifcmd",
    "cdvdman", "secrman",
};

// On the emulator's port for the IOP's console, which needs nothing of the IOP's to be there
static void mark(const char* text) {
    while (*text) {
        *(volatile unsigned char*)0xBF802023 = (unsigned char)*text++;
    }
}

int _start(int argc, char* argv[]) {
    mark("watch: a module of the image's is started\n");
    printf("watch: arguments %d\n", argc);
    for (int i = 0; i < argc; ++i) {
        printf("watch: argument-%d %s\n", i, argv[i]);
    }
    printf("watch: on-a-thread %d in-interrupt %d\n", GetThreadId() > 0, QueryIntrContext());
    u32 bits = 0;
    const int polled = PollEventFlag(GetSystemStatusFlag(), 0xFFFFFFFF, WEF_OR, &bits);
    printf("watch: the system's flag polled %d with %x\n", polled, (unsigned)bits);
    printf("watch: boot-modes");
    for (int mode = 0; mode <= 7; ++mode) { // What kind of start this was, as a module asks
        const unsigned* found = (const unsigned*)QueryBootMode(mode);
        if (found) {
            printf(" %d:%08x", mode, found[0]);
            for (unsigned i = 1; i <= ((found[0] >> 24) & 0xFF) && i <= 2; ++i) {
                printf(",%08x", found[i]);
            }
        }
    }
    printf("\n");
    printf("watch: memory %u free-over-a-megabyte %d\n", (unsigned)QueryMemSize(),
           QueryTotalFreeMemSize() > 0x100000);
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; ++i) {
        iop_library_t asked;
        memset(&asked, 0, sizeof asked);
        strncpy(asked.name, names[i], 8);
        asked.version = 0x0101;
        printf("watch: finds %s %s\n", names[i], QueryLibraryEntryTable(&asked) ? "yes" : "no");
    }
    // Whether the version asked for matters: the C library's, asked at five
    static const unsigned short versions[] = {0x0001, 0x0100, 0x0101, 0x0102, 0x0201};
    for (unsigned i = 0; i < sizeof versions / sizeof versions[0]; ++i) {
        iop_library_t asked;
        memset(&asked, 0, sizeof asked);
        strncpy(asked.name, "sysclib", 8);
        asked.version = versions[i];
        printf("watch: finds sysclib asked-at %04x %s\n", versions[i],
               QueryLibraryEntryTable(&asked) ? "yes" : "no");
    }
    return MODULE_NO_RESIDENT_END;
}
