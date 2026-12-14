// EXCEPMAN as a module of its own (docs/iop/pieces.md): there by name, for a module
// that asks for the library to find it. No module of a game's calls it in the census, and
// a call stops the IOP with a line that says from where.

#define PIECE "EXCEPMAN"
#include "common.c"

s32 _start(void) {
    return register_library(exports) ? 1 : 0;
}
