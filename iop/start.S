# Where the IOP's core starts, and where its interrupts come in. The reset copies the core to
# 0x80001000 and jumps here. Everything is an R3000's: a loaded value arrives an instruction
# late, and `rfe` goes in the delay slot of the jump back.

    .set noreorder
    .set noat
    .section .start, "ax"
    .globl _start
_start:
    lui     $29, %hi(stack_top)
    addiu   $29, $29, %lo(stack_top)
    lui     $8, %hi(_bss_start)
    addiu   $8, $8, %lo(_bss_start)
    lui     $9, %hi(_bss_end)
    addiu   $9, $9, %lo(_bss_end)
1:  beq     $8, $9, 2f
    nop
    sw      $0, 0($8)
    b       1b
    addiu   $8, $8, 4
2:  lui     $8, %hi(vector)             # The processor's vector, 0x80000080, gets a jump here
    addiu   $8, $8, %lo(vector)
    lui     $9, 0x8000
    lw      $10, 0($8)
    lw      $11, 4($8)
    lw      $12, 8($8)
    lw      $13, 12($8)
    sw      $10, 0x80($9)
    sw      $11, 0x84($9)
    sw      $12, 0x88($9)
    sw      $13, 0x8C($9)
    mtc0    $0, $12                     # Interrupts off, and the vectors in RAM
    jal     main
    nop
3:  b       3b
    nop

vector:
    lui     $26, %hi(entry)
    addiu   $26, $26, %lo(entry)
    jr      $26
    nop

# An exception: every register a C function may change is kept on the stack that was in use,
# and `interrupt` is told the cause.
    .text
entry:
    addiu   $29, $29, -112
    sw      $1, 16($29)
    sw      $2, 20($29)
    sw      $3, 24($29)
    sw      $4, 28($29)
    sw      $5, 32($29)
    sw      $6, 36($29)
    sw      $7, 40($29)
    sw      $8, 44($29)
    sw      $9, 48($29)
    sw      $10, 52($29)
    sw      $11, 56($29)
    sw      $12, 60($29)
    sw      $13, 64($29)
    sw      $14, 68($29)
    sw      $15, 72($29)
    sw      $24, 76($29)
    sw      $25, 80($29)
    sw      $31, 84($29)
    mfhi    $8
    mflo    $9
    sw      $8, 88($29)
    sw      $9, 92($29)
    mfc0    $4, $13
    mfc0    $5, $14
    nop
    jal     interrupt
    sw      $5, 96($29)
    lw      $8, 88($29)
    lw      $9, 92($29)
    mthi    $8
    mtlo    $9
    lw      $1, 16($29)
    lw      $2, 20($29)
    lw      $3, 24($29)
    lw      $4, 28($29)
    lw      $5, 32($29)
    lw      $6, 36($29)
    lw      $7, 40($29)
    lw      $8, 44($29)
    lw      $9, 48($29)
    lw      $10, 52($29)
    lw      $11, 56($29)
    lw      $12, 60($29)
    lw      $13, 64($29)
    lw      $14, 68($29)
    lw      $15, 72($29)
    lw      $24, 76($29)
    lw      $25, 80($29)
    lw      $31, 84($29)
    lw      $26, 96($29)
    addiu   $29, $29, 112
    jr      $26
    rfe

# Status's low bit lets interrupts in, and bit 10 is the one line they come by.
    .globl interrupts_off
interrupts_off:
    mfc0    $2, $12
    nop
    addiu   $8, $0, -2
    and     $8, $2, $8
    mtc0    $8, $12
    jr      $31
    nop

    .globl interrupts_back
interrupts_back:
    mtc0    $4, $12
    jr      $31
    nop

    .globl interrupts_on
interrupts_on:
    addiu   $8, $0, 0x401
    mtc0    $8, $12
    jr      $31
    nop

    .bss
    .balign 16
    .space  0x2000
stack_top:
