# VBLANK as a module of its own (vblank.c): the vertical blank's handlers and waits.

#include "piece.inc"

    PIECE   Tabula_vertical_blank, 0x0101
    .globl  exports
exports:
#include "../tables/vblank.inc"

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END

    IMPORTS intrman, 0x0102
    IMPORT  lib_register_handler, 4
    IMPORT  lib_enable_line, 6
    IMPORTS_END

# The flag the waits wait on is the thread manager's, whoever's that is. It's only ever set
# from the lines' handler, so the call that sets it is the one for handlers.
    IMPORTS thbase, 0x0101
    IMPORT  lib_system_flag, 41
    IMPORTS_END

    IMPORTS thevent, 0x0101
    IMPORT  lib_create_flag, 4
    IMPORT  set_flag_from_a_thread, 6
    IMPORT  lib_set_flag, 7
    IMPORT  lib_clear_flag, 8
    IMPORT  lib_wait_flag, 10
    IMPORTS_END

    STATUS_CALLS
