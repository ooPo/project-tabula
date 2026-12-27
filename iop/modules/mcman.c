// The memory cards: Tabula's own module, the ROM's MCMAN in the image that stands alone,
// a module file of its own because the core has no room for it. docs/iop/card.md has the design and what was watched of Sony's modules answering
// PS2SDK's libmc. It says what's in a slot, lists a card's folders, and makes, reads, writes
// and deletes its files and folders.
//
// **It sends none of MagicGate's commands** (0xF0, 0xF3, 0xF7), and has no cryptography. An
// emulator's card answers without them. A console's card doesn't, and on a console this
// module isn't the one in use: Sony's own are (docs/design.md). **Its writing has been
// watched in an emulator only, and is for an emulator's card.**
//
// What it sends a card to read it is what Project Emotion's card suite sends one, which a
// console's card answered. The layout of a card's first page, of its table of clusters and
// of a folder's entries is from public documentation of the card's file system, each field
// checked in a card that Sony's modules had written in the emulator.

#define PIECE "MCMAN"
#include "common.c"
#include "cardcalls.h"

// What it asks of the core, or of whoever has these libraries, through its import tables
// (mcman.S). The layouts are the libraries' own, as PS2SDK's public headers give them.
struct Transfer { // sio2man's
    u32 status_1;
    u32 setting_1[4], setting_2[4];
    u32 status_2;
    u32 commands[16];
    u32 status_3;
    u32 out_size, in_size;
    const u8* out;
    u8* in;
    u32 out_block[3], in_block[3];
};
void lib_sio2_take(void);                            // sio2man's 23
s32 lib_sio2_transfer(struct Transfer* transfer);    // sio2man's 25
struct Sent { // sifman's: memory for the EE's
    const void* from;
    u32 to;
    s32 size;
    u32 attributes;
};
u32 lib_sif_send(const struct Sent* pieces, s32 count); // sifman's 7, with interrupts off
s32 lib_sif_sent(u32 number);                           // sifman's 8
s32 lib_fetch(void* about, u32 from, void* to, u32 bytes, s32 mode); // sifcmd's 23
struct Queue {
    u32 kept[6];
};
struct Served {
    u32 kept[18];
};
void lib_set_queue(struct Queue* queue, s32 thread); // sifcmd's 19
void lib_register_server(struct Served* server, u32 id, void* (*function)(s32, void*, s32), void* buffer,
                         void* end_function, void* end_buffer, struct Queue* queue); // sifcmd's 17
void lib_serve_queue(struct Queue* queue);                                           // sifcmd's 22
struct ThreadAsked {
    u32 attribute, option, function, stack_size, priority;
};
s32 lib_create_thread(const struct ThreadAsked* asked);                 // thbase's 4
s32 lib_start_thread(s32 number, u32 argument);                         // thbase's 6
s32 lib_thread_id(void);                                                // thbase's 20
s32 lib_cd_s_command(u32 command, const u8* given, u32 size, u8* answer); // cdvdman's 29

static void send_to_ee(const void* from, u32 to, u32 bytes) {
    const struct Sent piece = {from, to, (s32)bytes, 0};
    const u32 status = interrupts_off();
    const u32 number = lib_sif_send(&piece, 1);
    interrupts_back(status);
    while (lib_sif_sent(number) >= 0) {
    }
}

static void fetch_from_ee(u32 from, void* to, u32 bytes) {
    static u32 about[16];
    lib_fetch(about, from, to, bytes, 0);
}

// The drive's clock, by its S command 8: a 0, then the second, minute and hour, a 0, the
// day, month and year, each as two decimal digits. Not one of MagicGate's commands.
static void lib_cd_clock(u8* to) {
    static u8 answer[16];
    lib_cd_s_command(0x08, 0, 0, answer);
    for (u32 i = 0; i < 8; ++i) {
        to[i] = answer[i];
    }
}

// Whole words, which aren't for a list of ints: a list that holds one stops being ints
// What a console's card driver was measured to set the cards' ports to
#define SETTING_1 0xFFC00505u
#define SETTING_2 0x000201F4u
#define TAKEN 0x80000000u // In an entry of the table: the cluster is in use
#define LAST 0xFFFFFFFFu  // The entry of a file's last cluster

enum {
    // The older protocol's numbers: the newer's are cardcalls.h's
    CALL_START = 0x70,
    CALL_OPEN = 0x71, // And making a folder, by a flag
    CALL_CLOSE = 0x72,
    CALL_READ = 0x73,
    CALL_WRITE = 0x74,
    CALL_SEEK = 0x75,
    CALL_LIST = 0x76,
    CALL_WHATS_THERE = 0x78,
    CALL_DELETE = 0x79,
    CALL_FORMAT = 0x77,
    CALL_FLUSH = 0x7A,
    CALL_GO_TO = 0x7B,
    CALL_SET = 0x7C,
    CALL_UNFORMAT = 0x80,
    CALL_ANSWERED_0 = 0x0A, // Watched of Sony's: this one is answered 0, and the others -5
    // The newer protocol's two that the older hasn't got, by numbers of this file's own
    CALL_ENTRIES_FREE = 0x100,
    CALL_NEWER_START = 0x101,
    SERVER_VERSION = 0x208, // What Sony's newer modules were watched to answer with
    MANAGER_VERSION = 0x20B,

    NO_SUCH_NAME = 1,   // Setting what an entry says: these two aren't below 0
    NO_SUCH_FOLDER = 2,
    TYPE_PS2 = 2,

    FIRST_PORT = 2, // The cards' two ports of SIO2's four

    ASK = 0x11,
    SET_ADDRESS = 0x23,
    SET_TERMINATOR = 0x27,
    READ = 0x43,
    READ_END = 0x81, // And a write's end
    SET_ERASE_ADDRESS = 0x21,
    SET_WRITE_ADDRESS = 0x22,
    WRITE = 0x42,
    ERASE = 0x82,
    ERASE_END = 0x12,
    ACKNOWLEDGE = 0x2B,
    TERMINATOR = 0x5A, // What a console's driver was measured to leave it as

    PAGE = 512,
    QUARTER = 128, // A page is read in four
    SPARE = 16,  // Beside each page: three error-correcting bytes for each piece, and four of 0
    BLOCK = 16,  // Pages erased together
    FREE = 0x7FFFFFFF,
    CLUSTER = 2 * PAGE,
    ENTRIES = CLUSTER / 4, // Of the table, to a cluster

    // The first page's fields
    AT_PAGE_SIZE = 0x28,
    AT_CLUSTER_PAGES = 0x2A,
    AT_FIRST = 0x34,  // The cluster the table's cluster 0 is
    AT_ROOT = 0x3C,   // The first folder's first cluster, by the table's numbers
    AT_BACKUP = 0x40, // A block a block is copied to before it's written
    AT_TABLES = 0x50, // The clusters that list the table's clusters
    AT_LIMIT = 0x170, // One past the last entry that counts as room

    // A folder's entry: a page each
    E_MODE = 0x00,
    E_LENGTH = 0x04, // A file's bytes; a folder's entries, kept in its entry in the folder above
    E_MADE = 0x08,
    E_CLUSTER = 0x10,
    E_INDEX = 0x14,
    E_CHANGED = 0x18,
    E_NAME = 0x40,
    NAME = 32,
    THERE = 0x8000,
    FOLDER = 0x0020,
    MODE_FOLDER = 0x8427, // What Sony's gives a folder it makes, and a file
    MODE_FILE = 0x8417,
    CLOSED = 0x0080,    // The newer protocol adds it to a file's mode when it's flushed or closed
    MODE_KEPT = 0x8030, // What setting a mode leaves as it was: there, and file or folder
    MODE_ABOVE = 0xA426, // The first folder's second entry

