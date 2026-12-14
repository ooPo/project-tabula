// SECRMAN as a module of its own (docs/iop/pieces.md, docs/iop/secrman.md): the core's own
// ../secrman.c, for the emulator only. It answers yes to every card with nothing computed
// and nothing sent; an image for a console is made without this file, and Sony's stays.

#define PIECE "SECRMAN"
#include "common.c"

static s32 taken;
static void add_library(const u32* table) {
    taken = register_library(table);
}

#include "../secrman.c"

s32 _start(void) {
    set_secrman();
    return taken ? 1 : 0;
}
