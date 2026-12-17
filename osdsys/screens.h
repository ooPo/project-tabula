// What Tabula's first program shows when there's no disc to start (docs/osdsys.md): a first
// screen, the memory cards and their saves, a save deleted, a card formatted, and what
// version this is. Included by osdsys.c, after history.h, whose card calls it uses.
//
// The places are Sony's, as its screens were watched (docs/osdsys-screens.md), and so is
// everything that touches a card: a save is deleted as the later of Sony's programs
// deletes one, its icon.sys renamed first and deleted last, and No is chosen first where
// something would be lost. The look is Tabula's own and plain: letters of its own
// (font.h) on one colour. Nothing of Sony's is drawn, since nothing of Sony's is here.
//
// The picture is kept in memory and sent to the GS whole when it changes, as two images,
// by the GIF's channel. The display's numbers are the ones a program's library sets for a
// television (PS2SDK's public graph tables); they haven't been seen on a screen.
//
// Each screen says its name on the serial port as it's drawn: scripts/screens-test follows
// a walk by it.

#include "font.h"

typedef unsigned short u16;
typedef unsigned long long u64;

#define GS_PMODE (*(volatile u64*)0x12000000)
#define GS_DISPFB1 (*(volatile u64*)0x12000070)
#define GS_DISPLAY1 (*(volatile u64*)0x12000080)
#define GS_DISPFB2 (*(volatile u64*)0x12000090)
#define GS_DISPLAY2 (*(volatile u64*)0x120000A0)
#define GS_BGCOLOR (*(volatile u64*)0x120000E0)
#define GS_CSR (*(volatile u64*)0x12001000)
#define D2_CHCR (*(volatile u32*)0x1000A000)
#define D2_MADR (*(volatile u32*)0x1000A010)
#define D2_QWC (*(volatile u32*)0x1000A020)
#define D_CTRL (*(volatile u32*)0x1000E000)

enum {
    K_SetGsCrt = 0x02,
    PAL = REGION == 'E',
    WIDE = 640, HIGH = PAL ? 512 : 448, HALF = HIGH / 2, // Sent as two images of half the lines
    LINE = WIDE * 2 / 16,                                // A line's 16-bit dots, in the GIF's 16 bytes
    HEAD = 6,                                            // What goes ahead of an image's dots
    FIELD_END = 8,                                       // The GS's status: a field has ended
    DOT = 2,                                             // A letter's dot is two by two of the screen's
    CELL_WIDE = 6 * DOT, CELL_HIGH = 10 * DOT,
    LEFT_EDGE = 40, TOP_EDGE = 24,
    COLUMNS = (WIDE - 2 * LEFT_EDGE) / CELL_WIDE, ROWS = (HIGH - 2 * TOP_EDGE) / CELL_HIGH,

    PAD_SERVICE = 0x7AB10001, // The server of Tabula's own module, OSDPAD (iop/modules/pad.c)
    EITHER_PORT = 2,          // Asked of it in a port's place: the buttons down on either port
    UP = 1 << 4, RIGHT = 1 << 5, DOWN = 1 << 6, LEFT = 1 << 7,
    TRIANGLE = 1 << 12, CIRCLE = 1 << 13, CROSS = 1 << 14,
    CARDS = 1u << 31, // Not a button: a card was put in, taken out or changed
    TICK = 1 << 30,   // Nor this: a quarter second went by, on a screen that shows the clock
    CARD_ASKED_EVERY = 15, // Fields: a slot is asked four times a second, each of the two twice
    REPEATS_AFTER = 30, REPEATS_EVERY = 13, // Fields a direction is held before it repeats, and between

    CARD_THERE = 0x01, CARD_DELETE = 0x0F, CARD_FORMAT = 0x10,
    SET_NAME = 0x10,
    NOTHING_THERE = -11,
    IS_FOLDER = 0x20,
    MOST_SAVES = 32, MOST_FILES = 32, LISTED = 64, TITLE = 68,
    PIECE = 0x10000, // A file is copied so much at a time
    TITLE_AT = 0xC0, TITLE_BREAK_AT = 6,
};

#define COLOUR(red, green, blue) ((u16)((red) >> 3 | ((green) >> 3) << 5 | ((blue) >> 3) << 10))
#define BACK COLOUR(16, 24, 48)
#define PLAIN COLOUR(200, 200, 200)
#define FAINT COLOUR(110, 120, 140)
#define HEADING COLOUR(255, 224, 96)
#define CHOSEN COLOUR(96, 208, 255)

static u64 pictures[2][(HEAD + LINE * 256) * 2] __attribute__((aligned(64)));
static u32 pad_asked[16] __attribute__((aligned(64)));
static u32 card_about[48] __attribute__((aligned(64)));
static u8 entries[MOST_FILES * LISTED] __attribute__((aligned(64)));
static u8 icon_read[1024] __attribute__((aligned(64)));
static u8 piece[PIECE] __attribute__((aligned(64)));
static u32 pad_server, pad_buffer;
static u32 held, held_for, fields, ticking;
static char rom_version[15]; // The ROM's ROMVER without its end, filled in by osdsys.c

struct Save {
    char folder[33];
    char title[TITLE + 2];
    u8 changed[8];
    u32 mode;
    int has_icon;
};
static struct Save saves[MOST_SAVES];
static u32 save_count;
static struct {
    int there, formatted;
    u32 free;
} cards[2];

// --- The picture.

static void display_start(void) {
    const u64 frame = (u64)(WIDE / 64) << 9 | 2 << 15; // From the GS's memory's start, 16-bit dots
    const u64 place = (PAL ? 652 : 632) | (u64)(PAL ? 72 : 50) << 12 | (u64)3 << 23 |
                      (u64)(WIDE * 4 - 1) << 32 | (u64)(HIGH - 1) << 44;
    sys(K_SetGsCrt, 1, PAL ? 3 : 2, 0, 0); // Interlaced, the region's television, by fields
    GS_DISPFB1 = GS_DISPFB2 = frame;
    GS_DISPLAY1 = GS_DISPLAY2 = place;
    GS_BGCOLOR = 0;
    GS_PMODE = 0xFF27; // Both read circuits on the one picture, so their blend is it
    D_CTRL |= 1;
}

static void clear(void) {
    for (u32 half = 0; half < 2; ++half) {
        u16* dots = (u16*)(pictures[half] + HEAD * 2);
        for (u32 i = 0; i < WIDE * HALF; ++i) {
            dots[i] = BACK;
        }
    }
}