    // A card as Sony's formats it. Only the one size was watched: 8 megabytes
    CARD_BLOCKS = 1024,
    FORMAT_BLOCKS = 6,           // What a format writes: the first six
    FORMAT_BACKUP = 0x3FF,
    FORMAT_TABLES = 8,           // The cluster that lists the table's clusters
    FORMAT_TABLE = 9,            // The table's first cluster, of 32
    FORMAT_FIRST = 41,           // The cluster the table's cluster 0 is
    FORMAT_CLUSTERS = 0x1FC7,    // The table's entries that are clusters
    FORMAT_LIMIT = 0x1F41,

    FILES = 3, // Open at once, as watched: a fourth is refused
    WRITE_PIECE = 8192,
    // Blocks kept: a file's, its folder's, and two of the table's, since a long file's
    // entries run from one of the table's blocks into the next. With three, a megabyte
    // written past that point took five times as long (experiments/2026-12-27/cardtime)
    HELD = 4,
    // The most bytes in one transfer. The port's queue is said to hold 256, which nothing
    // here has measured; Sony's sends more than that by DMA, which the core hasn't
    AT_ONCE = 256,
    TABLES = 32, // The table's clusters that are kept by number: all of them, on a card of 8 MB
};
static const char format[] = "Sony PS2 Memory Card Format ";

static struct Transfer transfer;
static u8 out[AT_ONCE], in[AT_ONCE];
static u8 page[PAGE], listing[2 * PAGE], cluster[2 * PAGE];
static u8 held[HELD][BLOCK * PAGE] __attribute__((aligned(16)));
static u8 staging[2048] __attribute__((aligned(16)));
static struct Slot {
    s32 known; // A card was there when last asked, and this is what it was
    s32 told;  // The newer protocol's: it's been said once that the card isn't formatted
    s32 result, free;
    u32 first, root, backup, table, limit; // From its first page
    // The table's own clusters, as the cluster that lists them has them: read once, since
    // nothing but a format changes them, and looking each up on the card for every entry
    // of the table cost a held block that a folder or a file then had to do without
    u32 tables[TABLES];
    u32 lowest; // No cluster under this one is free: where the search for one starts
    u32 here, here_owner, here_index;      // The folder a name without a `/` first is in
    char path[64];
} slots[2];
static int newer; // Started as XMCMAN: the newer protocol's numbers and answers

// A transfer's commands are queued, each `length` bytes each way, and go to the card
// together, as Sony's sends some six commands in each: when the next wouldn't fit in a
// transfer, what's queued is sent first.
static u32 queued, queued_bytes, queued_acks[16];
static int queued_good = 1;

static void send(void) {
    transfer.out_size = transfer.in_size = queued_bytes;
    transfer.out = out;
    transfer.in = in;
    lib_sio2_take();
    lib_sio2_transfer(&transfer);
    for (u32 i = 0; i < queued; ++i) {
        queued_good &= in[queued_acks[i]] == ACKNOWLEDGE;
    }
    queued = 0;
}

static void add(u32 slot, u32 length, u32 ack, u8 number, const u8* arguments, u32 count) {
    if (queued && (queued == 16 || queued_bytes + length > AT_ONCE)) {
        send();
    }
    if (queued == 0) {
        for (u32 i = 0; i < sizeof transfer / 4; ++i) {
            ((u32*)&transfer)[i] = 0;
        }
        for (u32 port = 0; port < 4; ++port) {
            transfer.setting_1[port] = SETTING_1;
            transfer.setting_2[port] = SETTING_2;
        }
        queued_bytes = 0;
    }
    u8* bytes = out + queued_bytes;
    for (u32 i = 0; i < length; ++i) {
        bytes[i] = 0;
    }
    bytes[0] = 0x81;
    bytes[1] = number;
    for (u32 i = 0; i < count; ++i) {
        bytes[2 + i] = arguments[i];
    }
    transfer.commands[queued] = (FIRST_PORT + slot) | 0x40 | length << 8 | length << 18;
    queued_acks[queued++] = queued_bytes + ack;
    queued_bytes += length;
}

// Sends what's left queued. Returns whether the card acknowledged every command since the
// last time this was asked, where each said its acknowledgement comes; the replies of the
// last transfer are in `in`, one after another.
static int send_queued(void) {
    if (queued) {
        send();
    }
    const int good = queued_good;
    queued_good = 1;
    return good;
}

// One command to a card and its reply. Returns whether the card acknowledged at `ack`.
static int command(u32 slot, u32 length, u32 ack, u8 number, const u8* arguments, u32 count) {
    add(slot, length, ack, number, arguments, count);
    return send_queued();
}

static void add_address(u32 slot, u8 number, u32 of_page) {
    const u8 bytes[5] = {(u8)of_page, (u8)(of_page >> 8), (u8)(of_page >> 16), (u8)(of_page >> 24),
                         (u8)(of_page ^ of_page >> 8 ^ of_page >> 16 ^ of_page >> 24)};
    add(slot, 9, 7, number, bytes, sizeof bytes);
}

// A page of the card, checked against the sum each piece comes with: four transfers, the
// address with the first piece and the end with the last.
static int read_page(u32 slot, u32 number, u8* to) {
    for (u32 piece = 0; piece < PAGE / QUARTER; ++piece) {
        const u8 size[1] = {QUARTER};
        const u8* reply = in + 4;
        if (piece == 0) {
            add_address(slot, SET_ADDRESS, number);
            reply += 9;
        }
        add(slot, QUARTER + 6, 3, READ, size, sizeof size);
        if (piece == PAGE / QUARTER - 1) {
            add(slot, 4, 2, READ_END, 0, 0);
        }
        if (!send_queued()) {
            return 0;
        }
        u8 sum = 0;
        for (u32 i = 0; i < QUARTER; ++i) {
            to[piece * QUARTER + i] = reply[i];
            sum ^= reply[i];
        }
        if (sum != reply[QUARTER]) {
            return 0;
        }
    }
    return 1;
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
        free += !(word_at(cluster + entry % entries * 4) & TAKEN);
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
    known->told = 0;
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
    known->first = word_at(page + AT_FIRST);
    known->root = word_at(page + AT_ROOT);
    known->backup = word_at(page + AT_BACKUP);
    known->table = word_at(page + AT_TABLES);
    known->limit = word_at(page + AT_LIMIT);
    for (u32 i = 0; i < TABLES; ++i) { // count_free has just read the cluster that lists them
        known->tables[i] = word_at(listing + i * 4);
    }
    known->lowest = 0;
    known->here = known->here_owner = known->root;
    known->here_index = 0;
    known->path[0] = '/';
    known->path[1] = 0;
    known->result = 0; // From the second time on
    *free = (u32)counted;
    return NEW_CARD;
}

// --- A card's blocks, held to be changed and written back whole.
//
// A page can't be written over: its block of sixteen is erased and written again. So a
// block that's read is kept, changes are made in what's kept, and at the end of a call
// each changed block goes back: copied first to the card's backup block, as Sony's leaves
// it, then erased and written with every page's error-correcting bytes.

static struct Held {
    s32 block; // -1: nothing
    u32 slot, used;
    int changed;
} holds[HELD] = {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}};
static u32 uses;

static int odd(u32 value) {
    value ^= value >> 4;
    value ^= value >> 2;
    value ^= value >> 1;
    return value & 1;
}

