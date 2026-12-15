// The heap library: heaps of small pieces inside memory that sysmem lends, as a thread
// manager keeps its records in (docs/iop/heap.md). It asks only sysmem's two calls of the
// rest, so that it can be a module of its own (docs/history/milestone-4.md).
//
// A heap is a chain of stretches of sysmem's memory. Each stretch is a run of blocks, one
// after another, every block with a header of eight bytes: its size, header included, and
// a mark that says whether it's lent. A piece is lent from the top of the highest free
// block that has room, in the first stretch that has one.

#ifdef TABULA_PIECE // Built as a module of its own (modules/heaplib.c)
#include "modules/piece.h"
#else
#include "core.h"
#endif

enum {
    HEAP_MARK = 0x48454150,  // In a heap's own header
    LENT_MARK = 0x4C454E54,  // In a lent block's header, with its address folded in
    FREE_MARK = 0x46524545,
    STRETCH_HEADER = 32,
    FIRST_HEADER = 40, // The first stretch has the heap's header too
};

struct Block {
    u32 size, mark;
};

struct Stretch {
    struct Stretch* next;
    u32 bytes;         // Of sysmem's memory, the header included
    struct Block* end; // Just past the last block
    u32 unused[5];
};

struct Heap {
    u32 mark;
    u32 grows_by; // 0 for a heap that doesn't grow
    struct Stretch first;
};

static struct Block* blocks_of(struct Heap* heap, struct Stretch* stretch) {
    return (struct Block*)(stretch == &heap->first ? (u8*)heap + FIRST_HEADER : (u8*)stretch + STRETCH_HEADER);
}

static struct Block* after(struct Block* block) {
    return (struct Block*)((u8*)block + block->size);
}

static u32 lent_mark(const struct Block* block) {
    return LENT_MARK ^ (u32)block;
}

static u32 whole_blocks(u32 bytes) {
    return (bytes + 255) & ~255u;
}

void* lib_heap_create(s32 size, s32 flags) {
    const u32 usable = (u32)size & ~7u;
    if (size <= 0 || usable < FIRST_HEADER + sizeof(struct Block)) {
        return 0;
    }
    struct Heap* heap = lib_allocate(0, whole_blocks((u32)size), 0);
    if (!heap) {
        return 0;
    }
    heap->mark = HEAP_MARK;
    heap->grows_by = flags & 1 ? whole_blocks((u32)size) : 0;
    heap->first.next = 0;
    heap->first.bytes = whole_blocks((u32)size);
    struct Block* block = blocks_of(heap, &heap->first);
    block->size = usable - FIRST_HEADER;
    block->mark = FREE_MARK;
    heap->first.end = after(block);
    return heap;
}

void lib_heap_delete(struct Heap* heap) {
    if (!heap || heap->mark != HEAP_MARK) {
        return;
    }
    heap->mark = 0;
    for (struct Stretch* stretch = heap->first.next; stretch;) {
        struct Stretch* next = stretch->next;
        take_back(stretch);
        stretch = next;
    }
    take_back(heap);
}

// The highest free block of a stretch with room for `size`, header included
static struct Block* room_in(struct Heap* heap, struct Stretch* stretch, u32 size) {
    struct Block* found = 0;
    for (struct Block* block = blocks_of(heap, stretch); block < stretch->end; block = after(block)) {
        if (block->mark == FREE_MARK && block->size >= size) {
            found = block;
        }
    }
    return found;
}

void* lib_heap_allocate(struct Heap* heap, u32 bytes) {
    if (!heap || heap->mark != HEAP_MARK) {
        return 0;
    }
    const u32 size = (bytes ? (bytes + 7) & ~7u : 8) + sizeof(struct Block);
    const u32 status = interrupts_off();
    struct Block* block = 0;
    struct Stretch* last = &heap->first;
    for (struct Stretch* stretch = &heap->first; stretch && !block; stretch = stretch->next) {
        block = room_in(heap, stretch, size);
        last = stretch;
    }
    if (!block && heap->grows_by) { // A new stretch: the heap's size, or more for a big piece
        u32 more = whole_blocks(size + STRETCH_HEADER);
        more = more > heap->grows_by ? more : heap->grows_by;
        struct Stretch* stretch = lib_allocate(0, more, 0);
        if (stretch) {
            stretch->next = 0;
            stretch->bytes = more;
            block = blocks_of(heap, stretch);
            block->size = more - STRETCH_HEADER;
            block->mark = FREE_MARK;
            stretch->end = after(block);
            last->next = stretch;
        }
    }
    void* piece = 0;
    if (block) {
        if (block->size - size >= 2 * sizeof(struct Block)) { // From its top: the rest stays free
            block->size -= size;
            block = after(block);
            block->size = size;
        }
        block->mark = lent_mark(block);
        piece = block + 1;
    }
    interrupts_back(status);
    return piece;
}

// 0, -1 for what isn't a piece of the heap's that's lent, -4 for what isn't a heap
s32 lib_heap_free(struct Heap* heap, void* piece) {
    if (!heap || heap->mark != HEAP_MARK) {
        return -4;
    }
    const u32 status = interrupts_off();
    s32 answer = -1;
    for (struct Stretch* stretch = &heap->first; stretch && answer; stretch = stretch->next) {
        struct Block* before = 0;
        for (struct Block* block = blocks_of(heap, stretch); block < stretch->end; block = after(block)) {
            if ((void*)(block + 1) == piece && block->mark == lent_mark(block)) {
                block->mark = FREE_MARK;
                if (after(block) < stretch->end && after(block)->mark == FREE_MARK) {
                    block->size += after(block)->size;
                }
                if (before && before->mark == FREE_MARK) {
                    before->size += block->size;
                }
                answer = 0;
                break;
            }
            before = block;
        }
    }
    interrupts_back(status);
    return answer;
}

// How much is free, the free blocks' headers counted
s32 lib_heap_free_size(struct Heap* heap) {
    if (!heap || heap->mark != HEAP_MARK) {
        return -4;
    }
    const u32 status = interrupts_off();
    u32 total = 0;
    for (struct Stretch* stretch = &heap->first; stretch; stretch = stretch->next) {
        for (struct Block* block = blocks_of(heap, stretch); block < stretch->end; block = after(block)) {
            total += block->mark == FREE_MARK ? block->size : 0;
        }
    }
    interrupts_back(status);
    return (s32)total;
}