static void put(u32 column, u32 row, const char* text, u16 colour) {
    for (; *text && column < COLUMNS && row < ROWS; ++text, ++column) {
        const u32 code = (u8)*text;
        const u8* letter = font[code >= ' ' && code <= '~' ? code - ' ' : '?' - ' '];
        for (u32 y = 0; y < 8 * DOT; ++y) {
            const u32 line = TOP_EDGE + row * CELL_HIGH + y;
            u16* dots = (u16*)(pictures[line / HALF] + HEAD * 2) + (line % HALF) * WIDE + LEFT_EDGE +
                        column * CELL_WIDE;
            for (u32 x = 0; x < 5 * DOT; ++x) {
                if (letter[y / DOT] >> (4 - x / DOT) & 1) {
                    dots[x] = colour;
                }
            }
        }
    }
}

static u32 length_of(const char* text) {
    u32 length = 0;
    while (text[length]) {
        ++length;
    }
    return length;
}

static void put_middle(u32 row, const char* text, u16 colour) {
    const u32 length = length_of(text);
    put(length < COLUMNS ? (COLUMNS - length) / 2 : 0, row, text, colour);
}

// The picture as it is, to the GS: each half is a small packet that says where in the GS's
// memory an image goes, and the image.
static void show(void) {
    for (u32 half = 0; half < 2; ++half) {
        u64* packet = pictures[half];
        packet[0] = 4 | (u64)1 << 60, packet[1] = 0xE;                    // Four registers follow
        packet[2] = (u64)(WIDE / 64) << 48 | (u64)2 << 56, packet[3] = 0x50; // To the picture, 16-bit
        packet[4] = (u64)(half * HALF) << 48, packet[5] = 0x51;           // From this line down
        packet[6] = WIDE | (u64)HALF << 32, packet[7] = 0x52;             // So wide and so high
        packet[8] = 0, packet[9] = 0x53;                                  // From here to the GS
        packet[10] = (LINE * HALF) | 1 << 15 | (u64)2 << 58, packet[11] = 0; // An image, and the end
    }
    sys(K_FlushCache, 0, 0, 0, 0);
    for (u32 half = 0; half < 2; ++half) {
        D2_MADR = (u32)pictures[half];
        D2_QWC = HEAD + LINE * HALF;
        D2_CHCR = 0x101;
        while (D2_CHCR & 0x100) {
        }
    }
}

// A screen's frame: its heading, and at the foot what the buttons do.
static void frame(const char* heading, const char* foot) {
    clear();
    put(0, 0, heading, HEADING);
    put(0, ROWS - 1, foot, FAINT);
}

// --- Text put together.

static char* add(char* to, const char* text) {
    while (*text) {
        *to++ = *text++;
    }
    *to = 0;
    return to;
}

static char* add_number(char* to, u32 value, u32 least_digits) {
    char digits[10];
    u32 count = 0;
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value || count < least_digits);
    while (count) {
        *to++ = digits[--count];
    }
    *to = 0;
    return to;
}

// --- The controller and the cards.