// The three bytes for 128: a parity over each of the bytes' bit columns, and two over
// which bytes have an odd parity.
static void correcting(const u8* piece, u8* to) {
    static const u8 masks[7] = {0x55, 0x33, 0x0F, 0x00, 0xAA, 0xCC, 0xF0};
    u32 columns = 0x77, lines0 = 0x7F, lines1 = 0x7F;
    // What each value of a byte adds: its columns' parities, and at bit 7 whether it's odd.
    // Worked out once, since a megabyte written is sixteen thousand pieces
    static u8 adds[256];
    if (!adds[1]) {
        for (u32 value = 0; value < 256; ++value) {
            for (u32 bit = 0; bit < 7; ++bit) {
                adds[value] |= (u8)(odd(value & masks[bit]) << bit);
            }
            adds[value] |= (u8)(odd(value) << 7);
        }
    }
    for (u32 i = 0; i < QUARTER; ++i) {
        const u32 add = adds[piece[i]];
        columns ^= add & 0x7F;
        if (add & 0x80) {
            lines0 ^= ~i & 0x7F;
            lines1 ^= i & 0x7F;
        }
    }
    to[0] = (u8)columns;
    to[1] = (u8)(lines0 & 0x7F);
    to[2] = (u8)lines1;
}

// Some bytes of a page being written, with their sum after them.
static void add_piece(u32 slot, const u8* from, u32 size) {
    u8 sent[QUARTER + 2];
    u8 sum = 0;
    sent[0] = (u8)size;
    for (u32 i = 0; i < size; ++i) {
        sent[1 + i] = from[i];
        sum ^= from[i];
    }
    sent[1 + size] = sum;
    add(slot, size + 6, size + 4, WRITE, sent, size + 2);
}

static int erase_block(u32 slot, u32 block) {
    add_address(slot, SET_ERASE_ADDRESS, block * BLOCK);
    add(slot, 4, 2, ERASE, 0, 0);
    add(slot, 4, 2, ERASE_END, 0, 0);
    return send_queued();
}

static int write_block(u32 slot, u32 block, const u8* from) {
    u8 spare[SPARE];
    if (!erase_block(slot, block)) {
        return 0;
    }
    for (u32 i = 0; i < BLOCK; ++i) {
        const u8* data = from + i * PAGE;
        add_address(slot, SET_WRITE_ADDRESS, block * BLOCK + i);
        for (u32 piece = 0; piece < PAGE / QUARTER; ++piece) {
            correcting(data + piece * QUARTER, spare + piece * 3);
            add_piece(slot, data + piece * QUARTER, QUARTER);
        }
        spare[12] = spare[13] = spare[14] = spare[15] = 0;
        add_piece(slot, spare, SPARE);
        add(slot, 4, 2, READ_END, 0, 0);
        if (!send_queued()) {
            return 0;
        }
    }
    return 1;
}

// Everything changed goes to the card: the blocks furthest in first, so the table's, which
// says what the rest mean, goes last.
static int card_flush(void) {
    int good = 1;
    for (;;) {
        struct Held* next = 0;
        for (u32 i = 0; i < HELD; ++i) {
            if (holds[i].block >= 0 && holds[i].changed && (!next || holds[i].block > next->block)) {
                next = &holds[i];
            }
        }
        if (!next) {
            return good;
        }
        const u8* data = held[next - holds];
        good &= write_block(next->slot, slots[next->slot].backup, data);
        good &= write_block(next->slot, (u32)next->block, data);
        next->changed = 0;
    }
}

static void card_forget(void) {
    for (u32 i = 0; i < HELD; ++i) {
        holds[i].block = -1;
        holds[i].changed = 0;
    }
}

// A page of the card as it's held, to read or, with `change`, to change. 0 if the card
// didn't give it.
static u8* card_page(u32 slot, u32 number, int change) {
    const s32 block = (s32)(number / BLOCK);
    struct Held* hold = 0;
    for (u32 i = 0; i < HELD; ++i) {
        if (holds[i].block == block && holds[i].slot == slot) {
            hold = &holds[i];
        }
    }
    if (!hold) {
        hold = &holds[0];
        for (u32 i = 1; i < HELD; ++i) {
            if (holds[i].block < 0 || (hold->block >= 0 && holds[i].used < hold->used)) {
                hold = &holds[i];
            }
        }
        if (hold->block >= 0 && hold->changed) {
            const u8* data = held[hold - holds];
            int good = write_block(hold->slot, slots[hold->slot].backup, data);
            good &= write_block(hold->slot, (u32)hold->block, data);
            if (!good) {
                return 0; // What was changed is still held, and the page asked for isn't got
            }
        }
        hold->block = -1;
        hold->changed = 0;
        for (u32 i = 0; i < BLOCK; ++i) {
            if (!read_page(slot, (u32)block * BLOCK + i, held[hold - holds] + i * PAGE)) {
                return 0;
            }
        }
        hold->block = block;
        hold->slot = slot;
    }
    hold->used = ++uses;
    hold->changed |= change;
    return held[hold - holds] + number % BLOCK * PAGE;
}

static void put_word(u8* to, u32 value) {
    to[0] = (u8)value;
    to[1] = (u8)(value >> 8);
    to[2] = (u8)(value >> 16);
    to[3] = (u8)(value >> 24);
}

// --- The table of clusters: an entry for each, saying the next of its file or folder.

// Where an entry is: its page and the place in it.
static u8* table_entry(u32 slot, u32 number, int change) {
    u32 cluster_of;
    if (number / ENTRIES < TABLES) {
        cluster_of = slots[slot].tables[number / ENTRIES];
    } else { // A larger card than any there is: looked up on the card
        const u8* list = card_page(slot, slots[slot].table * 2 + number / ENTRIES * 4 / PAGE, 0);
        if (!list) {
            return 0;
        }
        cluster_of = word_at(list + number / ENTRIES * 4 % PAGE);
    }
    u8* in = card_page(slot, cluster_of * 2 + number % ENTRIES * 4 / PAGE, change);
    return in ? in + number % ENTRIES * 4 % PAGE : 0;
}

static u32 table_at(u32 slot, u32 number) {
    const u8* entry = table_entry(slot, number, 0);
    return entry ? word_at(entry) : LAST;
}

static void table_set(u32 slot, u32 number, u32 value) {
    u8* entry = table_entry(slot, number, 1);
    if (entry) {
        put_word(entry, value);
    }
}

// The cluster after one, or LAST.
static u32 after(u32 slot, u32 number) {
    const u32 entry = table_at(slot, number);
    return entry == LAST || !(entry & TAKEN) ? LAST : entry & ~(u32)TAKEN;
}

// The lowest free cluster, taken as the last of something. LAST if there's none.
static u32 take_cluster(u32 slot) {
    for (u32 number = slots[slot].lowest; number < slots[slot].limit; ++number) {
        if (!(table_at(slot, number) & TAKEN)) {
            table_set(slot, number, LAST);
            --slots[slot].free;
            slots[slot].lowest = number + 1;
            return number;
        }
    }
    return LAST;
}

// Gives back a file's or folder's clusters: each entry keeps what it said, but for the bit
// that says taken. That's how Sony's leaves them.
static void give_clusters(u32 slot, u32 number) {
    while (number != LAST) {
        const u32 entry = table_at(slot, number);
        if (!(entry & TAKEN)) {
            return;
        }
        table_set(slot, number, entry & ~(u32)TAKEN);
        ++slots[slot].free;
        if (number < slots[slot].lowest) {
            slots[slot].lowest = number;
        }
        number = entry == LAST ? LAST : entry & ~(u32)TAKEN;
    }
}

// A page of a cluster, by the table's number for it.
static u8* cluster_page(u32 slot, u32 number, u32 which, int change) {
    return card_page(slot, (slots[slot].first + number) * 2 + which, change);
}

// --- Folders. A folder is known by its first cluster and by where the entry that
// describes it is: for the first folder its own first entry, and for any other its entry
// in the folder above.

struct CardFolder {
    u32 first, owner, index;
};

