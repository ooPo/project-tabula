// The memory the core lends: to the EE's programs through the heap's service, to modules
// through sysmem's calls, and to itself. It's lent in blocks of 256 bytes from 0x00020000
// up, as Sony's was watched to lend it (docs/iop/memory.md): what's asked for is rounded up
// to whole blocks, and nothing is kept in the memory itself. What's lent is a list of
// stretches, in the order they lie.

#include "core.h"

// Addresses are the plain ones, 0x00020000 up, not the kernel's 0x80020000: Sony's was
// watched to give a module its memory, its own place and its stack that way.
enum { HEAP_START = 0x00020000, BLOCK = 256, STRETCHES = 256 };
static u32 HEAP_END; // 0x001F0000, or less while a restart's image is kept above it

static struct Stretch {
    u16 first, blocks;
} lent[STRETCHES];
static u32 lent_count;

static u32 blocks_in_all(void) {
    return (HEAP_END - HEAP_START) / BLOCK;
}

void set_heap(u32 end) {
    HEAP_END = end & 0x1FFFFFFF;
    lent_count = 0;
}

// The free blocks before the stretch at `index`, or after the last when it's the count:
// where they start and how many.
static u32 gap(u32 index, u32* first) {
    *first = index ? (u32)lent[index - 1].first + lent[index - 1].blocks : 0u;
    return (index < lent_count ? lent[index].first : blocks_in_all()) - *first;
}

static void* take(u32 index, u32 first, u32 blocks) {
    if (lent_count == STRETCHES) {
        return 0;
    }
    for (u32 i = lent_count++; i > index; --i) {
        lent[i] = lent[i - 1];
    }
    lent[index] = (struct Stretch){(u16)first, (u16)blocks};
    return (void*)(HEAP_START + first * BLOCK);
}

// sysmem's AllocSysMemory: from the bottom (0), from the top (1) or at an address (2). 0
// when there isn't that much, when nothing is asked for and for any other way.
void* lib_allocate(s32 way, u32 bytes, void* at) {
    const u32 blocks = (bytes + BLOCK - 1) / BLOCK;
    if (!blocks || blocks > blocks_in_all() || way < 0 || way > 2) {
        return 0;
    }
    void* got = 0;
    const u32 status = interrupts_off();
    const u32 wanted = (((u32)at & 0x1FFFFFFF) - HEAP_START) / BLOCK;
    for (u32 n = 0; n <= lent_count && !got; ++n) {
        const u32 index = way == 1 ? lent_count - n : n;
        u32 first;
        const u32 free = gap(index, &first);
        if (way == 2) {
            if (wanted >= first && wanted + blocks <= first + free) {
                got = take(index, wanted, blocks);
            }
        } else if (free >= blocks) {
            got = take(index, way == 1 ? first + free - blocks : first, blocks);
        }
    }
    interrupts_back(status);
    return got;
}

void* lend(u32 bytes) {
    return lib_allocate(0, bytes, 0);
}

// Takes back what was lent at exactly this address: -1 for anything else.
int take_back(void* memory) {
    const u32 address = (u32)memory & 0x1FFFFFFF;
    const u32 status = interrupts_off();
    int result = -1;
    for (u32 i = 0; i < lent_count; ++i) {
        if ((u32)HEAP_START + lent[i].first * BLOCK == address) {
            for (--lent_count; i < lent_count; ++i) {
                lent[i] = lent[i + 1];
            }
            result = 0;
            break;
        }
    }
    interrupts_back(status);
    return result;
}

// What's above the end is free too, up to a new end.
void heap_grows_to(u32 end) {
    const u32 status = interrupts_off();
    if ((end & 0x1FFFFFFF) > HEAP_END) {
        HEAP_END = end & 0x1FFFFFFF;
    }
    interrupts_back(status);
}

u32 heap_free(void) {
    u32 total = blocks_in_all();
    for (u32 i = 0; i < lent_count; ++i) {
        total -= lent[i].blocks;
    }
    return total * BLOCK;
}

// sysmem's: how much memory the IOP has, how much of it is free, and the largest free
// stretch.
u32 lib_memory_size(void) {
    return 0x00200000;
}

u32 lib_memory_free(void) {
    return heap_free();
}

u32 lib_memory_largest(void) {
    u32 largest = 0;
    const u32 status = interrupts_off();
    for (u32 index = 0; index <= lent_count; ++index) {
        u32 first;
        const u32 free = gap(index, &first);
        largest = free > largest ? free : largest;
    }
    interrupts_back(status);
    return largest * BLOCK;
}