static u32 word_of(const u8* at) {
    return at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

static s32 card_call(u32 number, u32 port, const char* name, u32 flags, s32 most, void* answer_at) {
    struct CardNamed* sent = AROUND_THE_CACHE(&card_named);
    for (u32 i = 0; i < sizeof card_named; ++i) {
        ((u8*)sent)[i] = 0;
    }
    sent->port = port;
    sent->flags = flags;
    sent->most = most;
    sent->answer_at = (u32)answer_at;
    for (u32 i = 0; name[i] && i < sizeof sent->name - 1; ++i) {
        sent->name[i] = name[i];
    }
    return (s32)call(card_server, card_buffer, number, &card_named, sizeof card_named, 4)[0];
}

// What's in a slot, or a slot's card formatted: the two calls that name only the slot.
static s32 card_slot(u32 number, u32 port) {
    struct CardAsked* sent = AROUND_THE_CACHE(&card_asked);
    for (u32 i = 0; i < sizeof card_asked; ++i) {
        ((u8*)sent)[i] = 0;
    }
    sent->port = port;
    sent->answer_at = (u32)card_about;
    return (s32)call(card_server, card_buffer, number, &card_asked, 0x30, 4)[0];
}

// Asks both slots what's there. Whether anything is other than it was.
static int ask_card(u32 port) {
    const s32 answer = card_slot(CARD_THERE, port);
    const u32* about = AROUND_THE_CACHE(card_about);
    const int there = answer != NOTHING_THERE && about[0] != 0;
    const int formatted = there && about[36] != 0;
    const u32 free = formatted ? about[1] : 0;
    const int changed = there != cards[port].there || formatted != cards[port].formatted || free != cards[port].free;
    cards[port].there = there, cards[port].formatted = formatted, cards[port].free = free;
    return changed;
}

static int ask_cards(void) {
    const int first = ask_card(0);
    return ask_card(1) | first;
}

// Waits for a button to go down, a field at a time, and says which. The cards are asked
// about as it waits, and a change comes back in a button's place.
static u32 wait_button(void) {
    for (;;) {
        GS_CSR = FIELD_END;
        while (!(GS_CSR & FIELD_END)) {
        }
        u32* sent = AROUND_THE_CACHE(pad_asked);
        sent[0] = EITHER_PORT; // Sony's first program takes the second port's controller as the first's
        const s32 answer = (s32)call(pad_server, pad_buffer, 0, pad_asked, 16, 4)[0];
        const u32 down = answer < 0 ? 0 : (u32)answer;
        const u32 pressed = down & ~held;
        held_for = down == held ? held_for + 1 : 0;
        held = down;
        if (pressed) {
            return pressed;
        }
        // A direction held goes on by itself, as in Sony's, where a year held ran on at
        // some four a second
        if ((down & (UP | DOWN | LEFT | RIGHT)) && held_for >= (u32)REPEATS_AFTER &&
            (held_for - (u32)REPEATS_AFTER) % (u32)REPEATS_EVERY == 0) {
            return down & (UP | DOWN | LEFT | RIGHT);
        }
        if (++fields % CARD_ASKED_EVERY == 0) {
            // One slot at a time, turn about: the controller isn't read while a card is
            // asked, which took most of a tenth of a second for a card that's there. Both
            // at once left a gap that a quick press could fall into whole.
            if (ask_card(fields / CARD_ASKED_EVERY & 1)) {
                return CARDS;
            }
            if (ticking) {
                return TICK;
            }
        }
    }
}

// The next bytes of an open file, into memory that starts on a 64th byte. How many, or less
// than 0. Bytes that don't fill a 64 at either end come beside the answer.
static s32 card_read_on(s32 file, u8* memory, s32 size) {
    const s32 got = card_on_file(CARD_READ, file, memory, size);
    const u8* ends = AROUND_THE_CACHE(card_ends);
    u8* around = AROUND_THE_CACHE(memory);
    for (u32 end = 0; end < 2 && got > 0; ++end) {
        const u32 count = word_of(ends + end * 4), at = word_of(ends + 8 + end * 4);
        for (u32 i = 0; i < count && i < 64 && at - (u32)memory + i < (u32)size; ++i) {
            around[at - (u32)memory + i] = ends[0x10 + end * 0x40 + i];
        }
    }
    return got;
}

// A whole small file of a card.
static s32 card_read(u32 port, const char* name, u8* memory, s32 size) {
    const s32 file = card_call(CARD_OPEN, port, name, CARD_READING, 0, 0);
    if (file < 0) {
        return file;
    }
    const s32 got = card_read_on(file, memory, size);
    card_on_file(CARD_CLOSE, file, 0, 0);
    return got;
}

// A save's title out of its icon.sys, in the layout public documentation gives: 68 bytes of
// two-byte letters, and where its second line starts. The letters Tabula's own has are
// taken from their two-byte codes; any other is shown as a question mark.
static void title_of(const u8* icon, char* to) {
    static const struct {
        u16 code;
        char letter;
    } marks[] = {{0x8140, ' '}, {0x8143, ','}, {0x8144, '.'}, {0x8146, ':'}, {0x8147, ';'}, {0x8148, '?'},
                 {0x8149, '!'}, {0x8151, '_'}, {0x815E, '/'}, {0x8166, '\''}, {0x8168, '"'}, {0x8169, '('},
                 {0x816A, ')'}, {0x816D, '['}, {0x816E, ']'}, {0x817B, '+'}, {0x817C, '-'}, {0x8181, '='},
                 {0x8183, '<'}, {0x8184, '>'}, {0x8190, '$'}, {0x8193, '%'}, {0x8194, '#'}, {0x8195, '&'},
                 {0x8196, '*'}, {0x8197, '@'}};
    const u32 second_line = icon[TITLE_BREAK_AT] | (u32)icon[TITLE_BREAK_AT + 1] << 8;
    u32 length = 0;
    for (u32 i = 0; i < TITLE && icon[TITLE_AT + i];) {
        if (i == second_line && length && to[length - 1] != ' ') {
            to[length++] = ' ';
        }
        const u32 first = icon[TITLE_AT + i];
        if (first < 0x80) {
            to[length++] = (char)first;
            i += 1;
            continue;
        }
        const u32 code = first << 8 | icon[TITLE_AT + i + 1];
        char letter = '?';
        if (code >= 0x824F && code <= 0x8258) {
            letter = (char)('0' + (code - 0x824F));
        } else if (code >= 0x8260 && code <= 0x8279) {
            letter = (char)('A' + (code - 0x8260));
        } else if (code >= 0x8281 && code <= 0x829A) {
            letter = (char)('a' + (code - 0x8281));
        }
        for (u32 mark = 0; mark < sizeof marks / sizeof marks[0]; ++mark) {
            if (marks[mark].code == code) {
                letter = marks[mark].letter;
            }
        }
        to[length++] = letter;
        i += 2;
    }
    to[length] = 0;
}

static char* add_path(char* to, const char* folder, const char* file) {
    to = add(to, "/");
    to = add(to, folder);
    if (file) {
        to = add(to, "/");
        to = add(to, file);
    }
    return to;
}

// The saves of a slot's card: each folder of its first folder, with the title its icon.sys
// gives it. A folder without one is shown by its name.
static void read_saves(u32 port) {
    char path[80];
    save_count = 0;
    const s32 listed = card_call(CARD_LIST, port, "/*", 0, MOST_SAVES, entries);
    const u8* around = AROUND_THE_CACHE(entries);
    for (s32 i = 0; i < listed && save_count < MOST_SAVES; ++i) {
        const u8* entry = around + i * LISTED;
        if (!(entry[20] & IS_FOLDER)) {
            continue;
        }
        struct Save* save = &saves[save_count++];
        for (u32 c = 0; c < 32; ++c) {
            save->folder[c] = (char)entry[32 + c];
        }
        save->folder[32] = 0;
        for (u32 c = 0; c < 8; ++c) {
            save->changed[c] = entry[8 + c];
        }
        save->mode = entry[20] | (u32)entry[21] << 8;
    }
    for (u32 i = 0; i < save_count; ++i) { // The list is the same memory a read's ends use
        struct Save* save = &saves[i];
        add_path(path, save->folder, "icon.sys");
        save->has_icon = card_read(port, path, icon_read, 964) >= TITLE_AT + 2;
        if (save->has_icon) {
            title_of(AROUND_THE_CACHE(icon_read), save->title);
        }
        if (!save->has_icon || !save->title[0]) {
            add(save->title, save->folder);
        }
        say("tabula: save ");
        say(save->folder);
        say(": ");
        say(save->title);
        say("\n");
    }
}

// What a save takes of the card, in its clusters of 1 KB: each file's, and those its
// folder's entries take, two to a cluster. The count is Tabula's own: what Sony's shows for
// a save wasn't held against it.
static u32 size_of_save(u32 port, const struct Save* save) {
    char path[80];
    add(add_path(path, save->folder, 0), "/*");
    const s32 listed = card_call(CARD_LIST, port, path, 0, MOST_FILES, entries);
    const u8* around = AROUND_THE_CACHE(entries);
    u32 clusters = listed > 0 ? ((u32)listed + 1) / 2 : 0;
    for (s32 i = 0; i < listed; ++i) {
        const u8* entry = around + i * LISTED;
        if (!(entry[20] & IS_FOLDER)) {
            clusters += (word_of(entry + 16) + 1023) / 1024;
        }
    }
    return clusters;
}

// A save deleted as the later of Sony's programs was watched to delete one: its icon.sys is
// given a name that marks it, every other file is deleted, then that one, then the folder.
// So a delete that's cut short leaves a folder that can be told from a save.
static void delete_save(u32 port, const struct Save* save) {
    static const char marked[] = "___iconsys_tmp_d___";
    static char names[MOST_FILES][33];
    char path[80];
    u8* wanted = AROUND_THE_CACHE(listed);
    for (u32 i = 0; i < sizeof listed; ++i) {
        wanted[i] = 0;
    }
    for (u32 i = 0; marked[i]; ++i) {
        wanted[32 + i] = (u8)marked[i];
    }
    add_path(path, save->folder, "icon.sys");
    card_call(CARD_SET, port, path, SET_NAME, 0, listed);

    add(add_path(path, save->folder, 0), "/*");
    const s32 found = card_call(CARD_LIST, port, path, 0, MOST_FILES, entries);
    const u8* around = AROUND_THE_CACHE(entries);
    for (s32 i = 0; i < found; ++i) {
        for (u32 c = 0; c < 32; ++c) {
            names[i][c] = (char)around[i * LISTED + 32 + c];
        }
        names[i][32] = 0;
    }
    for (s32 i = 0; i < found; ++i) {
        const char* name = names[i];
        int last = 1;
        for (u32 c = 0; c < sizeof marked; ++c) {
            last &= name[c] == marked[c];
        }
        const int folders_own = name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2]));
        if (!last && !folders_own) {
            add_path(path, save->folder, name);
            card_call(CARD_DELETE, port, path, 0, 0, 0);
        }
    }
    add_path(path, save->folder, marked);
    card_call(CARD_DELETE, port, path, 0, 0, 0);
    add_path(path, save->folder, 0);
    card_call(CARD_DELETE, port, path, 0, 0, 0);
    say("tabula: deleted ");
    say(save->folder);
    say("\n");
}