// The page of a folder's entry `index`. With `grow`, an entry one past the folder's last
// cluster gets a new cluster.
static u8* entry_page(u32 slot, u32 first, u32 index, int change, int grow) {
    u32 number = first;
    for (u32 i = 0; i < index / 2; ++i) {
        u32 next = after(slot, number);
        if (next == LAST) {
            if (!grow || (next = take_cluster(slot)) == LAST) {
                return 0;
            }
            table_set(slot, number, next | TAKEN);
        }
        number = next;
    }
    return cluster_page(slot, number, index % 2, change);
}

static u32 entry_word(u32 slot, u32 first, u32 index, u32 at) {
    const u8* entry = entry_page(slot, first, index, 0, 0);
    return entry ? word_at(entry + at) : 0;
}

static void set_entry_word(u32 slot, u32 first, u32 index, u32 at, u32 value) {
    u8* entry = entry_page(slot, first, index, 1, 0);
    if (entry) {
        put_word(entry + at, value);
    }
}

// The time, as an entry keeps it: 0, the second, minute, hour, day and month, and the year
// in two bytes. From the drive's clock, as it reads.
static void now(u8* to) {
    u8 clock[8];
    lib_cd_clock(clock);
    to[0] = 0;
    for (u32 i = 1; i <= 3; ++i) {
        to[i] = (u8)((clock[i] >> 4) * 10 + (clock[i] & 15));
    }
    to[4] = (u8)((clock[5] >> 4) * 10 + (clock[5] & 15));
    to[5] = (u8)((clock[6] >> 4) * 10 + (clock[6] & 15));
    const u32 year = 2000 + (clock[7] >> 4) * 10 + (clock[7] & 15);
    to[6] = (u8)year;
    to[7] = (u8)(year >> 8);
}

static void changed_now(u32 slot, u32 first, u32 index) {
    u8* entry = entry_page(slot, first, index, 1, 0);
    if (entry) {
        now(entry + E_CHANGED);
    }
}

static u32 folder_length(u32 slot, const struct CardFolder* folder) {
    return entry_word(slot, folder->owner, folder->index, E_LENGTH);
}

static int same_name(const u8* entry, const char* name, u32 length) {
    for (u32 i = 0; i < length; ++i) {
        if (entry[E_NAME + i] != (u8)name[i]) {
            return 0;
        }
    }
    return length == NAME || entry[E_NAME + length] == 0;
}

// The entry of that name that's there, or -1.
static s32 find(u32 slot, const struct CardFolder* folder, const char* name, u32 length) {
    const u32 count = folder_length(slot, folder);
    for (u32 i = 0; i < count; ++i) {
        const u8* entry = entry_page(slot, folder->first, i, 0, 0);
        if (entry && (word_at(entry + E_MODE) & THERE) && same_name(entry, name, length)) {
            return (s32)i;
        }
    }
    return -1;
}

static u32 name_length(const char* name) {
    u32 length = 0;
    while (name[length] && name[length] != '/') {
        ++length;
    }
    return length;
}

// Goes down a path to the folder its last name is in, and gives that name. 0 if a folder
// on the way isn't there. "." is the folder itself; ".." isn't followed.
static const char* folder_of(u32 slot, const char* path, struct CardFolder* folder) {
    if (*path == '/') {
        folder->first = folder->owner = slots[slot].root;
        folder->index = 0;
    } else {
        folder->first = slots[slot].here;
        folder->owner = slots[slot].here_owner;
        folder->index = slots[slot].here_index;
    }
    for (;;) {
        while (*path == '/') {
            ++path;
        }
        const u32 length = name_length(path);
        if (path[length] != '/') {
            return length <= NAME ? path : 0;
        }
        if (!(length == 1 && path[0] == '.')) {
            const s32 index = length <= NAME ? find(slot, folder, path, length) : -1;
            if (index < 0 || !(entry_word(slot, folder->first, (u32)index, E_MODE) & FOLDER)) {
                return 0;
            }
            folder->owner = folder->first;
            folder->index = (u32)index;
            folder->first = entry_word(slot, folder->owner, folder->index, E_CLUSTER);
        }
        path += length;
    }
}

// A new entry in a folder: the first that isn't there, or one more. -1 if the card's full.
static s32 add_entry(u32 slot, const struct CardFolder* folder, const char* name, u32 length, u32 mode,
                     u32 cluster_of) {
    const u32 count = folder_length(slot, folder);
    u32 index = 0;
    while (index < count && (entry_word(slot, folder->first, index, E_MODE) & THERE)) {
        ++index;
    }
    u8* entry = entry_page(slot, folder->first, index, 1, 1);
    if (!entry) {
        return -1;
    }
    for (u32 i = 0; i < PAGE; ++i) {
        entry[i] = 0;
    }
    put_word(entry + E_MODE, mode);
    put_word(entry + E_CLUSTER, cluster_of);
    now(entry + E_MADE);
    now(entry + E_CHANGED);
    for (u32 i = 0; i < length; ++i) {
        entry[E_NAME + i] = (u8)name[i];
    }
    if (index == count) {
        set_entry_word(slot, folder->owner, folder->index, E_LENGTH, count + 1);
    }
    changed_now(slot, folder->owner, folder->index);
    return (s32)index;
}

// Whether a folder has anything in it past its two first entries.
static int empty(u32 slot, u32 first, u32 count) {
    for (u32 i = 2; i < count; ++i) {
        if (entry_word(slot, first, i, E_MODE) & THERE) {
            return 0;
        }
    }
    return 1;
}

// Takes an entry away: it stays as it was but for saying it's there, and its clusters are
// given back.
static void remove_entry(u32 slot, const struct CardFolder* folder, u32 index) {
    const u32 mode = entry_word(slot, folder->first, index, E_MODE);
    const u32 cluster_of = entry_word(slot, folder->first, index, E_CLUSTER);
    set_entry_word(slot, folder->first, index, E_MODE, mode & ~(u32)THERE);
    if (cluster_of != LAST) {
        give_clusters(slot, cluster_of);
    }
    changed_now(slot, folder->owner, folder->index);
}

static s32 make_folder(u32 slot, const char* path) {
    struct CardFolder folder;
    const char* name = folder_of(slot, path, &folder);
    const u32 length = name ? name_length(name) : 0;
    if (!length || find(slot, &folder, name, length) >= 0) {
        return NOT_FOUND;
    }
    // Its second entry is the first of the folder it's in, as that was, with no length
    static u8 above[PAGE];
    const u8* first_above = entry_page(slot, folder.first, 0, 0, 0);
    if (!first_above) {
        return NOT_FOUND;
    }
    for (u32 i = 0; i < PAGE; ++i) {
        above[i] = first_above[i];
    }
    put_word(above + E_LENGTH, 0);
    // A full card is said before the entry is written, as watched: the entry stays whatever
    // it was
    if (!slots[slot].free) {
        return NO_ROOM;
    }
    const s32 index = add_entry(slot, &folder, name, length, MODE_FOLDER, LAST);
    const u32 cluster_of = index < 0 ? LAST : take_cluster(slot);
    if (cluster_of == LAST) {
        if (index >= 0) { // The entry took the last cluster: it's taken away again. Not watched
            remove_entry(slot, &folder, (u32)index);
        }
        return NO_ROOM;
    }
    set_entry_word(slot, folder.first, (u32)index, E_CLUSTER, cluster_of);
    u8* entry = cluster_page(slot, cluster_of, 0, 1);
    if (!entry) {
        return NOT_WRITTEN;
    }
    for (u32 i = 0; i < PAGE; ++i) {
        entry[i] = 0;
    }
    put_word(entry + E_MODE, MODE_FOLDER);
    now(entry + E_MADE);
    now(entry + E_CHANGED);
    put_word(entry + E_CLUSTER, folder.first);
    put_word(entry + E_INDEX, (u32)index);
    entry[E_NAME] = '.';
    entry = cluster_page(slot, cluster_of, 1, 1);
    if (!entry) {
        return NOT_WRITTEN;
    }
    for (u32 i = 0; i < PAGE; ++i) {
        entry[i] = above[i];
    }
    put_word(entry + E_MODE, MODE_FOLDER);
    entry[E_NAME] = entry[E_NAME + 1] = '.';
    entry[E_NAME + 2] = 0;
    set_entry_word(slot, folder.first, (u32)index, E_LENGTH, 2);
    return 0;
}

