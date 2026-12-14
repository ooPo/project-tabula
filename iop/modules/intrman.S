# INTRMAN as a module of its own (intrman.c): what it's known by, its library's table, the
# one call it makes of LOADCORE, and where the processor's exceptions come in.
#
# What an interrupt keeps is as Sony's was watched to keep it (docs/iop/corestart.md),
# because a thread manager that isn't Tabula's reads it and makes its own: 0x98 bytes on the
# stack of what was running. Word 0 says which registers are in it, a bit for each; words 1
# to 31 are registers 1 to 31; 32 and 33 the multiplier's two; 34 Status; 35 where to go
# back to.

    .set    noreorder
    .set    noat

    .data
    .globl  _irx_id
_irx_id:
    .word   name
    .word   0x0102
name:
    .asciz  "Tabula_interrupt_manager"

    .text
answer_nothing:                 # First, because the tool that makes the file won't have a table there
    jr      $31
    move    $2, $0

    .globl  exports
exports:
    .word   0x41C00000, 0, 0x0102
    .ascii  "intrman\0"
    .word   _start, answer_nothing, answer_nothing, answer_nothing
    .word   lib_register_handler, lib_release_handler       # 4, 5
    .word   lib_enable_line, lib_disable_line               # 6, 7
    .word   lib_interrupts_off, processor_interrupts_on     # 8, 9
    .word   not_written, not_written, not_written, not_written      # 10 to 13
    .word   invoke                                          # 14
    .word   not_written, not_written                        # 15, 16
    .word   lib_suspend_interrupts, lib_resume_interrupts   # 17, 18
    .word   not_written, not_written, not_written, not_written      # 19 to 22
    .word   lib_in_interrupt, on_interrupt_stack            # 23, 24
    .word   not_written, not_written, not_written           # 25 to 27
    .word   give_new_context, take_new_context              # 28, 29
    .word   give_should_switch, take_should_switch          # 30, 31
    .word   0

    .word   0x41E00000, 0, 0x0101
    .ascii  "loadcore"
    .globl  register_library
register_library:
    jr      $31
    addiu   $0, $0, 6
    .word   0, 0

# CpuInvokeInKmode(a function, three arguments): by a system call, as Sony's was watched to.
invoke:
    addiu   $2, $0, 0x0C
    syscall
    jr      $31
    nop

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

    .globl  status_now
status_now:
    mfc0    $2, $12
    jr      $31
    nop

# --- Where exceptions come in: the vector at 0x80000080 is made to jump here.

    .macro  KEEP number
    sw      $\number, 4 * \number($29)
    .endm

    # Puts a register back if the kept thing's first word has its bit. $27 is the kept
    # thing, $26 is used.
    .macro  BACK number
    lw      $26, 0($27)
    nop
    srl     $26, $26, \number
    andi    $26, $26, 1
    beqz    $26, 1f
    nop
    lw      $\number, 4 * \number($27)
1:
    .endm

    .globl  entry
entry:
    mfc0    $26, $13
    nop
    andi    $26, $26, 0x7C
    addiu   $27, $0, 0x20               # A system call
    beq     $26, $27, system_call
    nop
    bnez    $26, other
    nop

    # An interrupt: everything is kept
    addiu   $29, $29, -0x98
    KEEP 1
    KEEP 2
    KEEP 3
    KEEP 4
    KEEP 5
    KEEP 6
    KEEP 7
    KEEP 8
    KEEP 9
    KEEP 10
    KEEP 11
    KEEP 12
    KEEP 13
    KEEP 14
    KEEP 15
    KEEP 16
    KEEP 17
    KEEP 18
    KEEP 19
    KEEP 20
    KEEP 21
    KEEP 22
    KEEP 23
    KEEP 24
    KEEP 25
    KEEP 28
    KEEP 30
    KEEP 31
    addiu   $8, $29, 0x98
    sw      $8, 116($29)
    mfhi    $8
    mflo    $9
    sw      $8, 128($29)
    sw      $9, 132($29)
    mfc0    $8, $12
    mfc0    $9, $14
    sw      $8, 136($29)
    sw      $9, 140($29)
    lui     $8, 0xFF00                  # Said to hold all but the ones a called function keeps,
    ori     $8, $8, 0xFFFE              # until a switch is asked for
    sw      $8, 0($29)
    move    $4, $29
    la      $29, interrupt_stack_top
    jal     answer_interrupt
    addiu   $29, $29, -16
    b       resume
    nop

