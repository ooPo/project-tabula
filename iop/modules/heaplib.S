# HEAPLIB as a module of its own (heaplib.c): heaps made of SYSMEM's memory.

#include "piece.inc"

    PIECE   Tabula_heaps, 0x0101
    .globl  exports
exports:
#include "../tables/heaplib.inc"

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END

    IMPORTS sysmem, 0x0101
    IMPORT  lib_allocate, 4
    IMPORT  take_back, 5
    IMPORTS_END

    STATUS_CALLS