static const char icon_name[] = "icon.sys";

static int names_same(const char* one, const char* other) {
    while (*one && *one == *other) {
        ++one, ++other;
    }
    return *one == *other;
}

// One file of a save, from a card to the other's folder of the same name, under the name `as`.
static int copy_file(u32 from, u32 to, const char* folder, const char* name, const char* as) {
    char path[80];
    add_path(path, folder, name);
    const s32 in = card_call(CARD_OPEN, from, path, CARD_READING, 0, 0);
    if (in < 0) {
        return 0;
    }
    add_path(path, folder, as);
    const s32 out = card_call(CARD_OPEN, to, path, CARD_MAKING | CARD_WRITING, 0, 0);
    int good = out >= 0;
    while (good) {
        const s32 got = card_read_on(in, piece, sizeof piece);
        good = got >= 0 && (got == 0 || card_on_file(CARD_WRITE, out, piece, got) == got);
        if (got < (s32)sizeof piece) {
            break;
        }
    }
    card_on_file(CARD_CLOSE, in, 0, 0);
    if (out >= 0) {
        card_on_file(CARD_CLOSE, out, 0, 0);
    }
    return good;
}

// A save copied to the other card as Sony's was watched to copy one: the folder is made,
// each file is copied, icon.sys under a name that marks it, which is then given its own;
// and last the folder is given the mode the save's has. So a copy that's cut short leaves a
// folder that can be told from a save. The times are the copy's own, as Sony's are.
static int copy_save(u32 from, u32 to, const struct Save* save) {
    static const char marked[] = "___iconsys_tmp_c___";
    static char names[MOST_FILES][33];
    char path[80];
    add(add_path(path, save->folder, 0), "/*");
    const s32 found = card_call(CARD_LIST, from, path, 0, MOST_FILES, entries);
    const u8* around = AROUND_THE_CACHE(entries);
    for (s32 i = 0; i < found; ++i) {
        for (u32 c = 0; c < 32; ++c) {
            names[i][c] = (around[i * LISTED + 20] & IS_FOLDER) ? 0 : (char)around[i * LISTED + 32 + c];
        }
        names[i][32] = 0;
    }
    add_path(path, save->folder, 0);
    card_call(CARD_OPEN, to, path, CARD_FOLDER, 0, 0);
    int good = found > 0, has_icon = 0;
    for (s32 i = 0; i < found && good; ++i) {
        if (names_same(names[i], icon_name)) {
            has_icon = 1;
        } else if (names[i][0]) {
            good = copy_file(from, to, save->folder, names[i], names[i]);
        }
    }
    if (good && has_icon) {
        good = copy_file(from, to, save->folder, icon_name, marked);
        u8* wanted = AROUND_THE_CACHE(listed);
        for (u32 i = 0; i < sizeof listed; ++i) {
            wanted[i] = 0;
        }
        for (u32 i = 0; icon_name[i]; ++i) {
            wanted[32 + i] = (u8)icon_name[i];
        }
        add_path(path, save->folder, marked);
        card_call(CARD_SET, to, path, SET_NAME, 0, listed);
    }
    if (good) {
        u8* wanted = AROUND_THE_CACHE(listed);
        for (u32 i = 0; i < sizeof listed; ++i) {
            wanted[i] = 0;
        }
        wanted[20] = (u8)save->mode;
        wanted[21] = (u8)(save->mode >> 8);
        add_path(path, save->folder, 0);
        card_call(CARD_SET, to, path, SET_MODE, 0, listed);
    }
    say(good ? "tabula: copied " : "tabula: couldn't copy ");
    say(save->folder);
    say("\n");
    return good;
}

// Whether a slot's card has a folder of that name in its first folder.
static int card_has(u32 port, const char* folder) {
    char path[80];
    add_path(path, folder, 0);
    return card_call(CARD_LIST, port, path, 0, 1, entries) > 0;
}

// --- The screens.

// A question answered Yes or No, with the one chosen first that Sony's has first: No where
// something would be lost. Circle is No.
static int sure(u32 row, const char* question, int yes) {
    for (;;) {
        put_middle(row, question, PLAIN);
        put(COLUMNS / 2 - 6, row + 2, "Yes", yes ? CHOSEN : FAINT);
        put(COLUMNS / 2 + 3, row + 2, "No", yes ? FAINT : CHOSEN);
        show();
        const u32 button = wait_button();
        if (button & (LEFT | RIGHT)) {
            yes = !yes;
        } else if (button & CROSS) {
            return yes;
        } else if (button & (CIRCLE | CARDS)) {
            return 0;
        }
    }
}

// A line said, until a button.
static void told(u32 row, const char* text) {
    put_middle(row, text, PLAIN);
    show();
    while (!(wait_button() & (CROSS | CIRCLE | CARDS))) {
    }
}

// Copy, chosen for a save: to the other slot's card, which is all there is to choose. Yes is
// first at "Are you sure?", as in Sony's, since nothing is lost; with the save there already
// it's asked again, and No is first.
static void copy_screen(u32 port, const struct Save* save, u32 size) {
    char line[80];
    const u32 other = port ^ 1;
    say("tabula: screen copy\n");
    frame("Browser", "Cross: enter   Circle: back");
    put(2, 3, save->title, PLAIN);
    ask_cards();
    if (!cards[other].there) {
        say("tabula: copy: no other card\n");
        told(12, "There's no other Memory Card to copy to.");
        return;
    }
    if (!cards[other].formatted) {
        say("tabula: copy: the other card is unformatted\n");
        told(12, "The other Memory Card is unformatted.");
        return;
    }
    char* at = add_number(add(line, "Copy to Memory Card "), other + 1, 1);
    add(add_number(add(at, "   "), cards[other].free, 1), " KB free");
    put(2, 6, line, PLAIN);
    if (!sure(9, "Are you sure?", 1)) {
        return;
    }
    const int there = card_has(other, save->folder);
    if (there && !sure(13, "Overwrite the data there?", 0)) {
        return;
    }
    // The save that's there gives its room up to the one that takes its place: asked
    // before it's deleted, so that one too large for the card doesn't cost the one there
    if (cards[other].free + (there ? size_of_save(other, save) : 0) < size) {
        say("tabula: copy: no room\n");
        told(15, "Not enough free space.");
        return;
    }
    if (there) {
        delete_save(other, save);
    }
    const int good = copy_save(port, other, save);
    ask_cards();
    frame("Browser", "Circle: back");
    put(2, 3, save->title, PLAIN);
    told(12, good ? "Copy completed." : "Copy failed.");
}

