// EXCEPMAN as a module of its own (docs/iop/pieces.md): the core's own ../excepman.c, and
// the processor's vector, which is this module's as it is Sony's. The interrupt manager
// registers its handlers here like any module (modules/intrman.c), so an exception nobody
// takes ends at `unhandled`.

#define PIECE "EXCEPMAN"
#include "common.c"
#define stop(why) stop(why, 0, 0)
#include "../excepman.c"
#undef stop

void entry(void);

// Reached from `own_entry` (excepman.S), after every handler has passed the exception on
void unhandled(u32 cause, u32 at) {
    stop("an exception no handler took: cause and place", cause, at);
}

s32 _start(void) {
    if (register_library(exports)) {
        return 1;
    }
    set_exceptions();
    // The vector: register 26 kept, and a jump to `entry`
    volatile u32* vector = (volatile u32*)0x80000080;
    vector[0] = 0xAC1A0410; // sw $26, 0x410($0)
    vector[1] = 0x08000000 | ((u32)entry >> 2 & 0x03FFFFFF);
    vector[2] = 0;
    vector[3] = 0;
    return 0;
}
