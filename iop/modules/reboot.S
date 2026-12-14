# REBOOT as a module of its own (reboot.c): what answers a request to restart the IOP.

#include "piece.inc"

    PIECE   Tabula_restart, 0x0101

    IMPORTS sifcmd, 0x0101
    IMPORT  add_command_handler, 10
    IMPORTS_END

    STATUS_CALLS

# Goes to the ROM's start and doesn't come back
    .globl  reset
reset:
    lui     $8, 0xBFC0
    jr      $8
    nop
