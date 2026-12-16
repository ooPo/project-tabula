// The play history on the memory card in slot 1, as Sony's first program was watched to
// keep it (docs/osdsys.md): a file of 21 entries of 22 bytes, the games started, with how
// many times and the day of the last. Included by osdsys.c, after link.h.
//
// It's written through Tabula's own card module, asked for as the ROM's XMCMAN (docs/iop/card.md), which
// is for an emulator's card. So this is built only into an image that has that module
// (the Makefile's HISTORY), and even there does nothing when the IOP was running before
// this kernel was: an IOP that isn't Tabula's would load a card module that isn't.
//
// The rules are the ones watched. Two things are Tabula's own: the number that chooses an
// empty entry, which Sony's draws somehow, and the day, which is read from the time the
// card module stamps a new file with, since that's the drive's clock.

enum {
    LOAD_SERVICE = 0x80000006, CARD_SERVICE = 0x80000400,
    // The newer protocol's numbers (docs/iop/card.md), which is the one Sony's OSDSYS was seen to use
    CARD_START = 0xFE, CARD_OPEN = 0x02, CARD_CLOSE = 0x03, CARD_READ = 0x05, CARD_WRITE = 0x06,
    CARD_LIST = 0x0D, CARD_SET = 0x0E,
    SET_MODE = 4, FOLDER_MODE = 0xA027, // The mode Sony's leaves on the folder
    CARD_READING = 1, CARD_WRITING = 2, CARD_MAKING = 0x200, CARD_FOLDER = 0x40,
    NOT_FOUND = -4,
    ENTRIES = 21, ENTRY = 22, NAMED = 16, HISTORY_BYTES = ENTRIES * ENTRY,
    AT_COUNT = 16, AT_BITS = 17, AT_BIT = 18, AT_DAY = 20,
    MOST = 127, TURN = 63, // A count stops at the first; at the second the two bytes after it change
    ICON_BYTES = 964,
};

// The folder's second letter goes by the ROM's region (docs/romver.md), as it was watched
// to under three of Sony's: A for the Americas, E for Europe, and I for Japan. Any other
// region gets A's, unwatched.
#define REGION_LETTER (REGION == 'E' ? 'E' : REGION == 'J' ? 'I' : 'A')
static const char history_folder[] = {'/', 'B', REGION_LETTER, 'D', 'A', 'T', 'A', '-', 'S', 'Y', 'S', 'T', 'E', 'M', 0};
static const char history_file[] = {'/', 'B', REGION_LETTER, 'D', 'A', 'T', 'A', '-', 'S', 'Y', 'S', 'T', 'E', 'M', '/',
                                    'h', 'i', 's', 't', 'o', 'r', 'y', 0};
static const char history_icon[] = {'/', 'B', REGION_LETTER, 'D', 'A', 'T', 'A', '-', 'S', 'Y', 'S', 'T', 'E', 'M', '/',
                                    'i', 'c', 'o', 'n', '.', 's', 'y', 's', 0};

struct CardNamed { // What a call with a name sends
    u32 port, slot, flags;
    s32 most;
    u32 answer_at;
    char name[1024];
    u32 pad[3];
};
struct CardAsked { // What a call on an open file sends
    s32 file;
    u32 port, slot;
    s32 size, offset, origin;
    u32 memory, answer_at;
    u8 first[16];
};
struct Load {
    u32 size, address;
    char name[252], arguments[252];
};

static struct CardNamed card_named __attribute__((aligned(64)));
static struct CardAsked card_asked __attribute__((aligned(64)));
static struct Load load __attribute__((aligned(64)));
static u8 history[HISTORY_BYTES + 50] __attribute__((aligned(64)));
static u8 card_ends[192] __attribute__((aligned(64)));
static u8 listed[64] __attribute__((aligned(64)));
static u8 icon[ICON_BYTES + 60] __attribute__((aligned(64)));
static u32 card_server, card_buffer;

static s32 load_module(const char* name) {
    struct Load* sent = AROUND_THE_CACHE(&load);
    u32 buffer;
    const u32 server = bind(LOAD_SERVICE, &buffer);
    if (!server) {
        return -1;
    }
    for (u32 i = 0; i < sizeof load; ++i) {
        ((u8*)sent)[i] = 0;
    }
    for (u32 i = 0; name[i]; ++i) {
        sent->name[i] = name[i];
    }
    return (s32)call(server, buffer, 0, &load, sizeof load, 8)[0];
}