static void save_screen(u32 port, const struct Save* save) {
    char line[80];
    const u32 size = size_of_save(port, save);
    u32 chosen = 0;
    say("tabula: screen save\n");
    for (;;) {
        frame("Browser", "Cross: enter   Circle: back");
        put(2, 3, save->title, PLAIN);
        put(2, 4, save->folder, FAINT);
        char* at = add_number(line, save->changed[6] | (u32)save->changed[7] << 8, 4);
        at = add_number(add(at, "/"), save->changed[5], 2);
        at = add_number(add(at, "/"), save->changed[4], 2);
        at = add_number(add(at, " "), save->changed[3], 2);
        at = add_number(add(at, ":"), save->changed[2], 2);
        at = add_number(add(at, ":"), save->changed[1], 2);
        put(2, 6, line, PLAIN);
        add(add_number(line, size, 1), " KB");
        put(2, 7, line, PLAIN);
        put(4, 10, "Copy", chosen == 0 ? CHOSEN : FAINT);
        put(4, 11, "Delete", chosen == 1 ? CHOSEN : FAINT);
        show();
        const u32 button = wait_button();
        if (button & (UP | DOWN)) {
            chosen ^= 1;
        } else if (button & (CIRCLE | CARDS)) {
            return;
        } else if ((button & CROSS) && chosen == 0) {
            copy_screen(port, save, size);
        } else if ((button & CROSS) && sure(14, "Are you sure?", 0)) {
            delete_save(port, save);
            frame("Browser", "Circle: back");
            told(14, "Delete completed.");
            return;
        }
    }
}

static void card_screen(u32 port) {
    char line[80];
    u32 chosen = 0;
    for (;;) {
        read_saves(port);
        say("tabula: screen card\n");
        if (chosen >= save_count) {
            chosen = save_count ? save_count - 1 : 0;
        }
        for (;;) {
            frame("Browser", save_count ? "Cross: enter   Circle: back" : "Circle: back");
            char* at = add_number(add(line, "Memory Card "), port + 1, 1);
            add(add_number(add(at, "   "), cards[port].free, 1), " KB free");
            put(2, 2, line, PLAIN);
            if (!save_count) {
                put_middle(8, "No data", PLAIN);
            }
            // The list goes by a window of as many as fit, kept around the one chosen
            const u32 fit = ROWS - 7, first = chosen >= fit ? chosen - fit + 1 : 0;
            for (u32 i = first; i < save_count && i < first + fit; ++i) {
                put(4, 4 + i - first, saves[i].title, i == chosen ? CHOSEN : FAINT);
            }
            show();
            const u32 button = wait_button();
            if ((button & UP) && chosen > 0) {
                --chosen;
            } else if ((button & DOWN) && chosen + 1 < save_count) {
                ++chosen;
            } else if (button & CARDS) {
                if (!cards[port].there || !cards[port].formatted) {
                    return;
                }
                break; // The same card with something changed: read again
            } else if (button & CIRCLE) {
                return;
            } else if ((button & CROSS) && save_count) {
                save_screen(port, &saves[chosen]);
                ask_cards();
                if (!cards[port].there || !cards[port].formatted) {
                    return;
                }
                break;
            }
        }
    }
}

static void format_screen(u32 port) {
    char line[80];
    say("tabula: screen format\n");
    frame("Browser", "Cross: enter   Circle: back");
    add_number(add(line, "Memory Card "), port + 1, 1);
    put(2, 2, line, PLAIN);
    if (!sure(8, "Unformatted. Format now?", 0)) {
        return;
    }
    const s32 answer = card_slot(CARD_FORMAT, port);
    ask_cards();
    say(answer == 0 ? "tabula: formatted a card\n" : "tabula: a card wasn't formatted\n");
    frame("Browser", "Circle: back");
    told(12, answer == 0 ? "Formatting completed." : "Formatting failed.");
}

static void browser_screen(void) {
    char line[80];
    u32 chosen = 0;
    ask_cards();
    say("tabula: screen browser\n");
    for (;;) {
        frame("Browser", "Cross: enter   Circle: back");
        for (u32 port = 0; port < 2; ++port) {
            char* at = add_number(add(line, "Memory Card "), port + 1, 1);
            if (!cards[port].there) {
                add(at, "   none");
            } else if (!cards[port].formatted) {
                add(at, "   Unformatted");
            } else {
                add(add_number(add(at, "   "), cards[port].free, 1), " KB free");
            }
            put(4, 4 + port, line, port == chosen ? CHOSEN : FAINT);
        }
        if (!cards[0].there && !cards[1].there) {
            put_middle(9, "No data", PLAIN);
        }
        show();
        const u32 button = wait_button();
        if (button & (UP | DOWN)) {
            chosen ^= 1;
        } else if (button & CIRCLE) {
            return;
        } else if ((button & CROSS) && cards[chosen].there) {
            if (cards[chosen].formatted) {
                card_screen(chosen);
            } else {
                format_screen(chosen);
            }
            ask_cards();
            say("tabula: screen browser\n");
        }
    }
}

// The settings Sony's list has, but for the clock: where each is in the drive's bytes
// (settings.h), and its choices in the order of their numbers.
static const struct Setting {
    const char* name;
    u32 byte, shift, mask, first; // `first` is the number of the first choice
    u32 count;
    const char* choices[7];
} the_settings[] = {
    {"Screen Size", 0, 1, 3, 0, 3, {"4:3", "Full", "16:9"}},
    {"Digital Out (Optical)", 0, 0, 1, 0, 2, {"On", "Off"}},
    {"Component Video Out", 0, 3, 1, 0, 2, {"RGB", "Y Cb/Pb Cr/Pr"}},
    {"Language", 1, 0, 0x1F, 1, 7, {"English", "French", "Spanish", "German", "Italian", "Dutch", "Portuguese"}},
};
enum { SETTINGS = sizeof the_settings / sizeof the_settings[0] };

// Which of a setting's choices the drive's bytes have. A number that's none of them is the first.
static u32 choice_of(const struct Setting* setting) {
    const u32 number = OWN_SETTINGS[setting->byte] >> setting->shift & setting->mask;
    return number >= setting->first && number - setting->first < setting->count ? number - setting->first : 0;
}

