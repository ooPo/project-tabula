# SYSMEM as a module of its own (sysmem.c): the IOP's memory, lent in blocks.
#
# Its library's table is the first thing in its code, because that's where whoever is in
# LOADCORE's place is told to find it (docs/iop/corestart.md): nobody has a list of
# libraries yet when SYSMEM starts. Sony's table was watched to have twelve calls after the
# four every library has. 14 and 15 are the kernel's printing and its setting, by PS2SDK's
# public names: here they print nothing.

#include "piece.inc"

    .data
    .globl  _irx_id
_irx_id:
    .word   1f
    .word   0x0101
1:  .asciz  "Tabula_memory"

    .text
    EXPORTS sysmem, 0x0101
    .word   nothing, nothing, nothing, nothing
    .word   lib_allocate, take_back                 # 4, 5
    .word   lib_memory_size                         # 6
    .word   lib_memory_largest                      # 7
    .word   lib_memory_free                         # 8
    .word   lib_block_start, lib_block_size         # 9, 10
    .word   not_written, not_written, not_written   # 11 to 13
    .word   nothing, nothing                        # 14, 15
    .word   0

    .globl  nothing
nothing:
    jr      $31
    move    $2, $0

    STATUS_CALLS
