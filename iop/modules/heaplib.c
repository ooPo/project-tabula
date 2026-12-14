// HEAPLIB as a module of its own (docs/iop/pieces.md): the core's own ../heaplib.c. Its
// memory is SYSMEM's, whoever's SYSMEM that is, asked for through an import table.

#define PIECE "HEAPLIB"
#include "common.c"

void* lib_allocate(s32 way, u32 bytes, void* at); // sysmem's 4
int take_back(void* memory);                      // sysmem's 5

#include "../heaplib.c"

s32 _start(void) {
    return register_library(exports) ? 1 : 0;
}