// One setting: its choices side by side, chosen by left and right, which go round, and
// kept by cross, which writes them to the drive at once.
static void setting_screen(const struct Setting* setting) {
    u32 chosen = choice_of(setting);
    say("tabula: screen setting ");
    say(setting->name);
    say("\n");
    for (;;) {
        frame("System Configuration", "Cross: enter   Circle: back");
        put(2, 3, setting->name, PLAIN);
        for (u32 i = 0, column = 4; i < setting->count; ++i) {
            // More than fit on a line are shown one at a time
            if (setting->count <= 3 || i == chosen) {
                put(column, 6, setting->choices[i], i == chosen ? CHOSEN : FAINT);
                column += length_of(setting->choices[i]) + 3;
            }
        }
        show();
        const u32 button = wait_button();
        if (button & LEFT) {
            chosen = (chosen + setting->count - 1) % setting->count;
        } else if (button & RIGHT) {
            chosen = (chosen + 1) % setting->count;
        } else if (button & CIRCLE) {
            return;
        } else if (button & CROSS) {
            u8* byte = &OWN_SETTINGS[setting->byte];
            *byte = (u8)((*byte & ~(setting->mask << setting->shift)) | (chosen + setting->first) << setting->shift);
            write_console_settings();
            say("tabula: setting ");
            say(setting->name);
            say(": ");
            say(setting->choices[chosen]);
            say("\n");
            return;
        }
    }
}

// The clock. The drive keeps it in Japan's time, and Sony's first program was watched to
// show it by four of the settings (settings.h): moved to the time zone, an hour on for
// daylight saving, and written as the two formats say (docs/osdsys-screens.md). Tabula
// shows it the same way, so that the two say the same time on one console. The years are
// the drive's two digits: 2000 to 2099.
struct When {
    s32 year; // From 2000: the drive's are 0 to 99, and a time zone shows one before or after
    u32 month, day, hour, minute, second;
};
enum {
    CLOCK_READ = 1, CLOCK_WRITE = 2,
    JAPAN_AHEAD = 9 * 60, // Minutes ahead of Greenwich
    LAST_MINUTE = 36525 * 24 * 60 - 1,
    MONTH_MARK = 0x80, // Sony's set the month's top bit in what it sent, whatever it's for
};

static u32 days_of(s32 year) {
    return year % 4 == 0 && year != 100 ? 366 : 365; // 2100 has no leap day
}

static u32 days_in(s32 year, u32 month) {
    static const u8 days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && days_of(year) == 366 ? 29 : days[month - 1];
}

// A time as minutes from the start of 2000, and back: from 1999 to 2100, which is as far as
// a time zone takes the drive's hundred years.
static s32 minutes_of(const struct When* when) {
    s32 days = (s32)when->day - 1 - 365;
    for (s32 year = -1; year < when->year; ++year) {
        days += (s32)days_of(year);
    }
    for (u32 month = 1; month < when->month; ++month) {
        days += (s32)days_in(when->year, month);
    }
    return (days * 24 + (s32)when->hour) * 60 + (s32)when->minute;
}

static void when_of(s32 minutes, struct When* when) {
    u32 left = (u32)(minutes + 365 * 24 * 60);
    when->minute = left % 60, when->hour = left / 60 % 24;
    left /= 24 * 60;
    for (when->year = -1; left >= days_of(when->year); ++when->year) {
        left -= days_of(when->year);
    }
    for (when->month = 1; left >= days_in(when->year, when->month); ++when->month) {
        left -= days_in(when->year, when->month);
    }
    when->day = left + 1;
}

// The settings' time zone: minutes ahead of Greenwich, in eleven bits with a sign.
static s32 zone_of(void) {
    const s32 zone = (OWN_SETTINGS[2] & 7) << 8 | OWN_SETTINGS[3];
    return zone & 0x400 ? zone - 0x800 : zone;
}

// How many minutes the time shown is ahead of the drive's.
static s32 shown_ahead(void) {
    return zone_of() - JAPAN_AHEAD + (OWN_SETTINGS[2] & 8 ? 60 : 0);
}

static u32 digits_of(u8 byte) {
    return (byte >> 4) * 10u + (byte & 15u);
}

static u8 as_digits(u32 value) {
    return (u8)(value / 10 << 4 | value % 10);
}

// The time to show, from the drive's.
static void read_clock(struct When* when) {
    const u8* clock = (const u8*)call(settings_server, settings_buffer, CLOCK_READ, settings_sent, 0, 16) + 4;
    const struct When drive = {(s32)(digits_of(clock[7]) % 100), digits_of(clock[6] & 0x7F), digits_of(clock[5]),
                               digits_of(clock[3]), digits_of(clock[2]), digits_of(clock[1])};
    if (drive.month < 1 || drive.month > 12 || drive.day < 1 || drive.day > days_in(drive.year, drive.month) ||
        drive.hour > 23 || drive.minute > 59) {
        when_of(0, when); // A clock that was never set, or has lost its battery
        when->second = 0;
        return;
    }
    when_of(minutes_of(&drive) + shown_ahead(), when);
    when->second = drive.second;
}

// The drive's clock set from a time as it's shown, in the seven bytes Sony's was watched to send.
static void write_clock(const struct When* when) {
    struct When drive;
    const s32 minutes = minutes_of(when) - shown_ahead();
    when_of(minutes < 0 ? 0 : minutes > LAST_MINUTE ? LAST_MINUTE : minutes, &drive);
    u8* sent = AROUND_THE_CACHE(settings_sent);
    sent[0] = 0, sent[1] = as_digits(when->second), sent[2] = as_digits(drive.minute), sent[3] = as_digits(drive.hour);
    sent[4] = 0, sent[5] = as_digits(drive.day), sent[6] = as_digits(drive.month) | MONTH_MARK;
    sent[7] = as_digits((u32)drive.year);
    call(settings_server, settings_buffer, CLOCK_WRITE, settings_sent, 8, 16);
}

// A time written as the settings' two formats say.
static void add_when(char* at, const struct When* when) {
    const u32 date_format = OWN_SETTINGS[2] >> 5 & 3, twelve = OWN_SETTINGS[2] >> 4 & 1;
    if (date_format == 1) {
        at = add_number(add(add_number(at, when->month, 2), "/"), when->day, 2);
        at = add_number(add(at, "/"), (u32)(2000 + when->year), 4);
    } else if (date_format == 2) {
        at = add_number(add(add_number(at, when->day, 2), "/"), when->month, 2);
        at = add_number(add(at, "/"), (u32)(2000 + when->year), 4);
    } else {
        at = add_number(add(add_number(at, (u32)(2000 + when->year), 4), "/"), when->month, 2);
        at = add_number(add(at, "/"), when->day, 2);
    }
    at = add(at, " ");
    at = twelve ? add_number(at, when->hour % 12 ? when->hour % 12 : 12, 1) : add_number(at, when->hour, 2);
    at = add_number(add(at, ":"), when->minute, 2);
    at = add_number(add(at, ":"), when->second, 2);
    add(at, !twelve ? "" : when->hour < 12 ? " AM" : " PM");
}