static s32 delete_named(u32 slot, const char* path) {
    struct CardFolder folder;
    const char* name = folder_of(slot, path, &folder);
    const u32 length = name ? name_length(name) : 0;
    const s32 index = length ? find(slot, &folder, name, length) : -1;
    if (index < 0) {
        return NOT_FOUND;
    }
    if ((entry_word(slot, folder.first, (u32)index, E_MODE) & FOLDER) &&
        !empty(slot, entry_word(slot, folder.first, (u32)index, E_CLUSTER),
               entry_word(slot, folder.first, (u32)index, E_LENGTH))) {
        return NOT_EMPTY;
    }
    remove_entry(slot, &folder, (u32)index);
    return 0;
}

// --- Open files.

static struct CardFile {
    int open;
    u32 slot, flags;
    u32 folder, index; // Its entry
    u32 at;
    u32 near_index, near; // A cluster of it lately reached, to go on from
    int wrote;            // Made by this opening, or written to since
} files[FILES];

static s32 open_file(u32 slot, const char* path, u32 flags) {
    // No number left for it is said before the file is looked for, as watched: so one
    // that was to be made anew is left as it was
    u32 number = 0;
    while (number < FILES && files[number].open) {
        ++number;
    }
    if (number == FILES) {
        return TOO_MANY;
    }
    struct CardFolder folder;
    const char* name = folder_of(slot, path, &folder);
    const u32 length = name ? name_length(name) : 0;
    if (!length) {
        return NOT_FOUND;
    }
    s32 index = find(slot, &folder, name, length);
    if (index >= 0 && (entry_word(slot, folder.first, (u32)index, E_MODE) & FOLDER)) {
        return NOT_FOUND;
    }
    if (flags & CARD_MAKING) {
        // One that's there is made anew, in the entry it had
        if (index >= 0) {
            remove_entry(slot, &folder, (u32)index);
        }
        index = add_entry(slot, &folder, name, length, MODE_FILE, LAST);
        if (index < 0) {
            return NO_ROOM;
        }
    } else if (index < 0) {
        return NOT_FOUND;
    }
    files[number] = (struct CardFile){1, slot, flags, folder.first, (u32)index, 0, 0, LAST, (flags & CARD_MAKING) != 0};
    return (s32)number;
}

// The file's cluster `which`, counted from 0. With `grow`, clusters are added to reach it.
static u32 file_cluster(struct CardFile* file, u32 which, int grow) {
    u32 number, index;
    if (file->near != LAST && file->near_index <= which) {
        number = file->near;
        index = file->near_index;
    } else {
        number = entry_word(file->slot, file->folder, file->index, E_CLUSTER);
        index = 0;
        if (number == LAST) {
            if (!grow || (number = take_cluster(file->slot)) == LAST) {
                return LAST;
            }
            set_entry_word(file->slot, file->folder, file->index, E_CLUSTER, number);
        }
    }
    while (index < which) {
        u32 next = after(file->slot, number);
        if (next == LAST) {
            if (!grow || (next = take_cluster(file->slot)) == LAST) {
                return LAST;
            }
            table_set(file->slot, number, next | TAKEN);
        }
        number = next;
        ++index;
    }
    file->near = number;
    file->near_index = index;
    return number;
}

// Bytes of a file from where it's at, or to there with `write`. Returns how many.
static s32 file_bytes(struct CardFile* file, u8* memory, u32 size, int write) {
    u32 length = entry_word(file->slot, file->folder, file->index, E_LENGTH);
    if (!write) {
        size = file->at >= length ? 0 : size < length - file->at ? size : length - file->at;
    }
    u32 done = 0;
    while (done < size) {
        const u32 number = file_cluster(file, file->at / CLUSTER, write);
        u8* in = number == LAST ? 0 : cluster_page(file->slot, number, file->at % CLUSTER / PAGE, write);
        if (!in) {
            break;
        }
        const u32 here = PAGE - file->at % PAGE, piece = size - done < here ? size - done : here;
        for (u32 i = 0; i < piece; ++i) {
            if (write) {
                in[file->at % PAGE + i] = memory[done + i];
            } else {
                memory[done + i] = in[file->at % PAGE + i];
            }
        }
        done += piece;
        file->at += piece;
    }
    if (write && done) {
        file->wrote = 1;
        if (file->at > length) {
            set_entry_word(file->slot, file->folder, file->index, E_LENGTH, file->at);
        }
        changed_now(file->slot, file->folder, file->index);
    }
    return (s32)done;
}

static struct CardFile* file_of(s32 number) {
    return number >= 0 && number < FILES && files[number].open ? &files[number] : 0;
}

// --- What a program's library asks, as it was watched to ask it.

// What a read's first and last bytes go back in, when they aren't whole sixteens
static struct Ends {
    s32 first_size, last_size;
    u32 first_at, last_at;
    u8 first[16], last[16];
    u32 pad[4];
} ends __attribute__((aligned(16)));

// A read: the bytes up to the first sixteen of the program's memory and those past the
// last go back beside the answer, and the rest straight to the memory, in sixteens.
static s32 read_asked(const struct CardAsked* asked) {
    struct CardFile* file = file_of(asked->file);
    for (u32 i = 0; i < sizeof ends / 4; ++i) {
        ((u32*)&ends)[i] = 0;
    }
    s32 total = BAD_FILE;
    if (file && (file->flags & CARD_READING) && asked->size >= 0) {
        const u32 size = (u32)asked->size, to_sixteen = (16 - (asked->memory & 15)) & 15;
        const u32 first = to_sixteen < size ? to_sixteen : size;
        const u32 last = (size - first) & 15, whole = size - first - last;
        total = 0;
        if (first) {
            ends.first_size = file_bytes(file, ends.first, first, 0);
            ends.first_at = asked->memory;
            total += ends.first_size;
        }
        u32 done = 0;
        while (done < whole) {
            const u32 piece = whole - done < sizeof staging ? whole - done : sizeof staging;
            const s32 got = file_bytes(file, staging, piece, 0);
            if (got > 0) {
                send_to_ee(staging, asked->memory + first + done, ((u32)got + 15) & ~15u);
                total += got;
            }
            if ((u32)got < piece) {
                break;
            }
            done += piece;
        }
        if (last) {
            ends.last_size = file_bytes(file, ends.last, last, 0);
            ends.last_at = asked->memory + first + whole;
            total += ends.last_size;
        }
    }
    send_to_ee(&ends, asked->answer_at, sizeof ends);
    return total;
}

static s32 write_asked(const struct CardAsked* asked) {
    struct CardFile* file = file_of(asked->file);
    if (!file || asked->size < 0 || asked->origin < 0 || asked->origin > 16) {
        return BAD_FILE;
    }
    static u8 first[16];
    for (u32 i = 0; i < 16; ++i) {
        first[i] = asked->first[i];
    }
    const u32 memory = asked->memory, size = (u32)asked->size, first_size = (u32)asked->origin;
    s32 total = first_size ? file_bytes(file, first, first_size, 1) : 0;
    for (u32 done = 0; done < size;) {
        // A piece that the card has no room for is written as far as it goes, and isn't
        // counted in the file's length; and the file is closed. So Sony's was watched to
        // leave a card with too little room, whose pieces are of 8,192 bytes
        const u32 piece = size - done < WRITE_PIECE ? size - done : WRITE_PIECE;
        const u32 length = entry_word(file->slot, file->folder, file->index, E_LENGTH);
        for (u32 at = 0; at < piece;) {
            const u32 part = piece - at < sizeof staging ? piece - at : sizeof staging;
            fetch_from_ee(memory + done + at, staging, part);
            const s32 wrote = file_bytes(file, staging, part, 1);
            if ((u32)wrote < part) {
                set_entry_word(file->slot, file->folder, file->index, E_LENGTH, length);
                file->open = 0;
                return NO_ROOM;
            }
            total += wrote;
            at += part;
        }
        done += piece;
    }
    return total;
}

