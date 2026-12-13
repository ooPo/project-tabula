// The memory cards: Tabula's own module, built into the core, for the image that stands
// alone. docs/iop/card.md has the design and what was watched of Sony's modules answering
// PS2SDK's libmc. This is its first stage: it says what's in a slot. It reads a card and
// never writes one of its pages.
//
// **It sends none of MagicGate's commands** (0xF0, 0xF3, 0xF7), and has no cryptography. An
// emulator's card answers without them. A console's card doesn't, and on a console this
// module isn't the one in use: Sony's own are (docs/design.md).
//
// What it sends a card is what Project Emotion's card suite sends one, which a console's
// card answered: asking whether it's there, setting its terminator, and reading pages. The
// layout of a card's first page and of its table of clusters is from public documentation
// of the card's file system, each field checked in a card formatted in the emulator.

#include "core.h"

enum {
    CARD_SERVICE = 0x80000400,
    CALL_START = 0x70,
    CALL_WHATS_THERE = 0x78,
    CALL_ANSWERED_0 = 0x0A, // Watched of Sony's: this one is answered 0, and the others -5

    NOTHING_THERE = -11,
    NEW_CARD = -1,
    NOT_FORMATTED = -2,
    NOT_WRITTEN = -5,
    TYPE_PS2 = 2,

    // What a console's card driver was measured to set the cards' ports to
    SETTING_1 = 0xFFC00505,
    SETTING_2 = 0x000201F4,
    FIRST_PORT = 2, // The cards' two ports of SIO2's four

    ASK = 0x11,
    SET_ADDRESS = 0x23,
    SET_TERMINATOR = 0x27,
    READ = 0x43,
    READ_END = 0x81,
    ACKNOWLEDGE = 0x2B,
    TERMINATOR = 0x5A, // What a console's driver was measured to leave it as

    PAGE = 512,
    PIECE = 128, // A page is read in four
    FREE = 0x7FFFFFFF,

    // The first page's fields
    AT_PAGE_SIZE = 0x28,
    AT_CLUSTER_PAGES = 0x2A,
    AT_TABLES = 0x50, // The clusters that list the table's clusters
    AT_LIMIT = 0x170, // One past the last entry that counts as room
};
static const char format[] = "Sony PS2 Memory Card Format ";

static struct Transfer transfer;
static u8 out[160], in[160];
static u8 page[PAGE], listing[2 * PAGE], cluster[2 * PAGE];
static struct Slot {
    s32 known; // A card was there when last asked, and this is what it was
    s32 result, free;
} slots[2];

// One command to a card and its reply, `length` bytes each way. Returns whether the card
// acknowledged at `ack`.
static int command(u32 slot, u32 length, u32 ack, u8 number, const u8* arguments, u32 count) {
    for (u32 i = 0; i < length; ++i) {
        out[i] = 0;
    }
    out[0] = 0x81;
    out[1] = number;
    for (u32 i = 0; i < count; ++i) {
        out[2 + i] = arguments[i];
    }
    for (u32 i = 0; i < sizeof transfer / 4; ++i) {
        ((u32*)&transfer)[i] = 0;
    }
    for (u32 port = 0; port < 4; ++port) {
        transfer.setting_1[port] = SETTING_1;
        transfer.setting_2[port] = SETTING_2;
    }
    transfer.commands[0] = (FIRST_PORT + slot) | 0x40 | length << 8 | length << 18;
    transfer.out_size = transfer.in_size = length;
    transfer.out = out;
    transfer.in = in;
    lib_sio2_take();
    lib_sio2_transfer(&transfer);
    return in[ack] == ACKNOWLEDGE;
}

// A page of the card, checked against the sum each piece comes with.
static int read_page(u32 slot, u32 number, u8* to) {
    const u8 address[5] = {(u8)number, (u8)(number >> 8), (u8)(number >> 16), (u8)(number >> 24),
                           (u8)(number ^ number >> 8 ^ number >> 16 ^ number >> 24)};
    if (!command(slot, 9, 7, SET_ADDRESS, address, sizeof address)) {
        return 0;
    }
    for (u32 piece = 0; piece < PAGE / PIECE; ++piece) {
        const u8 size[1] = {PIECE};
        if (!command(slot, PIECE + 6, 3, READ, size, sizeof size)) {
            return 0;
        }
        u8 sum = 0;
        for (u32 i = 0; i < PIECE; ++i) {
            to[piece * PIECE + i] = in[4 + i];
            sum ^= in[4 + i];
        }
        if (sum != in[4 + PIECE]) {
            return 0;
        }
    }
    return command(slot, 4, 2, READ_END, 0, 0);
}

