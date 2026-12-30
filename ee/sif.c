// The kernel's side of SIF, the link to the IOP: a few numbers both processors read, and the
// two DMA channels, SIF1 out to the IOP (channel 6) and SIF0 back from it (channel 5).
// docs/ee-kernel/sif.md is what a console and a watched BIOS showed of the calls.
//
// What goes over the link, commands and remote calls, is a program's library's and not the
// kernel's: the kernel sends what it's given, and lets the way back run.
//
// A transfer out is a chain of the kernel's own tags: for each piece, one that sends the
// quadword after it, which holds the IOP's tag (where the piece goes there, and its size in
// words), then one that sends the piece from where the program has it. Sony's kernel adds to a
// chain that's still going. This one waits for it to end first, with interrupts off, which
// keeps nothing between calls but the last id: the IOP takes what's sent whatever the EE is
// doing, so the wait ends.

#include "kernel.h"
#include "../iop/linkcalls.h"

#define D5_CHCR REGISTER(0xB000C000)
#define D5_QWC REGISTER(0xB000C020)
#define D6_CHCR REGISTER(0xB000C400)
#define D6_QWC REGISTER(0xB000C420)
#define D6_TADR REGISTER(0xB000C430)

enum {
    CHCR_START = 0x100,
    CHCR_CHAIN = 0x184, // Chain mode, a tag's interrupt bit ends it, and going: as watched
    TAG_REFE = 0u << 28, // Send what's at the address, then end
    TAG_REF = 3u << 28,  // Send what's at the address; the next tag follows this one
    FROM_SCRATCHPAD = 0x80000000,
    // A transfer's attributes that the kernel acts on (PS2SDK's sifdma.h has the rest)
    ATTRIBUTE_INTERRUPT_IOP = 0x04, // The IOP is interrupted when the piece is in
    ATTRIBUTE_SCRATCHPAD = 0x08,    // It's sent from the scratchpad
    ATTRIBUTE_END = 0x40,           // The IOP's transfer ends with this piece
    IOP_TAG_INTERRUPT = 0x40000000,
    IOP_TAG_END = 0x80000000,
    PIECES = 32, // The most in one call
    HEAD = 7,    // The quadwords of a piece that go with the IOP's tag
    SIF_STARTED = 0x10000,
};

struct Transfer {
    u32 from, to;
    s32 size;
    u32 attributes;
};

struct Quadword {
    u32 words[4];
} __attribute__((aligned(16)));

// A piece goes to the IOP as the IOP's own tag and then the data, and the two leave in one
// run of the channel: the kernel copies the first quadwords of the data in after the tag,
// in a buffer of its own, and one of the channel's tags sends tag and data together. What's
// left of a longer piece is sent from where it is by a second tag. This is the form watched
// of the console's kernel, and on the console it's needed: with the IOP's tag sent by one
// of the channel's tags and the data by the next, the IOP took what the link last held for
// the data (docs/console.md).
//
// Both are written around the cache, since the channel reads memory, and so neither may
// share a line of the cache, 64 bytes, with anything written through it: a line that holds
// the kernel's own variable beside a tag is written back whole, tag and all, as the cache
// had it, over what was put in memory since (docs/discoveries.md). Each starts a line and
// fills whole lines.
static struct Quadword chain[PIECES * 2] __attribute__((aligned(64)));
static struct Quadword heads[PIECES][1 + HEAD] __attribute__((aligned(64)));
_Static_assert(sizeof chain % 64 == 0 && sizeof heads % 64 == 0, "whole lines of the cache");
static u32 sent;    // How many pieces have been taken, since the start
s32 last_id; // The id of the chain last started; read by the shortest way too (shortest.S)

// --- The numbers: 1 to 4 are the link's own registers, and 0x80000000 to 0x8000001F are the
// kernel's to keep for a program's library.
static u32 numbers[32];

static s64 get_reg(u64 number) {
    switch ((u32)number) {
    case 1: return (s32)MSCOM;
    case 2: return (s32)SMCOM;
    case 3: return (s32)MSFLG;
    case 4: return (s32)SMFLG;
    }
    if (((u32)number & 0x80000000) && ((u32)number & 0x7FFFFFFF) < 32) {
        return (s32)numbers[(u32)number & 31];
    }
    return 0;
}

// Each of the link's registers takes a write its own way: the EE sets bits of its flags and
// clears bits of the IOP's, and the IOP's word isn't the EE's to write.
static s64 set_reg(u64 number, u64 value) {
    switch ((u32)number) {
    case 1: MSCOM = (u32)value; return (s32)MSCOM;
    case 2: return 0;
    case 3: MSFLG = (u32)value; return (s32)MSFLG;
    case 4: SMFLG = (u32)value; return (s32)SMFLG;
    }
    if (((u32)number & 0x80000000) && ((u32)number & 0x7FFFFFFF) < 32) {
        numbers[(u32)number & 31] = (u32)value;
    }
    return 0;
}

// --- Out to the IOP

// The id says how many pieces the call gave, in its low byte, and above that how many had
// been given before.
static s64 set_dma(u64 transfers, u64 count) {
    const struct Transfer* transfer = (const struct Transfer*)(u32)transfers;
    const s32 pieces = (s32)count;
    const s32 id = (s32)(((sent & 0xFFFF) << 8) | ((u32)pieces & 0xFF));
    if (pieces <= 0) {
        return id;
    }
    if (pieces > (s32)PIECES) {
        return 0;
    }
    while (D6_CHCR & CHCR_START) {
    }

    if (colours) { // The trace: where each piece goes and its size, and a command's first words
        for (s32 i = 0; i < pieces; ++i) {
            trace(0x51000000 | (u32)i);
            trace(transfer[i].from);
            trace(transfer[i].to);
            trace((u32)transfer[i].size | transfer[i].attributes << 16);
        }
        if (!(transfer[pieces - 1].attributes & ATTRIBUTE_SCRATCHPAD)) {
            const u32* packet = (const u32*)((transfer[pieces - 1].from & 0x1FFFFFFF) | 0xA0000000);
            for (u32 i = 0; i < 6; ++i) {
                trace(packet[i]); // As memory has it
            }
            trace(((const u32*)transfer[pieces - 1].from)[2]); // And its id as the cache has it
        }
        trace(D6_CHCR);
        trace(D5_CHCR);
    }
    struct Quadword* tag = (struct Quadword*)((u32)chain | 0x20000000); // Uncached
    for (s32 i = 0; i < pieces; ++i, ++transfer) {
        const u32 quadwords = ((u32)transfer->size + 15) / 16;
        const u32 with_tag = quadwords < HEAD ? quadwords : HEAD;
        const int last = i == pieces - 1;
        u32 iop = transfer->to & 0x00FFFFFF;
        if (transfer->attributes & ATTRIBUTE_INTERRUPT_IOP) {
            iop |= IOP_TAG_INTERRUPT;
        }
        if (transfer->attributes & ATTRIBUTE_END) {
            iop |= IOP_TAG_END;
        }
        // What's copied is read as the channel would read it, from memory and not the cache:
        // a program that writes its data around the cache would be given an older copy the
        // cache still held (docs/discoveries.md)
        const struct Quadword* data = (const struct Quadword*)(
            transfer->attributes & ATTRIBUTE_SCRATCHPAD ? 0x70000000 | (transfer->from & 0x3FFF)
                                                        : (transfer->from & 0x1FFFFFFF) | 0xA0000000);
        struct Quadword* head = (struct Quadword*)((u32)heads[i] | 0x20000000);
        head[0] = (struct Quadword){{iop, quadwords * 4, 0, 0}};
        for (u32 q = 0; q < with_tag; ++q) {
            head[1 + q] = data[q];
        }
        const int more = quadwords > with_tag;
        *tag++ = (struct Quadword){{(last && !more ? TAG_REFE : TAG_REF) | (1 + with_tag),
                                    (u32)heads[i] & 0x1FFFFFFF, 0, 0}};
        if (more) {
            const u32 rest = transfer->from + with_tag * 16;
            *tag++ = (struct Quadword){{(last ? TAG_REFE : TAG_REF) | (quadwords - with_tag),
                                        transfer->attributes & ATTRIBUTE_SCRATCHPAD
                                            ? (rest & 0x3FFF) | FROM_SCRATCHPAD
                                            : rest & 0x1FFFFFFF,
                                        0, 0}};
        }
    }
    // The channel reads the chain from memory, which the compiler can't know: all of it is
    // to be written before the registers are.
    __asm__ volatile("" : : : "memory");
    D6_QWC = 0;
    D6_TADR = (u32)chain & 0x1FFFFFFF;
    D6_CHCR = CHCR_CHAIN;
    sent += (u32)pieces;
    last_id = id;
    return id;
}

