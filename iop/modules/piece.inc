# What every piece's assembly starts with (docs/iop/pieces.md): what the module is known by,
# its library's table and its import tables, as LOADCORE reads them.

    .set    noreorder
    .set    noat

# What it's known by, and the start of its code. Two instructions nothing reaches come
# first, because the tool that makes the file won't have a table or a name that other
# files use at the very start.
    .macro  PIECE name, version
    .data
    .globl  _irx_id
_irx_id:
    .word   1f
    .word   \version
1:  .asciz  "\name"
    .text
    nop
    nop
    .globl  nothing
nothing:
    jr      $31
    move    $2, $0
    .endm

# A library that's there by name, with the four functions every library has
    .macro  EXPORTS name, version
    .globl  exports
exports:
    .word   0x41C00000, 0, \version
1:  .ascii  "\name"
    .fill   8 - (. - 1b), 1, 0
    .endm

# The calls a piece makes of another library: IMPORTS, an IMPORT for each, IMPORTS_END
    .macro  IMPORTS name, version
    .word   0x41E00000, 0, \version
1:  .ascii  "\name"
    .fill   8 - (. - 1b), 1, 0
    .endm

    .macro  IMPORT label, number
    .globl  \label
\label:
    jr      $31
    addiu   $0, $0, \number
    .endm

    .macro  IMPORTS_END
    .word   0, 0
    .endm

# u32 interrupts_off(void), void interrupts_back(u32): the processor's own switch
    .macro  STATUS_CALLS
    .globl  interrupts_off
interrupts_off:
    mfc0    $2, $12
    nop
    addiu   $8, $0, -2
    and     $8, $2, $8
    mtc0    $8, $12
    jr      $31
    nop

    .globl  interrupts_back
interrupts_back:
    mtc0    $4, $12
    jr      $31
    nop
    .endm