// The newer protocol's read goes by sixty-fours where the older goes by sixteens, and a
// read of under sixty-four bytes goes back whole beside the answer. What goes back is cut
// by what the file has, not by what was asked.
static struct NewerEnds {
    s32 first_size, last_size;
    u32 first_at, last_at;
    u8 first[64], last[64];
    u32 pad[12];
} newer_ends __attribute__((aligned(16)));

static s32 read_newer(const struct CardAsked* asked) {
    struct CardFile* file = file_of(asked->file);
    for (u32 i = 0; i < sizeof newer_ends / 4; ++i) {
        ((u32*)&newer_ends)[i] = 0;
    }
    s32 total = BAD_FILE;
    if (file && (file->flags & CARD_READING) && asked->size >= 0) {
        const u32 length = entry_word(file->slot, file->folder, file->index, E_LENGTH);
        const u32 left = file->at < length ? length - file->at : 0;
        const u32 asked_size = (u32)asked->size, there = asked_size < left ? asked_size : left;
        // With nothing to read the places are those of what was asked
        const u32 size = there ? there : asked_size;
        const u32 to_round = (64 - (asked->memory & 63)) & 63;
        const u32 first = asked_size < 64 || to_round > size ? size : to_round;
        const u32 last = (size - first) & 63, whole = size - first - last;
        total = 0;
        if (first) {
            newer_ends.first_size = there ? file_bytes(file, newer_ends.first, first, 0) : 0;
            newer_ends.first_at = asked->memory;
            total += newer_ends.first_size;
        }
        for (u32 done = 0; there && done < whole;) {
            const u32 piece = whole - done < sizeof staging ? whole - done : sizeof staging;
            const s32 got = file_bytes(file, staging, piece, 0);
            send_to_ee(staging, asked->memory + first + done, piece);
            total += got;
            done += piece;
        }
        if (last) {
            newer_ends.last_size = there ? file_bytes(file, newer_ends.last, last, 0) : 0;
            newer_ends.last_at = asked->memory + first + whole;
            total += newer_ends.last_size;
        }
    }
    send_to_ee(&newer_ends, asked->answer_at, sizeof newer_ends);
    return total;
}

static s32 seek_asked(const struct CardAsked* asked) {
    struct CardFile* file = file_of(asked->file);
    if (!file) {
        return BAD_FILE;
    }
    const u32 length = entry_word(file->slot, file->folder, file->index, E_LENGTH);
    const s32 from = asked->origin == 0 ? 0 : asked->origin == 1 ? (s32)file->at : (s32)length;
    const s32 to = from + asked->offset;
    if (to < 0) {
        return BAD_FILE; // Not watched
    }
    file->at = (u32)to;
    return to;
}

static int matches(const char* pattern, const u8* name) {
    if (*pattern == '*') {
        return matches(pattern + 1, name) || (*name && matches(pattern, name + 1));
    }
    if (!*pattern || *pattern == '/') {
        return !*name;
    }
    return *name && (*pattern == '?' || (u8)*pattern == *name) && matches(pattern + 1, name + 1);
}

// A folder listed: each entry there whose name fits is sent as 64 bytes, up to `most`.
// Asked with a flag, it goes on from where the last listing stopped. The first folder's
// two first entries aren't listed; another's are, its first as the folder's own entry and
// its second as the entry of the folder above.
static s32 list_asked(u32 slot, const struct CardNamed* named) {
    static struct CardFolder folder;
    static u32 next;
    static char pattern[NAME + 1];
    static u8 sent[64] __attribute__((aligned(16)));
    static u8 name[NAME + 1];
    if (!named->flags) {
        const char* last = folder_of(slot, named->name, &folder);
        if (!last) {
            return NOT_FOUND;
        }
        u32 i = 0;
        for (; i < NAME && last[i]; ++i) {
            pattern[i] = last[i];
        }
        pattern[i] = 0;
        next = 0;
    }
    const u32 count = folder_length(slot, &folder);
    const int root = folder.first == slots[slot].root;
    s32 listed = 0;
    for (; next < count && listed < named->most; ++next) {
        const u8* entry = entry_page(slot, folder.first, next, 0, 0);
        if (!entry || !(word_at(entry + E_MODE) & THERE) || (root && next < 2)) {
            continue;
        }
        for (u32 i = 0; i < NAME; ++i) {
            name[i] = entry[E_NAME + i];
        }
        name[NAME] = 0;
        if (!matches(pattern, name)) {
            continue;
        }
        if (next == 0) {
            entry = entry_page(slot, folder.owner, folder.index, 0, 0);
        } else if (next == 1) {
            // The folder above: the first folder is its own; another is found by its first
            // entry, which says where its own is
            if (folder.owner == slots[slot].root) {
                entry = entry_page(slot, slots[slot].root, 0, 0, 0);
            } else {
                const u32 above = entry_word(slot, folder.owner, 0, E_CLUSTER);
                const u32 index = entry_word(slot, folder.owner, 0, E_INDEX);
                entry = entry_page(slot, above, index, 0, 0);
            }
        }
        if (!entry) {
            continue;
        }
        for (u32 i = 0; i < sizeof sent; ++i) {
            sent[i] = 0;
        }
        const u32 mode = word_at(entry + E_MODE) & 0xFFFF;
        for (u32 i = 0; i < 8; ++i) {
            sent[i] = entry[E_MADE + i];
            sent[8 + i] = entry[E_CHANGED + i];
        }
        put_word(sent + 16, mode & FOLDER ? 0 : word_at(entry + E_LENGTH));
        put_word(sent + 20, mode);
        for (u32 i = 0; i < NAME; ++i) {
            sent[32 + i] = name[i];
        }
        send_to_ee(sent, named->answer_at + (u32)listed * 64, sizeof sent);
        ++listed;
    }
    return listed;
}

// Going to a folder: names without a `/` first are in it from then on. The path it has
// gone to is sent back.
static s32 go_to(u32 slot, const struct CardNamed* named) {
    static char answer[1024] __attribute__((aligned(16)));
    struct CardFolder folder;
    const char* name = folder_of(slot, named->name, &folder);
    const u32 length = name ? name_length(name) : 0;
    if (!name) {
        return NOT_FOUND;
    }
    struct Slot* card = &slots[slot];
    if (length && !(length == 1 && name[0] == '.')) {
        const s32 index = find(slot, &folder, name, length);
        if (index < 0 || !(entry_word(slot, folder.first, (u32)index, E_MODE) & FOLDER)) {
            return NOT_FOUND;
        }
        card->here_owner = folder.first;
        card->here_index = (u32)index;
        card->here = entry_word(slot, folder.first, (u32)index, E_CLUSTER);
    } else {
        card->here = folder.first;
        card->here_owner = folder.owner;
        card->here_index = folder.index;
    }
    // The path as it was asked, when it's whole; else what was there with the name after
    u32 at = 0;
    if (named->name[0] != '/') {
        while (card->path[at]) {
            ++at;
        }
        if (at > 1 && at < sizeof card->path - 1) {
            card->path[at++] = '/';
        }
    }
    for (u32 i = 0; named->name[i] && at < sizeof card->path - 1; ++i) {
        card->path[at++] = named->name[i];
    }
    card->path[at] = 0;
    for (u32 i = 0; i < sizeof answer; ++i) {
        answer[i] = i < sizeof card->path ? card->path[i] : 0;
    }
    send_to_ee(answer, named->answer_at, sizeof answer);
    return 0;
}

