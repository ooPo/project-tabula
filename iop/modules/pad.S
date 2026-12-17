# The controllers' module for Tabula's own first program (pad.c): the ROM's OSDPAD.

#include "piece.inc"

    PIECE   Tabula_pad, 0x0101

    IMPORTS thbase, 0x0101
    IMPORT  lib_create_thread, 4
    IMPORT  lib_start_thread, 6
    IMPORT  lib_thread_id, 20
    IMPORTS_END

    IMPORTS sifcmd, 0x0101
    IMPORT  lib_register_server, 17
    IMPORT  lib_set_queue, 19
    IMPORT  lib_serve_queue, 22
    IMPORTS_END

    IMPORTS sio2man, 0x0101
    IMPORT  lib_sio2_take, 23
    IMPORT  lib_sio2_transfer, 25
    IMPORTS_END

    STATUS_CALLS
