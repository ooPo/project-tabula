// How the core comes up, and comes up again: a list of pieces under the names of Sony's ROM's
// boot list, started in its order, each of the core's own unless the restart named an image
// of modules that has a file of that name at a version no lower (docs/iop/restart.md). The
// libraries that are there are the ones the pieces started so far have added, which is what
// a module finds when it asks.
//
// The names and versions are the interface: they decide which of a game's modules replace
// which piece. The versions are those of the BIOS Tabula stands for, 2.00, which are 1.10's
// too: read from both ROMs' directories, 2026-12-26.

#include "core.h"

// --- The libraries there are: the core's own tables (exports.S) and any a module adds.
// They're kept as Sony's LOADCORE was watched to show its own to a module, by PS2SDK's public
// layout (tests/modules/lists): a table's first word joins it to the one added before it,
// and its second heads the tables of the modules that call it, each joined to the next by
// its own second word. A module can ask for the list, and ps2mcp's does, to put a function
// of its own in another's place.

static struct {
    u32* last;  // The one added last, where a look through them starts
    u32* first;
    u32 others[25]; // What Sony's has after: none of it is kept here
} list;

enum { TABLE = 0x41C00000 };

static int listed(const u32* table) {
    for (const u32* at = list.last; at; at = (const u32*)at[0]) {
        if (at == table) {
            return 1;
        }
    }
    return 0;
}

void add_library(const u32* table) {
    u32* library = (u32*)table;
    library[0] = (u32)list.last;
    library[1] = 0;
    list.last = library;
    if (!list.first) {
        list.first = library;
    }
}

// By its name, eight bytes as two words: the last added of that name.
const u32* library_named(const u32* name) {
    for (const u32* at = list.last; at; at = (const u32*)at[0]) {
        if (at[3] == name[0] && at[4] == name[1]) {
            return at;
        }
    }
    return 0;
}

// A module's table of calls is put on its library's list of them, or taken off every
// library's when the module goes.
void library_called_by(const u32* library, u32* calls) {
    calls[1] = library[1];
    ((u32*)library)[1] = (u32)calls;
}

void forget_callers(const u8* from, const u8* to) {
    for (u32* library = list.last; library; library = (u32*)library[0]) {
        for (u32* at = &library[1]; *at;) {
            u32* calls = (u32*)*at;
            if ((const u8*)calls >= from && (const u8*)calls < to) {
                *at = calls[1];
            } else {
                at = &calls[1];
            }
        }
    }
}

// loadcore's: a module adds a library of its own, a table as the core's are. One that's
// there already is refused.
s32 lib_register_library(const u32* table) {
    const u32 status = interrupts_off();
    const int there = listed(table);
    if (!there) {
        add_library(table);
    }
    interrupts_back(status);
    return there ? -1 : 0;
}

// And takes it away again: the table's first word is put back as a module's build has it.
s32 lib_release_library(u32* table) {
    const u32 status = interrupts_off();
    for (u32** at = &list.last; *at; at = (u32**)&(*at)[0]) {
        if (*at == table) {
            *at = (u32*)table[0];
            if (list.first == table) { // Never so: the first is the core's own
                list.first = 0;
            }
            table[0] = TABLE;
            interrupts_back(status);
            return 0;
        }
    }
    interrupts_back(status);
    return -1;
}

// The list itself, for a module that looks through it.
void* lib_loadcore_data(void) {
    return &list;
}

// loadcore's: whether a library is there, asked by a structure with a version in two bytes
// at 8 and the name at 12 (PS2SDK's public iop_library_t). Sony's was watched to find one
// whose version's first number is the one asked for, whatever the second.
const u32* lib_query_library(const u8* asked) {
    const u32 name[2] = {(u32)asked[12] | (u32)asked[13] << 8 | (u32)asked[14] << 16 | (u32)asked[15] << 24,
                         (u32)asked[16] | (u32)asked[17] << 8 | (u32)asked[18] << 16 | (u32)asked[19] << 24};
    const u32* table = library_named(name);
    return table && ((table[2] >> 8) & 0xFF) == asked[9] ? &table[5] : 0;
}

// --- The image a restart named: a ROM's directory and files (tools/mkrom). It was read to
// the top of what the core lends before the core started again, and a note was left of it.

struct Note {
    u32 magic, at, size;
};
#include "again.h"
#include "handed.h"
#define NOTE ((struct Note*)NOTE_AT) // Above the core and under what it lends (notes.h)
NOTE_FITS(struct Note, NOTE_AT, FOR_A_GAME_AT);
enum { NOTED = 0x474D4954 };