// --- What an entry says, set: when it was made and changed, its mode and, by the newer
// protocol, its name. What's wanted comes as a listing's entry, in the program's memory.

static s32 set_named(u32 slot, const struct CardNamed* named) {
    static u8 wanted[64] __attribute__((aligned(16)));
    struct CardFolder folder;
    const char* name = folder_of(slot, named->name, &folder);
    if (!name) {
        return NO_SUCH_FOLDER;
    }
    const u32 length = name_length(name);
    const s32 index = length ? find(slot, &folder, name, length) : -1;
    if (index < 0) {
        return NO_SUCH_NAME;
    }
    fetch_from_ee(named->answer_at, wanted, sizeof wanted);
    const u32 what = newer ? named->flags : named->flags & ~(u32)SET_NAME;
    const char* to = (const char*)wanted + 32;
    u32 to_length = 0;
    while (to_length < NAME && to[to_length]) {
        ++to_length;
    }
    if ((what & SET_NAME) && find(slot, &folder, to, to_length) >= 0) {
        return NOT_FOUND;
    }
    if (!(what & (SET_MADE | SET_CHANGED | SET_MODE | SET_NAME))) {
        return 0;
    }
    u8* entry = entry_page(slot, folder.first, (u32)index, 1, 0);
    if (!entry) {
        return NOT_WRITTEN;
    }
    for (u32 i = 0; i < 8; ++i) {
        if (what & SET_MADE) {
            entry[E_MADE + i] = wanted[i];
        }
        if (what & SET_CHANGED) {
            entry[E_CHANGED + i] = wanted[8 + i];
        }
    }
    if (what & SET_MODE) {
        // The newer protocol keeps a file's mark of having been closed too, from BIOS 2.00:
        // 1.10's took it from what was asked, and so a mode set without it cleared it.
        const u32 kept = MODE_KEPT | (newer ? CLOSED : 0);
        const u32 mode = word_at(entry + E_MODE), asked = word_at(wanted + 20) & 0xFFFF;
        put_word(entry + E_MODE, (mode & ~0xFFFFu) | (mode & kept) | (asked & ~kept));
    }
    if (what & SET_NAME) {
        for (u32 i = 0; i < NAME; ++i) {
            entry[E_NAME + i] = i < to_length ? (u8)to[i] : 0;
        }
    }
    return 0;
}

// How many more entries a folder has room for in the clusters it has.
static s32 entries_free(u32 slot, const char* path) {
    struct CardFolder folder;
    const char* name = folder_of(slot, path, &folder);
    if (!name) {
        return NOT_FOUND;
    }
    const u32 length = name_length(name);
    u32 first = folder.first, count = folder_length(slot, &folder);
    if (length && !(length == 1 && name[0] == '.')) {
        const s32 index = find(slot, &folder, name, length);
        if (index < 0 || !(entry_word(slot, folder.first, (u32)index, E_MODE) & FOLDER)) {
            return NOT_FOUND;
        }
        first = entry_word(slot, folder.first, (u32)index, E_CLUSTER);
        count = entry_word(slot, folder.first, (u32)index, E_LENGTH);
    }
    s32 room = 0;
    for (u32 number = first; number != LAST; number = after(slot, number)) {
        room += CLUSTER / PAGE;
    }
    for (u32 i = 0; i < count; ++i) {
        room -= (entry_word(slot, first, i, E_MODE) & THERE) != 0;
    }
    return room;
}

// --- Formatting, and its undoing.

// Whether a card answers in the slot, without what's known of it changing.
static int card_answers(u32 slot) {
    return slot <= 1 && command(slot, 4, 2, ASK, 0, 0);
}

// The card is another card from here on: nothing kept is its, no file is open on it, and
// it's read through when next asked about.
static void card_changed(u32 slot) {
    card_forget();
    slots[slot].known = 0;
    slots[slot].told = 0;
    for (u32 i = 0; i < FILES; ++i) {
        if (files[i].slot == slot) {
            files[i].open = 0;
        }
    }
}

// Every block erased: each byte 0xFF, the first page's too.
static s32 unformat_card(u32 slot) {
    card_changed(slot);
    for (u32 block = 0; block < CARD_BLOCKS; ++block) {
        if (!erase_block(slot, block)) {
            return NOT_WRITTEN;
        }
    }
    return 0;
}

// A page of a card as Sony's formats it, as it was watched to leave the emulator's: the
// first page's fields, the cluster that lists the table's, the table with the first
// folder's cluster taken, and the first folder's two entries. The fields past 0x150 have
// no names here: they're the numbers Sony's left.
static void format_page(u32 number, u8* to) {
    for (u32 i = 0; i < PAGE; ++i) {
        to[i] = 0xFF;
    }
    if (number == 0) {
        for (u32 i = 0; i < 0xD0; ++i) {
            to[i] = 0;
        }
        for (u32 i = 0x150; i < 0x180; ++i) {
            to[i] = 0;
        }
        for (u32 i = 0; i < sizeof format - 1; ++i) {
            to[i] = (u8)format[i];
        }
        const char* version = newer ? "1.2.0.0" : "1.1.0.0";
        for (u32 i = 0; version[i]; ++i) {
            to[sizeof format - 1 + i] = (u8)version[i];
        }
        put_word(to + AT_PAGE_SIZE, PAGE | (CLUSTER / PAGE) << 16);
        put_word(to + 0x2C, BLOCK | 0xFF000000);
        put_word(to + 0x30, CARD_BLOCKS * BLOCK / (CLUSTER / PAGE));
        put_word(to + AT_FIRST, FORMAT_FIRST);
        put_word(to + 0x38, FORMAT_CLUSTERS);
        put_word(to + AT_ROOT, 0);
        put_word(to + AT_BACKUP, FORMAT_BACKUP);
        put_word(to + AT_BACKUP + 4, FORMAT_BACKUP - 1);
        put_word(to + AT_TABLES, FORMAT_TABLES);
        put_word(to + 0x150, 0x2B02); // A PlayStation 2's card, and what it can do
        put_word(to + 0x154, CLUSTER);
        put_word(to + 0x158, ENTRIES);
        put_word(to + 0x15C, FORMAT_TABLES);
        put_word(to + 0x160, 0xFFFFFFFF);
        put_word(to + AT_LIMIT, FORMAT_LIMIT);
        put_word(to + 0x17C, 0xFFFFFFFF);
    } else if (number == FORMAT_TABLES * 2) {
        for (u32 i = 0; i < 32; ++i) {
            put_word(to + i * 4, FORMAT_TABLE + i);
        }
    } else if (number >= FORMAT_TABLE * 2 && number < FORMAT_FIRST * 2) {
        for (u32 i = 0; i < PAGE / 4; ++i) {
            const u32 entry = (number - FORMAT_TABLE * 2) * (PAGE / 4) + i;
            put_word(to + i * 4, entry == 0 || entry >= FORMAT_CLUSTERS ? LAST : FREE);
        }
    } else if (number == FORMAT_FIRST * 2 || number == FORMAT_FIRST * 2 + 1) {
        const int above = number & 1;
        for (u32 i = 0; i < PAGE; ++i) {
            to[i] = 0;
        }
        put_word(to + E_MODE, above ? MODE_ABOVE : MODE_FOLDER);
        put_word(to + E_LENGTH, above ? 0 : 2);
        now(to + E_MADE);
        now(to + E_CHANGED);
        to[E_NAME] = '.';
        to[E_NAME + 1] = above ? '.' : 0;
    }
}