static s32 card_by_name(u32 number, const char* name, u32 flags, void* answer_at) {
    struct CardNamed* sent = AROUND_THE_CACHE(&card_named);
    for (u32 i = 0; i < sizeof card_named; ++i) {
        ((u8*)sent)[i] = 0;
    }
    sent->flags = flags;
    sent->most = 1;
    sent->answer_at = (u32)answer_at;
    for (u32 i = 0; name[i]; ++i) {
        sent->name[i] = name[i];
    }
    return (s32)call(card_server, card_buffer, number, &card_named, sizeof card_named, 4)[0];
}

// A read or a write of `size` bytes at `memory`, which starts on a 64th byte.
static s32 card_on_file(u32 number, s32 file, void* memory, s32 size) {
    struct CardAsked* sent = AROUND_THE_CACHE(&card_asked);
    for (u32 i = 0; i < sizeof card_asked; ++i) {
        ((u8*)sent)[i] = 0;
    }
    sent->file = file;
    sent->size = size;
    sent->memory = (u32)memory;
    sent->answer_at = (u32)card_ends;
    return (s32)call(card_server, card_buffer, number, &card_asked, 0x30, 4)[0];
}

// A whole file written anew. 0 or less if it couldn't be.
static s32 card_write_file(const char* name, void* memory, s32 size) {
    const s32 file = card_by_name(CARD_OPEN, name, CARD_MAKING | CARD_WRITING, 0);
    if (file < 0) {
        return file;
    }
    const s32 wrote = card_on_file(CARD_WRITE, file, memory, size);
    card_on_file(CARD_CLOSE, file, 0, 0);
    return wrote;
}

// The folder's entry in the card's browser: its title, in the layout public documentation
// gives a save's icon.sys. Nothing else of it is filled in, and there's no icon.
static void make_icon(u8* to) {
    // "Your System Configuration" in the two-byte letters the title is kept in
    static const char title[] = "Your System Configuration";
    for (u32 i = 0; i < ICON_BYTES; ++i) {
        to[i] = 0;
    }
    to[0] = 'P', to[1] = 'S', to[2] = '2', to[3] = 'D';
    to[6] = 2 * 5; // The title's second line starts after "Your "
    for (u32 i = 0; title[i]; ++i) {
        const char c = title[i];
        u32 code = 0x8140; // A space
        if (c >= 'A' && c <= 'Z') {
            code = 0x8260 + (u32)(c - 'A');
        } else if (c >= 'a' && c <= 'z') {
            code = 0x8281 + (u32)(c - 'a');
        }
        to[0xC0 + i * 2] = (u8)(code >> 8);
        to[0xC0 + i * 2 + 1] = (u8)code;
    }
}

static int same_name(const u8* entry, const char* name) {
    for (u32 i = 0; i < NAMED; ++i) {
        if (entry[i] != (u8)name[i]) {
            return 0;
        }
        if (!name[i]) {
            break;
        }
    }
    return 1;
}

static u32 day_of(const u8* entry) {
    return entry[AT_DAY] | (u32)entry[AT_DAY + 1] << 8;
}

// The file as it should be after `name` is started on `day`, by the rules watched.
static void history_started(u8* file, const char* name, u32 day, u32 number) {
    u8* found = 0;
    u32 empty = 0;
    for (u32 i = 0; i < ENTRIES; ++i) {
        u8* entry = file + i * ENTRY;
        if (!entry[0]) {
            ++empty;
        } else if (same_name(entry, name)) {
            found = entry;
        }
    }
    if (found) {
        // Its count goes up, to no more than the most. At the turn a bit is added to the
        // byte after it and the bit's number kept in the next, and with no bit left to add
        // the count stays. Which bit Sony's adds isn't known: one of those clear, here.
        if (found[AT_COUNT] == TURN) {
            u32 clear = 0;
            for (u32 bit = 0; bit < 7; ++bit) {
                clear += !(found[AT_BITS] >> bit & 1);
            }
            found[AT_BIT] = 7;
            for (u32 bit = 0, nth = clear ? number % clear : 0; bit < 7 && clear; ++bit) {
                if (!(found[AT_BITS] >> bit & 1) && nth-- == 0) {
                    found[AT_BITS] |= (u8)(1 << bit);
                    found[AT_BIT] = (u8)bit;
                    ++found[AT_COUNT];
                    break;
                }
            }
        } else {
            found[AT_COUNT] = found[AT_COUNT] >= MOST ? MOST : (u8)(found[AT_COUNT] + 1);
        }
    } else {
        if (empty) { // Of the empty entries, the one at the number's remainder by how many
            u32 nth = number % empty;
            for (u32 i = 0; i < ENTRIES; ++i) {
                if (!file[i * ENTRY] && nth-- == 0) {
                    found = file + i * ENTRY;
                    break;
                }
            }
        } else { // The one started least; of those the oldest; of those the first
            found = file;
            for (u32 i = 1; i < ENTRIES; ++i) {
                u8* entry = file + i * ENTRY;
                if (entry[AT_COUNT] < found[AT_COUNT] ||
                    (entry[AT_COUNT] == found[AT_COUNT] && day_of(entry) < day_of(found))) {
                    found = entry;
                }
            }
        }
        for (u32 i = 0; i < ENTRY; ++i) {
            found[i] = 0;
        }
        for (u32 i = 0; i < NAMED - 1 && name[i]; ++i) {
            found[i] = (u8)name[i];
        }
        found[AT_COUNT] = 1;
        found[AT_BITS] = 1;
    }
    found[AT_DAY] = (u8)day;
    found[AT_DAY + 1] = (u8)(day >> 8);
}

