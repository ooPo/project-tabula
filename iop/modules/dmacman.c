// DMACMAN as a module of its own (docs/iop/pieces.md): the core's own ../dmac.c, and a start.

#define PIECE "DMACMAN"
#include "common.c"
#include "../dmac.c"

// Watched: once Sony's has started, both controllers' words of priorities read 0x07777777,
// every channel at the lowest and none of them on (scripts/core-watch --case AFTER-DMACMAN).
s32 _start(void) {
    if (register_library(exports)) {
        return 1;
    }
    lib_dma_set_bits(0x07777777);
    lib_dma_set_bits_2(0x07777777);
    return 0;
}