// Clock Adjustment, as Sony's was watched: the time as it was on the way in, with its
// seconds at zero, in six fields: the date's three in the order the date's format has
// them, then the hour, the minute and the second. Left and right go from one to the next,
// and round; up and down change the one, which goes round by itself and carries nothing to
// its neighbour. A day past its month's last becomes the last. The drive keeps a hundred
// years from 2000, in Japan's time: a time before them becomes their first moment, one
// after them their last, and the year goes round between the two years those are shown
// in. On the 12 hour clock the hour is shown so, with AM or PM after, and still goes
// through all 24. Cross sets the drive's clock and circle leaves it as it was.
static void clock_screen(void) {
    enum { YEAR, MONTH, DAY, HOUR, MINUTE, SECOND };
    static const u8 orders[3][3] = {{YEAR, MONTH, DAY}, {MONTH, DAY, YEAR}, {DAY, MONTH, YEAR}};
    const u32 date_format = OWN_SETTINGS[2] >> 5 & 3, twelve = OWN_SETTINGS[2] >> 4 & 1;
    const u8* order = orders[date_format < 3 ? date_format : 0];
    struct When when, first, last;
    u32 chosen = 0;
    when_of(shown_ahead(), &first);
    when_of(LAST_MINUTE + shown_ahead(), &last);
    first.second = 0, last.second = 59;
    read_clock(&when);
    when.second = 0;
    say("tabula: screen clock\n");
    for (;;) {
        char line[80];
        frame("System Configuration", "Cross: set   Circle: back");
        put(2, 3, "Clock Adjustment", PLAIN);
        u32 column = 4;
        for (u32 i = 0; i < 6; ++i) {
            const u32 which = i < 3 ? order[i] : i;
            const u32 value = which == YEAR ? (u32)(2000 + when.year) : which == MONTH ? when.month : which == DAY ? when.day :
                              which == HOUR ? (twelve ? (when.hour % 12 ? when.hour % 12 : 12) : when.hour) :
                              which == MINUTE ? when.minute : when.second;
            const u32 digits = which == YEAR ? 4 : 2;
            add_number(line, value, which == HOUR && twelve ? 1 : digits);
            // An hour of one digit stands to the right of its place
            put(column + digits - length_of(line), 6, line, i == chosen ? CHOSEN : PLAIN);
            column += digits;
            put(column, 6, i < 2 ? "/" : i == 2 ? " " : i < 5 ? ":" : !twelve ? "" : when.hour < 12 ? " AM" : " PM", FAINT);
            column += 1;
        }
        put(4, 9, "Left, right: move   Up, down: change", FAINT);
        show();
        const u32 button = wait_button();
        const u32 which = chosen < 3 ? order[chosen] : chosen;
        if (button & LEFT) {
            chosen = (chosen + 5) % 6;
        } else if (button & RIGHT) {
            chosen = (chosen + 1) % 6;
        } else if (button & (UP | DOWN)) {
            if (which == YEAR) {
                const u32 years = (u32)(last.year - first.year) + 1;
                when.year = first.year + (s32)(((u32)(when.year - first.year) + (button & UP ? 1 : years - 1)) % years);
            } else {
                u32* const field = which == MONTH ? &when.month : which == DAY ? &when.day : which == HOUR ? &when.hour :
                                   which == MINUTE ? &when.minute : &when.second;
                const u32 from = which == MONTH || which == DAY, count = which == MONTH ? 12 : which == DAY ?
                                 days_in(when.year, when.month) : which == HOUR ? 24 : 60;
                *field = from + (*field - from + (button & UP ? 1 : count - 1)) % count;
            }
        } else if (button & CIRCLE) {
            return;
        } else if (button & CROSS) {
            write_clock(&when);
            char* at = add_number(add(add_number(line, (u32)(2000 + when.year), 4), "/"), when.month, 2);
            at = add_number(add(add_number(add(at, "/"), when.day, 2), " "), when.hour, 2);
            add_number(add(add_number(add(at, ":"), when.minute, 2), ":"), when.second, 2);
            say("tabula: clock set ");
            say(line);
            say("\n");
            return;
        }
        if (when.day > days_in(when.year, when.month)) {
            when.day = days_in(when.year, when.month);
        }
        const s32 drive = minutes_of(&when) - shown_ahead();
        if (drive < 0) {
            when = first;
        } else if (drive > LAST_MINUTE) {
            when = last;
        }
    }
}

// The clock's options, which Sony's has behind triangle on Clock Adjustment: three that are
// a choice of two or three, kept in the bits Sony's was watched to keep them in
// (settings.h), and the time zone. The choices' words are Tabula's.
static const struct Setting clock_options[] = {
    {"Time Format", 2, 4, 1, 0, 2, {"24 hour clock", "12 hour clock"}},
    {"Date Format", 2, 5, 3, 0, 3, {"YYYY/MM/DD", "MM/DD/YYYY", "DD/MM/YYYY"}},
    {"Daylight Savings Time", 2, 3, 1, 0, 2, {"Standard Time", "Summer Time"}},
};
enum {
    ZONE_OPTION = 2, // Where the time zone is in the list, as in Sony's: before daylight saving
    CLOCK_OPTIONS = 4,
    ZONE_FIRST = -12 * 60, ZONE_LAST = 14 * 60, // The zones there are, in minutes from Greenwich
};

static void add_zone(char* at, s32 zone) {
    const u32 size = (u32)(zone < 0 ? -zone : zone);
    at = add_number(add(at, zone < 0 ? "GMT -" : "GMT +"), size / 60, 1);
    add_number(add(at, ":"), size % 60, 2);
}

// The time zone. Sony's is a list of places, each with its minutes from Greenwich, and it
// keeps the minutes and the place's number in the list. The list is Sony's, so Tabula's is
// the minutes alone: left and right by a quarter hour, up and down by an hour. The place's
// number is left as it was: Sony's takes the time from the minutes and only the name from
// the number, so the time's the same under both and the name Sony's shows may be another
// place's (docs/osdsys.md).
static void zone_screen(void) {
    s32 zone = zone_of();
    char line[80];
    say("tabula: screen setting Time Zone\n");
    for (;;) {
        frame("System Configuration", "Cross: enter   Circle: back");
        put(2, 3, "Time Zone", PLAIN);
        add_zone(line, zone);
        put(4, 6, line, CHOSEN);
        put(4, 9, "Left, right: 15 minutes   Up, down: 1 hour", FAINT);
        show();
        const u32 button = wait_button();
        zone += button & RIGHT ? 15 : button & LEFT ? -15 : button & UP ? 60 : button & DOWN ? -60 : 0;
        zone = zone < ZONE_FIRST ? ZONE_FIRST : zone > ZONE_LAST ? ZONE_LAST : zone;
        if (button & CIRCLE) {
            return;
        } else if (button & CROSS) {
            OWN_SETTINGS[2] = (u8)((OWN_SETTINGS[2] & ~7) | ((u32)zone >> 8 & 7));
            OWN_SETTINGS[3] = (u8)zone;
            write_console_settings();
            say("tabula: setting Time Zone: ");
            say(line);
            say("\n");
            return;
        }
    }
}

