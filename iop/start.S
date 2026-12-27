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

# Copies the core in afresh and enters it, for a restart where the reset's address isn't the
# core's (handed.h): again_copy(from, bytes). It's put outside the core before it's run (notes.h),
# so it goes by nothing but its own place.
    .globl  again_copy
    .globl  again_copy_end
again_copy:
    lui     $8, 0x8000
    ori     $8, $8, 0x1000
    addu    $10, $8, $0
1:  blez    $5, 2f
    nop
    lw      $9, 0($4)
    addiu   $4, $4, 4
    sw      $9, 0($8)
    addiu   $8, $8, 4
    b       1b
    addiu   $5, $5, -4
2:  jr      $10
    nop
again_copy_end:

vector:                                 # Register 26 is kept before it's used: see `entry`
    sw      $26, 0x410($0)
    j       entry
    nop
    nop

# An exception: an interrupt, or a thread giving way by a system call. Every register is kept
# on the stack of what was running, in a frame of 160 bytes: 16 for a called function's use,
# registers 1 to 31 from 16 up, then HI at 140, LO at 144, where to go back to at 148 and
# Status at 152. `interrupt` runs on a stack of its own, is told the cause and the frame, and
# answers the frame to come back by, which is another thread's when it's another's turn
# (thread.c). A new thread is begun by a frame made for it.
#
# Before that, a module's handlers have their turn (excepman.c), entered as Sony's were
# watched to enter one: register 1 is kept at 0x400, where it trapped at 0x404, Status at
# 0x408, the cause at 0x40C and register 26 at 0x410, register 26 has the handler's own
# address, and every other register is as it was. A handler that leaves the exception to
# the next jumps there, and the last of them is `own_entry`.
    .text
    .set    noat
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
    .globl  own_entry
own_entry:
    lw      $1, 0x400($0)
    addiu   $29, $29, -160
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
    sw      $16, 76($29)
    sw      $17, 80($29)
    sw      $18, 84($29)
    sw      $19, 88($29)
    sw      $20, 92($29)
    sw      $21, 96($29)
    sw      $22, 100($29)
    sw      $23, 104($29)
    sw      $24, 108($29)
    sw      $25, 112($29)
    sw      $28, 124($29)
    sw      $30, 132($29)
    sw      $31, 136($29)
    mfhi    $8
    mflo    $9
    sw      $8, 140($29)
    sw      $9, 144($29)
    mfc0    $8, $14
    mfc0    $9, $12
    mfc0    $4, $13
    sw      $8, 148($29)
    sw      $9, 152($29)
    move    $5, $29
    lui     $29, %hi(interrupt_stack_top)
    jal     interrupt
    addiu   $29, $29, %lo(interrupt_stack_top)
    move    $29, $2
    lw      $8, 140($29)
    lw      $9, 144($29)
    mthi    $8
    mtlo    $9
    lw      $8, 152($29)
    lw      $26, 148($29)
    mtc0    $8, $12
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
    lw      $16, 76($29)
    lw      $17, 80($29)
    lw      $18, 84($29)
    lw      $19, 88($29)
    lw      $20, 92($29)
    lw      $21, 96($29)
    lw      $22, 100($29)
    lw      $23, 104($29)
    lw      $24, 108($29)
    lw      $25, 112($29)
    lw      $28, 124($29)
    lw      $30, 132($29)
    lw      $31, 136($29)
    addiu   $29, $29, 160
    jr      $26
    rfe

# Gives way: the scheduler is asked who runs, and this returns when it's this thread again.
    .globl give_way
give_way:
    syscall
    jr      $31
    nop

# Where a new thread begins: its function is in $8 and its argument already in $4, by the
# frame made for it. When the function returns, the thread has ended.
    .globl thread_begins
thread_begins:
    jalr    $8
    nop
    j       thread_ended
    nop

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
    .space  0x1000
interrupt_stack_top:
