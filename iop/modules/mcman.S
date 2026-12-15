# The memory cards' module (mcman.c): the ROM's MCMAN in the image that stands alone.

#include "piece.inc"

    PIECE   Tabula_cards, 0x0101

    IMPORTS thbase, 0x0101
    IMPORT  lib_create_thread, 4
    IMPORT  lib_start_thread, 6
    IMPORT  lib_thread_id, 20
    IMPORTS_END

    IMPORTS sifcmd, 0x0101
    IMPORT  lib_register_server, 17
    IMPORT  lib_set_queue, 19
    IMPORT  lib_serve_queue, 22
    IMPORT  lib_fetch, 23
    IMPORTS_END

    IMPORTS sifman, 0x0101
    IMPORT  lib_sif_send, 7
    IMPORT  lib_sif_sent, 8
    IMPORTS_END

    IMPORTS sio2man, 0x0101
    IMPORT  lib_sio2_take, 23
    IMPORT  lib_sio2_transfer, 25
    IMPORTS_END

    IMPORTS cdvdman, 0x0101
    IMPORT  lib_cd_s_command, 29
    IMPORTS_END

    STATUS_CALLS