// A disc's program is about to be started: `path` is what its SYSTEM.CNF names, as
// cdrom0:\SCUS_973.28;1, and the name kept is what's between the last \ or : and the ;.
static void keep_history(const char* path) {
    char name[NAMED];
    const char* from = path;
    for (const char* at = path; *at; ++at) {
        if (*at == '\\' || *at == ':') {
            from = at + 1;
        }
    }
    u32 length = 0;
    while (from[length] && from[length] != ';' && length < NAMED - 1) {
        name[length] = from[length];
        ++length;
    }
    name[length] = 0;

    if (load_module("rom0:XSIO2MAN") < 0 || load_module("rom0:XMCMAN") < 0) {
        return; // An image without the card module
    }
    card_server = bind(CARD_SERVICE, &card_buffer);
    if (!card_server) {
        return;
    }
    call(card_server, card_buffer, CARD_START, &card_asked, 0x30, 4);

    u8* file = AROUND_THE_CACHE(history);
    for (u32 i = 0; i < sizeof history; ++i) {
        file[i] = 0;
    }
    s32 opened = card_by_name(CARD_OPEN, history_file, CARD_READING, 0);
    if (opened >= 0) {
        const s32 got = card_on_file(CARD_READ, opened, history, HISTORY_BYTES);
        // What didn't fill a last sixty-four comes beside the answer
        const u8* ends = AROUND_THE_CACHE(card_ends);
        const u32 last = ends[4], last_at = ends[12] | (u32)ends[13] << 8 | (u32)ends[14] << 16 | (u32)ends[15] << 24;
        for (u32 i = 0; i < last && i < 64 && got > 0; ++i) {
            file[last_at - (u32)history + i] = ends[0x50 + i];
        }
        card_on_file(CARD_CLOSE, opened, 0, 0);
    } else if (opened != NOT_FOUND) {
        return; // No card, or one that isn't formatted
    } else {
        card_by_name(CARD_OPEN, history_folder, CARD_FOLDER, 0); // There already, or made
        u8* wanted = AROUND_THE_CACHE(listed);
        for (u32 i = 0; i < sizeof listed; ++i) {
            wanted[i] = 0;
        }
        wanted[20] = (u8)FOLDER_MODE;
        wanted[21] = (u8)(FOLDER_MODE >> 8);
        card_by_name(CARD_SET, history_folder, SET_MODE, listed);
        const s32 has_icon = card_by_name(CARD_OPEN, history_icon, CARD_READING, 0);
        if (has_icon >= 0) {
            card_on_file(CARD_CLOSE, has_icon, 0, 0);
        } else {
            make_icon(AROUND_THE_CACHE(icon));
            card_write_file(history_icon, icon, ICON_BYTES);
        }
    }

    // The file is made anew, and the time it's stamped with is the day
    opened = card_by_name(CARD_OPEN, history_file, CARD_MAKING | CARD_WRITING, 0);
    if (opened < 0) {
        return;
    }
    u32 day = 0;
    if (card_by_name(CARD_LIST, history_file, 0, listed) == 1) {
        const u8* made = AROUND_THE_CACHE(listed);
        const u32 year = made[6] | (u32)made[7] << 8;
        day = (year - 2000) << 9 | (u32)made[5] << 5 | made[4];
    }
    u32 count;
    __asm__ volatile("mfc0 %0, $9" : "=r"(count));
    history_started(file, name, day, count >> 4);
    card_on_file(CARD_WRITE, opened, history, HISTORY_BYTES);
    card_on_file(CARD_CLOSE, opened, 0, 0);
}
