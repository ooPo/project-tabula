// What a program on the EE and the card's module say to each other (docs/iop/card.md): the
// server's number, the calls' numbers, what's sent with them, and the answers. The module
// (mcman.c) and Tabula's first program (osdsys/history.c, screens.c) both go by this.
// Whoever includes it has u8, u32 and s32 already.
//
// The numbers are the newer protocol's, which is the one Sony's OSDSYS was seen to use. The
// older's are the module's alone, as is the table that pairs them.

#pragma once

enum {
    CARD_SERVICE = 0x80000400,

    CARD_THERE = 0x01, // What's in a slot
    CARD_OPEN = 0x02,  // And making a folder, by a flag
    CARD_CLOSE = 0x03,
    CARD_SEEK = 0x04,
    CARD_READ = 0x05,
    CARD_WRITE = 0x06,
    CARD_FLUSH = 0x0A,
    CARD_GO_TO = 0x0C,
    CARD_LIST = 0x0D,
    CARD_SET = 0x0E,
    CARD_DELETE = 0x0F,
    CARD_FORMAT = 0x10,
    CARD_UNFORMAT = 0x11,
    CARD_ENTRIES_FREE = 0x12,
    CARD_START = 0xFE,

    // An open's flags
    CARD_READING = 1,
    CARD_WRITING = 2,
    CARD_FOLDER = 0x40,
    CARD_MAKING = 0x200,

    // Which of an entry's things CARD_SET sets
    SET_MADE = 1,
    SET_CHANGED = 2,
    SET_MODE = 4,
    SET_NAME = 0x10, // The newer protocol's only

    // The answers below 0
    NEW_CARD = -1,
    NOT_FORMATTED = -2,
    NO_ROOM = -3,   // A full card
    NOT_FOUND = -4, // And a folder that's there already, made again
    BAD_FILE = -5,
    NOT_WRITTEN = -5,
    NOT_EMPTY = -6,
    TOO_MANY = -7,  // Every file's number in use: three may be open at once
    NOTHING_THERE = -11,
    NEWER_NOTHING_THERE = -12, // The newer protocol's, for all but the question what's there
    NOT_ASKED = -14,           // The newer protocol's: formatting a card not asked about since it changed
};

struct CardAsked { // A call on an open file: its number and what's to be done with it
    s32 file;
    u32 port, slot;
    s32 size, offset, origin;
    u32 memory, answer_at;
    u8 first[16]; // A write's first bytes, when its memory doesn't start on sixteen
};

struct CardNamed { // A call with a name: the name and what's to be done with it
    u32 port, slot, flags;
    s32 most;
    u32 answer_at;
    char name[1024];
    u32 pad[3];
};

_Static_assert(sizeof(struct CardAsked) == 0x30, "a call on an open file sends 0x30 bytes");
_Static_assert(sizeof(struct CardNamed) == 0x420, "a call with a name sends 0x420 bytes");
