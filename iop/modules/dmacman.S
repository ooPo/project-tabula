# DMACMAN as a module of its own (dmacman.c): the DMA controllers' library.

#include "piece.inc"

    PIECE   Tabula_DMA_controller, 0x0101
    .globl  exports
exports:
#include "../tables/dmacman.inc"

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END

    STATUS_CALLS