// Whether this start was asked for with the ROM's list for games, rom0:EELOADCNF, which is
// how a game is started: noted in the word after the note, over the restart. BIOS 2.00's
// modules of that list were watched to differ from its first start's in one thing, the
// drive's clock (cdvdfsv.c).
#define FOR_A_GAME (*(volatile u32*)FOR_A_GAME_AT)
enum { A_GAME = 0x454D4147 };
int started_for_a_game;

static int names_games_list(const char* name) {
    static const char list[] = "rom0:EELOADCNF";
    u32 i = 0;
    while (list[i] && name[i] == list[i]) {
        ++i;
    }
    return !list[i] && (!name[i] || name[i] == ' ');
}

// Where what the core lends ends: under the image carried for it, when it was handed an IOP.
static u32 heap_top(void) {
    return HANDED->magic == WAS_HANDED ? HANDED->at : 0x801F0000;
}

static const u8* image;
static u32 image_size;

static u32 word_at(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

// A file of the image's by name: where it is, its size, and the version the image gives it,
// 0 if none. 0 if the image hasn't one.
static const u8* in_image(const char* name, u32* size, u32* version) {
    if (!image) {
        return 0;
    }
    const u8* about = 0;
    u32 offset = 0;
    for (const u8* entry = image; entry + 16 <= image + image_size && entry[0]; entry += 16) {
        if (same_text((const char*)entry, "EXTINFO")) {
            about = image + offset;
        }
        offset += (word_at(entry + 12) + 15) & ~15u;
    }
    offset = 0;
    u32 about_at = 0;
    for (const u8* entry = image; entry + 16 <= image + image_size && entry[0]; entry += 16) {
        const u32 about_size = (u32)entry[10] | (u32)entry[11] << 8;
        char whole[11] = {0};
        copy(whole, entry, 10);
        if (same_text(whole, name)) {
            *size = word_at(entry + 12);
            *version = 0;
            // What's said of a file is entries of four bytes, a value in two, the length of
            // what follows and a kind: kind 2 is a version, in the value
            for (u32 at = 0; about && at + 4 <= about_size;) {
                const u8* said = about + about_at + at;
                if (said[3] == 2) {
                    *version = (u32)said[0] | (u32)said[1] << 8;
                }
                at += 4 + said[2];
            }
            return image + offset;
        }
        offset += (word_at(entry + 12) + 15) & ~15u;
        about_at += about_size;
    }
    return 0;
}

// --- The pieces.

extern const u32 sysmem_exports[], loadcore_exports[], excepman_exports[], intrman_exports[],
    ssbusc_exports[], dmacman_exports[], timrman_exports[], sysclib_exports[], heaplib_exports[],
    thbase_exports[], thevent_exports[], thsemap_exports[], thmsgbx_exports[],
    thfpool_exports[], thvpool_exports[], vblank_exports[], ioman_exports[], modload_exports[],
    stdio_exports[], sifman_exports[], sifcmd_exports[], cdvdman_exports[];

static void start_sysmem(void) {
    set_heap(image ? (u32)image : heap_top());
    add_library(sysmem_exports);
}
static void start_loadcore(void) { add_library(loadcore_exports); }
static void start_excepman(void) { add_library(excepman_exports); }
static void start_intrman(void) { add_library(intrman_exports); }
static void start_ssbusc(void) { add_library(ssbusc_exports); }
static void start_dmacman(void) { add_library(dmacman_exports); }
static void start_timrman(void) { add_library(timrman_exports); }
static void start_sysclib(void) { add_library(sysclib_exports); }
static void start_heaplib(void) { add_library(heaplib_exports); }
static void start_threadman(void) {
    set_threads();
    add_library(thbase_exports);
    add_library(thevent_exports);
    add_library(thsemap_exports);
    add_library(thmsgbx_exports);
    add_library(thfpool_exports);
    add_library(thvpool_exports);
}
static void start_vblank(void) {
    set_vblank();
    add_library(vblank_exports);
}
static void start_ioman(void) { add_library(ioman_exports); }
static void start_modload(void) { add_library(modload_exports); }
static void start_stdio(void) { add_library(stdio_exports); }
static void start_sifman(void) {
    set_sif();
    add_library(sifman_exports);
}
static void start_sifcmd(void) {
    set_commands();
    add_library(sifcmd_exports);
}
static void start_cdvdman(void) {
    set_cdvd();
    add_library(cdvdman_exports);
}

// `first` are started before there are threads or interrupts, and the rest on a thread. A
// piece with `whole` set is one the core can do without, so an image's module can take its
// place; the others can't be left out yet (docs/history/milestone-3.md's step 4).
// SIFINIT's place, just before FILEIO's. Sony's FILEIO was seen to wait in its start for the
// EE's side of remote calls, and a program waits to be told the IOP is up before it starts
// that side: so when an image brings a FILEIO, the EE is told here and not at the list's end.
static void before_fileio(void) {
    u32 size, version;
    if (in_image("FILEIO", &size, &version)) {
        sif_started();
    }
}

// The list's last piece tells the EE the IOP is up. But when REBOOT's own piece left a note
// (again.h), this start is only the first half of a restart asked under a game's own core:
// if the text names an image, the core restarts with it now, before the EE hears anything.
// A text that names only the ROM's own list has had its restart already.
static void last_piece(void) {
    if (AGAIN->magic == ASKED_AGAIN) {
        AGAIN->magic = 0;
        AGAIN->text[sizeof AGAIN->text - 1] = 0;
        const char* name = AGAIN->text;
        while (*name && *name != ' ') {
            ++name;
        }
        while (*name == ' ') {
            ++name;
        }
        if (*name && !(name[0] == 'r' && name[1] == 'o' && name[2] == 'm')) {
            restart_with(AGAIN->text);
        }
        started_for_a_game = names_games_list(name);
    }
    sif_started();
}

static const struct Piece {
    const char* name;
    u16 version;
    u8 first, whole;
    void (*start)(void);
} pieces[] = {
    {"SYSMEM", 0x101, 1, 0, start_sysmem},     {"LOADCORE", 0x101, 1, 0, start_loadcore},
    {"EXCEPMAN", 0x101, 1, 0, start_excepman}, {"INTRMANP", 0x101, 1, 0, 0},
    {"INTRMANI", 0x101, 1, 0, start_intrman},  {"SSBUSC", 0x101, 1, 0, start_ssbusc},
    {"DMACMAN", 0x101, 1, 0, start_dmacman},   {"TIMEMANP", 0x101, 1, 0, 0},
    {"TIMEMANI", 0x101, 1, 0, start_timrman},  {"SYSCLIB", 0x101, 1, 0, start_sysclib},
    {"HEAPLIB", 0x101, 1, 0, start_heaplib},   {"EECONF", 0x101, 1, 0, 0},
    {"THREADMAN", 0x101, 1, 0, start_threadman}, {"VBLANK", 0x101, 1, 0, start_vblank},
    {"IOMAN", 0x102, 1, 0, start_ioman},       {"MODLOAD", 0x101, 1, 0, start_modload},
    {"ROMDRV", 0x103, 1, 0, 0},                {"STDIO", 0x101, 1, 0, start_stdio},
    {"SIFMAN", 0x101, 1, 0, start_sifman},     {"IGREETING", 0, 0, 1, 0},
    {"SIFCMD", 0x101, 0, 1, start_sifcmd},     {"REBOOT", 0x101, 0, 0, start_servers},
    {"LOADFILE", 0x101, 0, 0, set_modules},    {"CDVDMAN", 0x104, 0, 1, start_cdvdman},
    {"CDVDFSV", 0x104, 0, 1, set_cdvdfsv},               {"SIFINIT", 0, 0, 1, before_fileio},
    {"FILEIO", 0x101, 0, 1, set_files},        {"SECRMAN", 0x103, 0, 1, set_secrman},
    {"EESYNC", 0x101, 0, 0, last_piece},
};
enum { PIECES = sizeof pieces / sizeof pieces[0] };

static void start_piece(const struct Piece* piece) {
    u32 size, version;
    const u8* file = in_image(piece->name, &size, &version);
    if (file && version >= piece->version) {
        if (!piece->whole) {
            say("tabula: the restart's image has ");
            say(piece->name);
            say("\n");
            stop("an image's module in place of a piece the core can't leave out yet");
        }
        s32 result;
        const s32 loaded = start_module(file, 0, 0, 0, &result);
        if (loaded < 0) {
            say("tabula: the image's ");
            say(piece->name);
            say(" couldn't be started\n");
        }
        return;
    }
    if (piece->start) {
        piece->start();
    }
}

static void rest(void) {
    for (u32 i = 0; i < PIECES; ++i) {
        if (!pieces[i].first) {
            start_piece(&pieces[i]);
        }
    }
    if (image) { // Its memory is lent with the rest from here on
        image = 0;
        heap_grows_to(heap_top());
    }
    system_flag(0x001, 0x008);
    if (HANDED->magic == WAS_HANDED && HANDED->flag) { // Once: the first start after the hand-over
        const u32 flag = HANDED->flag;
        HANDED->flag = 0;
        lib_sif_set_flags(flag);
    }
    lib_exit_thread();
}

// What kind of start this was, as a module asks (loadcore's QueryBootMode). Sony's was
// watched to have one, the fourth: a word of 0x00040000 after the reset, and 0x00040003
// while a restart with an image went through its list (docs/iop/restart.md).
static u32 boot_mode = 0x00040000;

const u32* lib_boot_mode(s32 mode) {
    return mode == 4 ? &boot_mode : 0;
}

void boot_first(void) {
    if (HANDED->magic == WAS_HANDED) {
        say("tabula: the core was handed this IOP\n");
    }
    if (NOTE->magic == NOTED) {
        boot_mode = 0x00040003;
        image = (const u8*)NOTE->at;
        image_size = NOTE->size;
    }
    NOTE->magic = 0;
    started_for_a_game = FOR_A_GAME == A_GAME;
    FOR_A_GAME = 0;
    for (u32 i = 0; i < PIECES; ++i) {
        if (pieces[i].first) {
            start_piece(&pieces[i]);
        }
    }
}

void boot_rest(void) {
    const struct Asked asked = {0x02000000, 0, (u32)rest, 0x1000, 8};
    const s32 thread = make_thread(&asked, 0);
    if (thread < 0) {
        stop("no thread to start the rest on");
    }
    lib_start_thread(thread, 0);
}

// --- The EE asks for the IOP to start again, with a text: the ROM's program for it and what
// to start with (docs/iop/restart.md). A file of the ROM's there is one of Sony's lists, and
// the core's own list is used; any other file is an image, read to the top of what the core
// lends, over whatever was there, since nothing of now is kept. Called on a thread.
void restart_with(const char* text) {
    while (*text && *text != ' ') {
        ++text;
    }
    while (*text == ' ') {
        ++text;
    }
    char name[80];
    u32 length = 0;
    while (text[length] && text[length] != ' ' && length < sizeof name - 1) {
        name[length] = text[length];
        ++length;
    }
    name[length] = 0;
    NOTE->magic = 0;
    const int roms = name[0] == 'r' && name[1] == 'o' && name[2] == 'm';
    FOR_A_GAME = names_games_list(name) ? A_GAME : 0;
    if (length && !roms) {
        const s32 file = core_open(name, 1);
        const s32 size = file < 0 ? -1 : core_lseek(file, 0, 2);
        if (size <= 0 || (u32)size > 0x00180000) {
            say("tabula: the restart's image can't be read: ");
            say(name);
            say("\n");
            stop("a restart with an image it can't read, as Sony's stops");
        }
        const u32 at = (heap_top() - (u32)size) & ~0xFFFu;
        // Nothing else runs from here on: what's loaded may lie where the image goes
        hold_threads = 1;
        I_MASK = LINE_CDVD;
        core_lseek(file, 0, 0);
        if (core_read(file, (void*)at, size) != size) {
            stop("a restart's image that ended early");
        }
        *NOTE = (struct Note){NOTED, at, (u32)size};
        // An image with its own LOADCORE takes the core's place altogether: the starter
        // starts SYSMEM, the image's or the ROM's file, then it, and it the rest
        // (starter/starter.c)
        image = (const u8*)at;
        image_size = (u32)size;
        u32 file_size, sysmem = 0, loadcore = 0;
        const int own_sysmem = in_image("SYSMEM", &file_size, &sysmem) && sysmem >= pieces[0].version;
        if (in_image("LOADCORE", &file_size, &loadcore) && loadcore >= pieces[1].version) {
            extern const u8 starter_program[], starter_program_end[];
            // The starter goes to 0x00100000 and copies the image to 0x00101D00 from where it
            // was read (starter/starter.c): an image read lower than that would be written
            // over on the way: one of some 950 kilobytes or more.
            if (at < 0x80101D00) {
                stop("a restart's image with its own LOADCORE that's too large for the starter");
            }
            interrupts_off();
            NOTE->magic = 0;
            say(own_sysmem ? "tabula: the image has its own SYSMEM and LOADCORE: the starter starts them\n"
                           : "tabula: the image has its own LOADCORE: the starter starts it over the ROM's SYSMEM\n");
            copy((void*)0x80100000, starter_program, (u32)(starter_program_end - starter_program));
            ((void (*)(u32, u32))0x00100000)(at, (u32)size);
        }
    }
    restart();
}
