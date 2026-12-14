// SYSMEM as a module of its own (docs/iop/pieces.md): the core's own ../heap.c, over all of
// memory, for a game whose image brings a LOADCORE and no SYSMEM. The starter starts it
// first, with the size of memory and a record of the module, and what it answers is where
// the next module is loaded (docs/iop/corestart.md).

#define PIECE "SYSMEM"
#define HEAP_START 0u
#include "common.c"
#include "../heap.c"

// Watched in LOADCORE's place under Sony's: at that moment the memory manager held one
// block as taken, from the bottom of memory to its own end, and everything above as free.
// Whoever is in LOADCORE's place takes its own memory itself. Sony's answered 256 bytes
// above its block; this answers the block's end.
u32 _start(u32 size, const u32* record) {
    memory_size = size;
    set_heap(size);
    const u32 end = record[6] + record[7] + record[8] + record[9]; // Its code's start and three sizes
    const u32 taken = (end + BLOCK - 1) / BLOCK * BLOCK;
    lib_allocate(2, taken, 0);
    return taken;
}