system_call:
    addiu   $26, $0, 0x20
    beq     $2, $26, switch
    addiu   $26, $0, 0x0C
    beq     $2, $26, invoked
    addiu   $26, $0, 4
    beq     $2, $26, with_status
    addiu   $26, $0, 0x10
    beq     $2, $26, with_status
    addiu   $26, $0, 8
    beq     $2, $26, back
    nop
    bnez    $2, other
    nop
back:
    mfc0    $26, $14
    nop
    addiu   $26, $26, 4
    jr      $26
    rfe
with_status:
    mfc0    $2, $12
    b       back
    nop

    # A function called in kernel mode, on its caller's stack
invoked:
    addiu   $29, $29, -28               # Watched: the function's stack is 0x34 below its caller's
    mfc0    $26, $14
    sw      $31, 20($29)
    sw      $26, 16($29)
    move    $25, $4
    move    $4, $5
    move    $5, $6
    jalr    $25
    move    $6, $7
    lw      $26, 16($29)
    lw      $31, 20($29)
    addiu   $29, $29, 28
    addiu   $26, $26, 4
    jr      $26
    rfe

    # A switch asked for: what a called function must keep is kept, and its two answers
switch:
    addiu   $29, $29, -0x98
    sw      $4, 8($29)                  # Watched: the first two arguments are kept as the two
    sw      $5, 12($29)                 # answer registers, so the caller says what its call
    sw      $6, 144($29)                # answers when it's gone on with; the third in word 36
    KEEP 16
    KEEP 17
    KEEP 18
    KEEP 19
    KEEP 20
    KEEP 21
    KEEP 22
    KEEP 23
    KEEP 28
    KEEP 30
    KEEP 31
    addiu   $8, $29, 0x98
    sw      $8, 116($29)
    mfc0    $8, $12
    mfc0    $9, $14
    sw      $8, 136($29)
    sw      $8, 148($29)                # Watched: word 37 held the status too
    addiu   $9, $9, 4
    sw      $9, 140($29)
    lui     $8, 0xF0FF
    ori     $8, $8, 0x000C
    sw      $8, 0($29)
    move    $4, $29
    la      $29, interrupt_stack_top
    jal     answer_switch
    addiu   $29, $29, -16

    # Goes on with what $2 points at, which may be another thread's
resume:
    move    $27, $2
    lw      $26, 0($27)
    nop
    andi    $26, $26, 0xFF00            # The multiplier's two went with the registers nobody keeps
    beqz    $26, 2f
    nop
    lw      $8, 128($27)
    lw      $9, 132($27)
    mthi    $8
    mtlo    $9
2:
    BACK 1
    BACK 2
    BACK 3
    BACK 4
    BACK 5
    BACK 6
    BACK 7
    BACK 8
    BACK 9
    BACK 10
    BACK 11
    BACK 12
    BACK 13
    BACK 14
    BACK 15
    BACK 16
    BACK 17
    BACK 18
    BACK 19
    BACK 20
    BACK 21
    BACK 22
    BACK 23
    BACK 24
    BACK 25
    BACK 28
    BACK 30
    BACK 31
    addiu   $29, $27, 0x98
    BACK 29
    lw      $26, 136($27)
    nop
    mtc0    $26, $12
    lw      $26, 140($27)
    nop
    jr      $26
    rfe

other:
    mfc0    $4, $13
    mfc0    $5, $14
    la      $29, interrupt_stack_top
    j       other_exception
    addiu   $29, $29, -16

    .bss
    .balign 16
    .globl  interrupt_stack
interrupt_stack:
    .space  0x1000
    .globl  interrupt_stack_top
interrupt_stack_top:
