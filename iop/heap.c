// The memory the core lends: to the EE's programs through the heap's service, and to itself.
// Pieces lie one after another from 0x00020000 up, each with its size and whether it's lent
// kept in the eight bytes before it. The first free one that's big enough is lent, split if
// it's much bigger, and a piece taken back joins a free one after it.

#include "core.h"

enum { HEAP_START = 0x80020000, LENT = 1 };
static u32 HEAP_END; // 0x801F0000, or less while a restart's image is kept above it

struct Piece {
    u32 size; // Of what follows this header, a multiple of 16
    u32 state;
};

#define NEXT(piece) ((struct Piece*)((u8*)((piece) + 1) + (piece)->size))

void set_heap(u32 end) {
    HEAP_END = end;
    struct Piece* first = (struct Piece*)HEAP_START;
    first->size = HEAP_END - HEAP_START - sizeof *first;
    first->state = 0;
}

void* lend(u32 bytes) {
    bytes = (bytes + 8 + 15) & ~15u; // So that the next piece's memory is also on 16 bytes
    bytes -= 8;
    for (struct Piece* piece = (struct Piece*)HEAP_START; (u32)piece < HEAP_END;
         piece = NEXT(piece)) {
        if (piece->state == LENT || piece->size < bytes) {
            continue;
        }
        if (piece->size >= bytes + 64) {
            struct Piece* rest = (struct Piece*)((u8*)(piece + 1) + bytes);
            rest->size = piece->size - bytes - sizeof *rest;
            rest->state = 0;
            piece->size = bytes;
        }
        piece->state = LENT;
        return piece + 1;
    }
    return 0;
}

int take_back(void* memory) {
    struct Piece* piece = (struct Piece*)(((u32)memory & 0x1FFFFFFF) | 0x80000000) - 1;
    if ((u32)piece < HEAP_START || (u32)piece >= HEAP_END || piece->state != LENT) {
        return -1;
    }
    piece->state = 0;
    // Free pieces that lie together become one, here and before it
    for (struct Piece* each = (struct Piece*)HEAP_START; (u32)each < HEAP_END;
         each = NEXT(each)) {
        while (each->state == 0 && (u32)NEXT(each) < HEAP_END && NEXT(each)->state == 0) {
            each->size += sizeof *each + NEXT(each)->size;
        }
    }
    return 0;
}

// What's above the end becomes a free piece, up to a new end.
void heap_grows_to(u32 end) {
    const u32 status = interrupts_off();
    if (end >= HEAP_END + 64) {
        struct Piece* more = (struct Piece*)HEAP_END;
        more->size = end - HEAP_END - sizeof *more;
        more->state = LENT;
        HEAP_END = end;
        take_back(more + 1);
    }
    interrupts_back(status);
}

u32 heap_free(void) {
    u32 total = 0;
    for (struct Piece* piece = (struct Piece*)HEAP_START; (u32)piece < HEAP_END;
         piece = NEXT(piece)) {
        if (piece->state != LENT) {
            total += piece->size;
        }
    }
    return total;
}

// sysmem's: how much memory the IOP has, and how much of it is free.
u32 lib_memory_size(void) {
    return 0x00200000;
}

u32 lib_memory_free(void) {
    return heap_free();
}