// A format erases every block and writes the first six, the highest first, each to the
// backup block before its own place: which leaves the backup block a copy of the first.
static s32 format_card(u32 slot) {
    if (unformat_card(slot) < 0) {
        return NOT_WRITTEN;
    }
    for (u32 block = FORMAT_BLOCKS; block-- > 0;) {
        for (u32 i = 0; i < BLOCK; ++i) {
            format_page(block * BLOCK + i, held[0] + i * PAGE);
        }
        if (!write_block(slot, FORMAT_BACKUP, held[0]) || !write_block(slot, block, held[0])) {
            return NOT_WRITTEN;
        }
    }
    u32 type, free;
    whats_there(slot, &type, &free); // It's a card that's known from here on, and not a new one
    return 0;
}

// --- The server.

// What a slot's card answers a call that reaches for its files: 0 when they can be.
static s32 card_ready(u32 slot) {
    u32 type, free;
    if (slot > 1 || whats_there(slot, &type, &free) == NOTHING_THERE) {
        return newer ? NEWER_NOTHING_THERE : NOTHING_THERE;
    }
    return slots[slot].result;
}

// The newer protocol's file that was made or written, when it's flushed or closed, is
// marked so in its mode.
static void mark_closed(const struct CardFile* file) {
    const u32 mode = entry_word(file->slot, file->folder, file->index, E_MODE);
    if (newer && file->wrote && !(mode & CLOSED)) {
        set_entry_word(file->slot, file->folder, file->index, E_MODE, mode | CLOSED);
    }
}

struct Question {
    s32 file;
    u32 port, slot;
    u32 wants[3];
    u32 pad;
    u32 answer_at; // In the program's memory: the kind, and what's free
};
static u32 card_buffer[sizeof(struct CardNamed) / 4];
static s32 card_answer[4];
static u32 about[48] __attribute__((aligned(16))); // The older protocol's is its first 16
static s32 versions[2]; // The newer protocol's, from its start on

// The newer protocol's numbers, and the older's for the same
static const u16 newer_calls[][2] = {
    {CARD_THERE, CALL_WHATS_THERE}, {CARD_OPEN, CALL_OPEN},     {CARD_CLOSE, CALL_CLOSE},
    {CARD_SEEK, CALL_SEEK},         {CARD_READ, CALL_READ},     {CARD_WRITE, CALL_WRITE},
    {CARD_FLUSH, CALL_FLUSH},       {CARD_GO_TO, CALL_GO_TO},   {CARD_LIST, CALL_LIST},
    {CARD_SET, CALL_SET},           {CARD_DELETE, CALL_DELETE}, {CARD_FORMAT, CALL_FORMAT},
    {CARD_UNFORMAT, CALL_UNFORMAT}, {CARD_ENTRIES_FREE, CALL_ENTRIES_FREE}, {CARD_START, CALL_NEWER_START},
};

static void* card_service(s32 number, void* buffer, s32 size) {
    const struct Question* question = buffer;
    const struct CardAsked* asked = buffer;
    struct CardNamed* named = buffer;
    (void)size;
    if (newer) {
        s32 older = 0;
        for (u32 i = 0; i < sizeof newer_calls / sizeof newer_calls[0]; ++i) {
            if (newer_calls[i][0] == number) {
                older = newer_calls[i][1];
            }
        }
        number = older;
    } else if (number >= CALL_ENTRIES_FREE) {
        number = 0;
    }
    card_answer[0] = NOT_WRITTEN;
    card_answer[3] = 0;
    switch (number) {
    case CALL_NEWER_START:
        versions[0] = SERVER_VERSION;
        versions[1] = MANAGER_VERSION;
        card_answer[0] = 0;
        break;
    case CALL_START:
    case CALL_ANSWERED_0:
        card_answer[0] = 0;
        break;
    case CALL_WHATS_THERE: {
        for (u32 i = 0; i < sizeof about / 4; ++i) {
            about[i] = 0;
        }
        const u32 port = question->port;
        const s32 known = port <= 1 ? slots[port].known : 0;
        card_answer[0] = whats_there(port, &about[0], &about[1]);
        if (port <= 1 && !slots[port].known && known) {
            card_changed(port); // Taken out: nothing held is this slot's card any more
        }
        if (newer && card_answer[0] == NOT_FORMATTED) {
            // Said once of a card; from then on the answer is 0
            card_answer[0] = slots[port].told ? 0 : NOT_FORMATTED;
            slots[port].told = 1;
        }
        about[36] = newer && port <= 1 && slots[port].known && slots[port].result == 0; // Formatted
        send_to_ee(about, question->answer_at, newer ? sizeof about : 64);
        break;
    }
    case CALL_OPEN:
    case CALL_LIST:
    case CALL_DELETE:
    case CALL_GO_TO:
    case CALL_SET:
    case CALL_ENTRIES_FREE:
        named->name[sizeof named->name - 1] = 0;
        card_answer[0] = card_ready(named->port);
        if (card_answer[0] != 0) {
        } else if (number == CALL_LIST) {
            card_answer[0] = list_asked(named->port, named);
        } else if (number == CALL_DELETE) {
            card_answer[0] = delete_named(named->port, named->name);
        } else if (number == CALL_GO_TO) {
            card_answer[0] = go_to(named->port, named);
        } else if (number == CALL_SET) {
            card_answer[0] = set_named(named->port, named);
        } else if (number == CALL_ENTRIES_FREE) {
            card_answer[0] = entries_free(named->port, named->name);
        } else if (named->flags & CARD_FOLDER) {
            card_answer[0] = make_folder(named->port, named->name);
        } else {
            card_answer[0] = open_file(named->port, named->name, named->flags);
        }
        break;
    case CALL_FORMAT:
    case CALL_UNFORMAT:
        if (!card_answers(question->port)) {
            card_answer[0] = newer ? NEWER_NOTHING_THERE : NOTHING_THERE;
        } else if (newer && !slots[question->port].known) {
            card_answer[0] = NOT_ASKED;
        } else {
            card_answer[0] = number == CALL_FORMAT ? format_card(question->port) : unformat_card(question->port);
        }
        break;
    case CALL_CLOSE:
    case CALL_FLUSH:
        card_answer[0] = BAD_FILE;
        if (file_of(asked->file)) {
            mark_closed(&files[asked->file]);
            files[asked->file].open = number == CALL_FLUSH;
            card_answer[0] = 0;
        }
        break;
    case CALL_READ:
        card_answer[0] = newer ? read_newer(asked) : read_asked(asked);
        break;
    case CALL_WRITE:
        card_answer[0] = write_asked(asked);
        break;
    case CALL_SEEK:
        card_answer[0] = seek_asked(asked);
        break;
    default:
        break;
    }
    card_answer[1] = versions[0];
    card_answer[2] = versions[1];
    if (!card_flush()) {
        card_forget();
    }
    return card_answer;
}

static struct Queue queue;
static struct Served served;

static void serve(void) {
    lib_set_queue(&queue, lib_thread_id());
    lib_register_server(&served, CARD_SERVICE, card_service, card_buffer, 0, 0, &queue);
    lib_serve_queue(&queue);
}

// The server is there once the module has started, on a thread of its own. Started as the
// ROM's XMCMAN, it's the newer protocol's.
s32 _start(s32 count, char** texts) {
    for (const char* name = count > 0 ? texts[0] : ""; *name; ++name) {
        newer |= name[0] == 'X' && name[1] == 'M' && name[2] == 'C';
    }
    const struct ThreadAsked asked = {0x02000000, 0, (u32)serve, 0x2000, 40};
    const s32 thread = lib_create_thread(&asked);
    if (thread < 0 || lib_start_thread(thread, 0) < 0) {
        return 1;
    }
    return 0;
}
