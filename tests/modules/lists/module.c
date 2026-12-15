// What Sony's IOP shows a module of LOADCORE's own list of libraries, what it does when a
// module loads and starts another, and what a command sent to the drive by its number
// answers, seen in the emulator: watched, not measured (docs/design.md). They're what
// ps2mcp's module and the network's ask for that no game of the census had
// (docs/history/monitor.md). The list's layout is PS2SDK's public one (loadcore.h): each library's
// table of exports begins with a word that joins it to the one registered before it, and a
// word that heads the tables of the modules that call it.

#include <cdvdman.h>
#include <irx.h>
#include <loadcore.h>
#include <modload.h>
#include <stdio.h>

static int answers(void) {
    return 0x5150;
}

// A library of this module's own, as a module's build makes one.
static struct {
    unsigned int magic, next;
    unsigned short version, flags;
    char name[8];
    void* exports[6];
} table = {0x41C00000, 0, 0x0102, 0, "watched", {0, 0, 0, 0, answers, 0}};

// This module's table for stdio: printf is its one function, so the table's 20 bytes are
// right before printf's own two instructions.
#define OWN_STDIO ((struct irx_import_table*)((char*)printf - 20))

static int same_name(const char* a, const char* b) {
    int i;
    for (i = 0; i < 8; ++i) {
        if (a[i] != b[i]) {
            return 0;
        }
        if (!a[i]) {
            break;
        }
    }
    return 1;
}

static iop_library_t* find(const char* name, int* place) {
    iop_library_t* library;
    int at = 0;
    for (library = GetLoadcoreInternalData()->let_next; library; library = library->prev, ++at) {
        if (same_name(library->name, name)) {
            *place = at;
            return library;
        }
    }
    *place = -1;
    return 0;
}

int _start(int argc, char* argv[]) {
    int place, result, id, i;
    iop_library_t* library;
    static iop_library_t asked = {0, 0, 0x0102, 0, "watched"};

    if (argc > 1) { // Loaded by itself, below
        printf("watch:   the second is started with %d arguments: '%s' '%s'\n", argc, argv[1],
               argc > 2 ? argv[2] : "(none)");
        return argv[1][0] == 's' ? 0 : 1; // To stay, or to leave
    }

    // --- The list of libraries
    printf("watch: the list has loadcore %d, stdio %d and sysclib %d, and none of this name %d\n",
           find("loadcore", &place) != 0, find("stdio", &place) != 0, find("sysclib", &place) != 0,
           find("watched", &place) == 0);
    find("loadcore", &place);
    library = GetLoadcoreInternalData()->let_next;
    for (i = 0; library; library = library->prev) {
        ++i;
    }
    printf("watch: loadcore is the last of the list, the first registered %d\n", place == i - 1);
    library = find("stdio", &place);
    {
        struct irx_import_table* caller;
        int found = 0;
        for (caller = library->caller; caller; caller = caller->next) {
            found |= caller == OWN_STDIO;
        }
        printf("watch: stdio's list of the tables that call it has this module's %d\n", found);
        printf("watch: this module's table for stdio: its first word is as built %d, its version %04x\n",
               OWN_STDIO->magic == 0x41E00000, OWN_STDIO->version);
    }

    result = RegisterLibraryEntries((struct irx_export_table*)&table);
    library = find("watched", &place);
    printf("watch: register-returns %d, and the list has it first %d, as the table itself %d\n", result,
           place == 0, (void*)library == (void*)&table);
    printf("watch: its first word joins it to the one before %d, its callers are none %d, its flags %04x\n",
           table.magic != 0x41C00000 && table.magic != 0, table.next == 0, table.flags);
    printf("watch: query-finds-it %d\n", QueryLibraryEntryTable(&asked) == (void*)table.exports);
    printf("watch: register-it-again %d\n", RegisterLibraryEntries((struct irx_export_table*)&table));
    result = ReleaseLibraryEntries((struct irx_export_table*)&table);
    printf("watch: release-returns %d, the list has it no more %d, query-finds-it %d\n", result,
           find("watched", &place) == 0, QueryLibraryEntryTable(&asked) != 0);
    printf("watch: release-it-again %d\n", ReleaseLibraryEntries((struct irx_export_table*)&table));
    printf("watch: its first word after release is as built %d\n", table.magic == 0x41C00000);
    printf("watch: register-after-release %d\n", RegisterLibraryEntries((struct irx_export_table*)&table));
    ReleaseLibraryEntries((struct irx_export_table*)&table);

    // --- A module loaded and started by this one: itself, told so by an argument
    result = 0x1234;
    id = LoadStartModule("host:module.irx", 6, "leave", &result);
    printf("watch: load-and-start returns a number above 0: %d, and the start's answer %d\n", id > 0, result);
    result = 0x1234;
    i = LoadStartModule("host:module.irx", 9, "stay\0two", &result);
    printf("watch: of one that stays, the next number %d, and the start's answer %d\n", i == id + 1, result);
    result = 0x1234;
    id = LoadStartModule("host:none.irx", 0, 0, &result);
    printf("watch: of a file that isn't there %d, and the answer is left %d\n", id, result == 0x1234);
    id = LoadStartModule("rom0:ROMVER", 0, 0, &result);
    printf("watch: of a file that isn't a module %d\n", id);
    id = LoadStartModule("host:module.irx", 6, "leave", 0);
    printf("watch: with nowhere for the answer, a number above 0: %d\n", id > 0);

    // --- The drive, asked by a command's number
    {
        static unsigned char in[16], out[16];
        for (i = 0; i < 16; ++i) {
            out[i] = 0x80;
        }
        result = sceCdApplySCmd(0x03, in, 1, out);
        printf("watch: the drive's command 3 returns %d and gives %02x %02x %02x %02x, then %02x\n", result,
               out[0], out[1], out[2], out[3], out[4]);
        for (i = 0; i < 16; ++i) {
            out[i] = 0x80;
        }
        in[0] = 0;
        result = sceCdApplySCmd(0x17, in, 1, out);
        printf("watch: the drive's command 0x17 returns %d and its first byte is %02x\n", result, out[0]);
    }
    printf("watch: module finished\n");
    return 1;
}