static u32 word_at(const u8* from) {
    return from[0] | (u32)from[1] << 8 | (u32)from[2] << 16 | (u32)from[3] << 24;
}

static int read_cluster(u32 slot, u32 number, u32 pages, u8* to) {
    for (u32 i = 0; i < pages; ++i) {
        if (!read_page(slot, number * pages + i, to + i * PAGE)) {
            return 0;
        }
    }
    return 1;
}

// How much is free: the entries of the table of clusters, under the limit the first page
// gives, that say free. The first page lists the clusters that list the table's clusters.
static s32 count_free(u32 slot) {
    const u32 pages = page[AT_CLUSTER_PAGES] | (u32)page[AT_CLUSTER_PAGES + 1] << 8;
    const u32 page_size = page[AT_PAGE_SIZE] | (u32)page[AT_PAGE_SIZE + 1] << 8;
    if (page_size != PAGE || pages == 0 || pages > sizeof cluster / PAGE) {
        return -1;
    }
    const u32 entries = pages * PAGE / 4; // To a cluster
    const u32 limit = word_at(page + AT_LIMIT);
    u32 listed = ~0u, held = ~0u;
    s32 free = 0;
    for (u32 entry = 0; entry < limit; ++entry) {
        const u32 table = entry / entries;
        if (table / entries >= 32) {
            return -1;
        }
        if (table / entries != listed) {
            listed = table / entries;
            if (!read_cluster(slot, word_at(page + AT_TABLES + listed * 4), pages, listing)) {
                return -1;
            }
            held = ~0u;
        }
        if (table != held) {
            held = table;
            if (!read_cluster(slot, word_at(listing + table % entries * 4), pages, cluster)) {
                return -1;
            }
        }
        free += word_at(cluster + entry % entries * 4) == FREE;
    }
    return free;
}

// What's in a slot: the result a program's library is given, the kind of card and how many
// clusters are free. A card is read through once, when it's first seen.
static s32 whats_there(u32 slot, u32* type, u32* free) {
    *type = *free = 0;
    if (slot > 1) {
        return NOTHING_THERE;
    }
    struct Slot* known = &slots[slot];
    if (!command(slot, 4, 2, ASK, 0, 0)) {
        known->known = 0;
        return NOTHING_THERE;
    }
    *type = TYPE_PS2;
    if (known->known) {
        *free = (u32)known->free;
        return known->result;
    }
    const u8 terminator[1] = {TERMINATOR};
    command(slot, 5, 3, SET_TERMINATOR, terminator, sizeof terminator);
    known->known = 1;
    known->free = 0;
    known->result = NOT_FORMATTED;
    int formatted = read_page(slot, 0, page);
    for (u32 i = 0; formatted && i < sizeof format - 1; ++i) {
        formatted = page[i] == (u8)format[i];
    }
    const s32 counted = formatted ? count_free(slot) : -1;
    if (counted < 0) {
        return NOT_FORMATTED; // And so it's answered each time
    }
    known->free = counted;
    known->result = 0; // From the second time on
    *free = (u32)counted;
    return NEW_CARD;
}

struct Question {
    s32 file;
    u32 port, slot;
    u32 wants[3];
    u32 pad;
    u32 answer_at; // In the program's memory: the kind, and what's free
};
static u32 card_buffer[0x30 / 4];
static s32 card_answer[4];
static u32 about[16] __attribute__((aligned(16)));

static void* card_service(u32 number, void* buffer, u32 size) {
    const struct Question* question = buffer;
    (void)size;
    card_answer[0] = NOT_WRITTEN;
    card_answer[1] = card_answer[2] = card_answer[3] = 0;
    if (number == CALL_START || number == CALL_ANSWERED_0) {
        card_answer[0] = 0;
    } else if (number == CALL_WHATS_THERE) {
        for (u32 i = 0; i < 16; ++i) {
            about[i] = 0;
        }
        card_answer[0] = whats_there(question->port, &about[0], &about[1]);
        send_to_ee(about, question->answer_at, sizeof about);
    }
    return card_answer;
}

static struct Server card_server = {CARD_SERVICE, card_service, card_buffer, {0}};

// What loading the ROM's MCMAN or MCSERV comes to: the server is there, once.
void start_card(void) {
    static int started;
    if (!started) {
        started = 1;
        add_server(&card_server);
    }
}