static void options_screen(void) {
    u32 chosen = 0, said = 0;
    for (;;) {
        if (!said) {
            said = 1;
            say("tabula: screen options\n");
        }
        frame("System Configuration", "Cross: enter   Circle: back");
        put(2, 3, "Clock Adjustment: options", PLAIN);
        for (u32 i = 0; i < CLOCK_OPTIONS; ++i) {
            char line[80];
            const struct Setting* option = &clock_options[i < ZONE_OPTION ? i : i - 1];
            if (i == ZONE_OPTION) {
                add_zone(line, zone_of());
            }
            put(4, 5 + i, i == ZONE_OPTION ? "Time Zone" : option->name, i == chosen ? CHOSEN : FAINT);
            put(30, 5 + i, i == ZONE_OPTION ? line : option->choices[choice_of(option)], i == chosen ? PLAIN : FAINT);
        }
        show();
        const u32 button = wait_button();
        if (button & UP) {
            chosen = (chosen + CLOCK_OPTIONS - 1) % CLOCK_OPTIONS;
        } else if (button & DOWN) {
            chosen = (chosen + 1) % CLOCK_OPTIONS;
        } else if (button & CIRCLE) {
            return;
        } else if (button & CROSS) {
            if (chosen == ZONE_OPTION) {
                zone_screen();
            } else {
                setting_screen(&clock_options[chosen < ZONE_OPTION ? chosen : chosen - 1]);
            }
            said = 0;
        }
    }
}

// The list: the clock first, as in Sony's, and then each setting with what it's set to.
static void settings_screen(void) {
    u32 chosen = 0, said = 0;
    for (;;) {
        struct When now;
        char line[80];
        read_clock(&now);
        add_when(line, &now);
        if (!said) {
            said = 1;
            say("tabula: screen settings\n");
            say("tabula: clock ");
            say(line);
            say("\n");
        }
        frame("System Configuration", chosen == 0 ? "Cross: enter  Circle: back  Triangle: options"
                                                   : "Cross: enter   Circle: back");
        put(4, 4, "Clock Adjustment", chosen == 0 ? CHOSEN : FAINT);
        put(6, 5, line, chosen == 0 ? PLAIN : FAINT);
        for (u32 i = 0; i < SETTINGS; ++i) {
            const struct Setting* setting = &the_settings[i];
            put(4, 7 + i, setting->name, i + 1 == chosen ? CHOSEN : FAINT);
            put(30, 7 + i, setting->choices[choice_of(setting)], i + 1 == chosen ? PLAIN : FAINT);
        }
        show();
        ticking = 1;
        const u32 button = wait_button();
        ticking = 0;
        if (button & UP) {
            chosen = (chosen + SETTINGS) % (SETTINGS + 1);
        } else if (button & DOWN) {
            chosen = (chosen + 1) % (SETTINGS + 1);
        } else if (button & CIRCLE) {
            return;
        } else if ((button & TRIANGLE) && chosen == 0) {
            options_screen();
            said = 0;
        } else if (button & CROSS) {
            if (chosen == 0) {
                clock_screen();
            } else {
                setting_screen(&the_settings[chosen - 1]);
            }
            said = 0;
        }
    }
}

// What this is, in Tabula's own words: Sony's screen names its console and three programs
// of its own, none of which is here. The version is read out of the ROM's ROMVER
// (docs/romver.md): four digits that are the Sony BIOS whose behaviour Tabula gives, the
// region's letter, the kind's, and the date of the source it was built from.
static void version_screen(void) {
    char line[80];
    const char* v = rom_version;
    say("tabula: screen version ");
    say(v);
    say("\n");
    frame("Version Information", "Circle: back");
    put(2, 3, "Tabula", PLAIN);
    put(2, 4, "An open BIOS for the PlayStation 2", FAINT);
    if (v[0]) {
        put(2, 7, "ROM", FAINT);
        put(14, 7, v, PLAIN);
        put(2, 8, "Region", FAINT);
        put(14, 8, v[4] == 'E' ? "Europe" : v[4] == 'J' ? "Japan" : v[4] == 'A' ? "The Americas" : "Unknown", PLAIN);
        char* at = line;
        *at++ = v[6], *at++ = v[7], *at++ = v[8], *at++ = v[9], *at++ = '/';
        *at++ = v[10], *at++ = v[11], *at++ = '/', *at++ = v[12], *at++ = v[13], *at = 0;
        put(2, 9, "Source of", FAINT);
        put(14, 9, line, PLAIN);
        at = add(line, "Sony's ");
        if (v[0] != '0') {
            *at++ = v[0];
        }
        *at++ = v[1], *at++ = '.', *at++ = v[2], *at++ = v[3], *at = 0;
        put(2, 10, "Behaves as", FAINT);
        put(14, 10, line, PLAIN);
    }
    show();
    while (!(wait_button() & CIRCLE)) {
    }
}

// The first screen and everything under it. It comes back only if the modules it needs
// aren't in the image.
static void show_screens(void) {
    if (load_module("rom0:XSIO2MAN") < 0 || load_module("rom0:XMCMAN") < 0 || load_module("rom0:OSDPAD") < 0) {
        return;
    }
    card_server = bind(CARD_SERVICE, &card_buffer);
    pad_server = bind(PAD_SERVICE, &pad_buffer);
    if (!card_server || !pad_server) {
        return;
    }
    call(card_server, card_buffer, CARD_START, &card_asked, 0x30, 4);
    display_start();
    u32 chosen = 0;
    say("tabula: screen first\n");
    for (;;) {
        frame("Tabula", "Cross: enter   Triangle: version");
        put(4, 5, "Browser", chosen == 0 ? CHOSEN : FAINT);
        put(4, 6, "System Configuration", chosen == 1 ? CHOSEN : FAINT);
        show();
        const u32 button = wait_button();
        if (button & (UP | DOWN)) {
            chosen ^= 1;
        } else if (button & TRIANGLE) {
            version_screen();
            say("tabula: screen first\n");
        } else if ((button & CROSS) && chosen == 0) {
            browser_screen();
            say("tabula: screen first\n");
        } else if ((button & CROSS) && chosen == 1) {
            settings_screen();
            say("tabula: screen first\n");
        }
    }
}
