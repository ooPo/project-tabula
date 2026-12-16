# EXCEPMAN as a module of its own (excepman.c): its library's table, and where the
# processor's exceptions come in.

#include "piece.inc"

    PIECE   Tabula_exceptions, 0x0102
    EXPORTS excepman, 0x0102
    .word   _start, nothing, nothing, not_written
    .word   lib_exception_handler, lib_exception_handler_at           # 4, 5
    .word   lib_exception_handler_for_any                             # 6
    .word   lib_release_exception_handler                             # 7
    .word   lib_release_exception_handler_for_any                     # 8
    .word   0

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END

    STATUS_CALLS

# Where the vector jumps, with register 26 already kept at 0x410. The rest of what a
# handler finds is kept and the exception's first handler entered, as Sony's was watched
# to (docs/iop/excepman.md); the core's own start.S has the same steps.
    .globl  entry
entry:
    sw      $1, 0x400($0)
    mfc0    $1, $14
    mfc0    $26, $12
    sw      $1, 0x404($0)
    mfc0    $1, $13
    sw      $26, 0x408($0)
    lui     $26, %hi(first_code)
    sw      $1, 0x40C($0)
    andi    $1, $1, 0x3C
    addu    $26, $26, $1
    lw      $26, %lo(first_code)($26)
    nop
    jr      $26
    nop

# After the last handler: nothing took it
    .globl  own_entry
own_entry:
    lw      $4, 0x40C($0)
    lw      $5, 0x404($0)
    j       unhandled
    nop