// 1 for a transfer that hasn't all gone, and -1 for any that has and for an id never given.
static s64 dma_stat(u64 id) {
    return last_id != 0 && (s32)id == last_id && (D6_CHCR & CHCR_START) ? 1 : -1;
}

// --- Back from the IOP: the IOP says where each piece goes, so the channel is only let run.
static s64 set_dchain(void) {
    D5_QWC = 0;
    D5_CHCR = CHCR_CHAIN;
    return CHCR_CHAIN;
}

static s64 stop_dma(void) {
    D5_CHCR = D5_CHCR & ~(u32)CHCR_START;
    return 0;
}

// For the kernel's reboot: the IOP is asked to start again with the words EELOAD sends
// (eeload/eeload.c), its flags put down first so that the one seen after is the new IOP's.
// It's waited for, but not for ever: an IOP that doesn't answer is left behind. Interrupts
// are off, so everything is looked at and nothing waited on.
void restart_iop(void) {
    enum { WAIT = 600000000 }; // Of a loop of a few instructions: some seconds
    static u32 packet[32] __attribute__((aligned(64)));
    static const char how[] = "rom0:UDNL rom0:EELOADCNF";
    u32* out = (u32*)((u32)packet | 0x20000000); // Around the cache: the channel reads memory
    for (u32 i = 0; i < 32; ++i) {
        out[i] = 0;
    }
    out[0] = 16 + 22 * 4;
    out[2] = RESTART;
    out[4] = sizeof how;
    for (u32 i = 0; i < sizeof how; ++i) {
        ((volatile char*)&out[6])[i] = how[i];
    }
    // First, to a core of Tabula's that was handed the IOP: this restart isn't to be its own
    // again (iop/handed.h). An IOP of Sony's was watched to pass the command over.
    static u32 first[16] __attribute__((aligned(64))); // A whole line of the cache, as above
    u32* give_back = (u32*)((u32)first | 0x20000000);
    give_back[0] = 16;
    give_back[1] = 0;
    give_back[2] = 0x8000001E;
    give_back[3] = 0;
    const struct Transfer before = {(u32)first, SMCOM, 16, ATTRIBUTE_INTERRUPT_IOP | ATTRIBUTE_END};
    set_dma((u32)&before, 1);
    for (u32 i = 0; i < WAIT && (D6_CHCR & CHCR_START); ++i) {
    }
    for (volatile u32 i = 0; i < 2000000; ++i) { // The IOP takes it at an interrupt of its own
    }
    const struct Transfer transfer = {(u32)packet, SMCOM, 16 + 22 * 4,
                                      ATTRIBUTE_INTERRUPT_IOP | ATTRIBUTE_END};
    SMFLG = 0x70000;
    set_dma((u32)&transfer, 1);
    for (u32 i = 0; i < WAIT && (D6_CHCR & CHCR_START); ++i) {
    }
    for (u32 i = 0; i < WAIT && !(SMFLG & 0x40000); ++i) {
    }
}

// The numbers the kernel before this one kept, on a console (handover.h).
void keep_numbers(const u32* kept) {
    for (u32 i = 0; i < 32; ++i) {
        numbers[i] = kept[i];
    }
}

void reset_sif(void) {
    MSFLG = SIF_STARTED;
}

void set_sif_calls(void) {
    static const struct Call calls[] = {
        {0x6B, ANSWERS, SHORT, CALL(stop_dma), 0},
        {0x76, ANSWERS, SHORT, CALL(dma_stat), shortest_dma_stat},
        {0x77, ANSWERS, SHORT, CALL(set_dma), 0},
        {0x78, ANSWERS, SHORT, CALL(set_dchain), 0},
        {0x79, ANSWERS, SHORT, CALL(set_reg), 0},
        {0x7A, ANSWERS, SHORT, CALL(get_reg), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
