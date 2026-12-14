# EXCEPMAN as a module of its own (excepman.c): a library that's there by name.

#include "piece.inc"

    PIECE   Tabula_exceptions, 0x0101
    EXPORTS excepman, 0x0101
    .word   nothing, nothing, nothing, nothing
    .rept   16
    .word   not_written
    .endr
    .word   0

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END
