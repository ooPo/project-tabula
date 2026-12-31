# The kernel's way in and out. Every exception comes here: the registers are kept, the C in
# syscall.c decides what's done, and the registers it names are given back.
#
# A thread's registers are kept in the thread itself, and the kernel's stack is used from its
# top. An exception that comes while the kernel is answering another, a system call made by
# a program's own function that the kernel called, keeps its registers on the stack it finds.

#include "kernel.h"

    .set noreorder
    .set noat

# What goes at each vector: a jump here. $k0 and $k1 are the kernel's to use.
    .section .rodata
    .globl  vector_stub
    .align  2
vector_stub:
    nop                             # Two that do nothing first, as PS2SDK's own handlers
    nop                             # begin: the processor is said to pass over them at times
    j       vector_entry            # In the same 256 MB as every vector, so the jump
    nop                             # holds wherever the six words are put
    nop
    nop

# Every exception comes here first, and goes on to the handler its cause has in
# `vector_handlers`: the kernel's own, below, unless a program has put one of its own there
# with SetVTLBRefillHandler or SetVCommonHandler. A program's is entered as the processor left
# things, in kernel mode with the exception level set and every register the program's but
# $k0 and $k1, and returns with `eret` itself (docs/ee-kernel/vhandlers.md).
    .text
    .align  3
    .globl  vector_entry
vector_entry:
    mfc0    $26, $13
    andi    $26, $26, 0x7C
    lui     $27, %hi(vector_handlers)
    addu    $27, $27, $26
    lw      $26, %lo(vector_handlers)($27)
    jr      $26
    nop

    .data
    .align  2
    .globl  vector_handlers
vector_handlers:
    .word   interrupt_entry         # Cause 0: an interrupt
    .rept   31
    .word   exception_entry
    .endr

    .globl  line_handlers
line_handlers:
    .rept   8
    .word   0
    .endr

# Where an interrupt goes once a program has given a function for one of the processor's
# lines with SetVInterruptHandler: to the program's, for a line that waits, is allowed and has
# one, and to the kernel's own otherwise. The lines the hardware has are 2, every interrupt's,
# 3, the DMA channels', and 7, the processor's timer.
    .text
    .align  3
    .globl  interrupt_by_line
interrupt_by_line:
    mfc0    $26, $13
    mfc0    $27, $12
    and     $26, $26, $27
    .irp    line, 2, 3, 7
    andi    $27, $26, 0x100 << \line
    beqz    $27, 1f
    lui     $27, %hi(line_handlers + 4 * \line)
    lw      $27, %lo(line_handlers + 4 * \line)($27)
    bnez    $27, 2f
    nop
1:
    .endr
    j       interrupt_checked
    nop
2:
    jr      $27
    nop

# What neither way in has kept by the time it's known that everything is wanted: the second
# halves of HI and LO, the shift amount, where the exception came from and the status, and
# the FPU's. `past` is 4 to keep the address after a system call's and 0 for the address
# itself.
    .macro  KEEP_THE_REST past
    mfhi1   $8
    sd      $8, CONTEXT_HI1($26)
    mflo1   $8
    sd      $8, CONTEXT_LO1($26)
    mfsa    $8
    sw      $8, CONTEXT_SA($26)
    mfc0    $8, $14
    .if     \past
    addiu   $8, $8, \past
    .endif
    sw      $8, CONTEXT_EPC($26)
    mfc0    $8, $12
    sw      $8, CONTEXT_STATUS($26)
    cfc1    $8, $31
    sw      $8, CONTEXT_FCR31($26)
    .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    swc1    $f\n, (CONTEXT_FPR + \n * 4)($26)
    .endr
    mtc1    $0, $f0                 # The accumulator has no move of its own:
    madd.s  $f1, $f0, $f0           # it plus nothing is it
    swc1    $f1, CONTEXT_ACC($26)
    lwc1    $f0, (CONTEXT_FPR + 0)($26) # And the two that took are as they were: a handler's
    lwc1    $f1, (CONTEXT_FPR + 4)($26) # way back by the long way never puts them back
    .endm

    .text
    .align  3
    .globl  exception_entry
exception_entry:
    # The short way, for a system call whose row says it needs no more (kernel.h's Call;
    # the table here is filled from the rows)
    # (`fast_calls`, syscall.c): its function is called as it stands, on the kernel's stack,
    # with only the registers a C function may change kept, and they're put back as they
    # were but for the answer in $v0's low half. They're kept where the long way keeps a
    # thread's, in the thread, so that a change of thread has only the rest to keep. A console's kernel was seen to give back
    # every register across a call (docs/ee-kernel/speed.md), and so does this: what a C
    # function doesn't change is never touched. If the call has made another thread the one
    # to run, the rest of the thread's registers are kept and the way out is joined with
    # the other thread's, without making the call again.
    # A call from a handler, or in a handler's form, never changes threads: that waits for
    # the interrupt's end or the next call that does, as on the long way.
    mfc0    $26, $13
    bltz    $26, 9f                 # In a branch's delay slot: the long way
    andi    $27, $26, 0x7C
    addiu   $27, $27, -32
    bnez    $27, 9f                 # Not a system call
    sra     $27, $3, 31
    xor     $26, $3, $27            # A negative number, a handler's form of a call, is
    subu    $26, $26, $27           # the same function
    sltiu   $27, $26, 512           # SYSTEM_CALLS
    beqz    $27, 9f
    sll     $26, $26, 2
    lui     $27, %hi(fast_calls)
    addu    $27, $27, $26
    lw      $26, %lo(fast_calls)($27)
    lui     $27, %hi(nesting)
    bgez    $26, 7f                 # Not on the short way, or one for the shortest
    lw      $27, %lo(nesting)($27)
    .globl  short_way
short_way:
    bnez    $27, 1f
    lui     $27, %hi(current_context)
    lw      $27, %lo(current_context)($27) # A thread's: where the thread's are kept, and
    sq      $29, (29 * 16)($27)     # the kernel's stack from its top
    lui     $29, %hi(_stack_top - 32)
    b       2f
    addiu   $29, $29, %lo(_stack_top - 32)
1:  addiu   $27, $29, -CONTEXT_FPR  # From a handler: under where its stack is
    sq      $29, (29 * 16)($27)
    move    $29, $27
2:  sq      $16, (16 * 16)($27)     # $s0 says where they're kept, across the function
    move    $16, $27
    sq      $1, (1 * 16)($16)
    sq      $2, (2 * 16)($16)
    sq      $3, (3 * 16)($16)
    sq      $4, (4 * 16)($16)
    sq      $5, (5 * 16)($16)
    sq      $6, (6 * 16)($16)
    sq      $7, (7 * 16)($16)
    sq      $8, (8 * 16)($16)
    sq      $9, (9 * 16)($16)
    sq      $10, (10 * 16)($16)
    sq      $11, (11 * 16)($16)
    sq      $12, (12 * 16)($16)
    sq      $13, (13 * 16)($16)
    sq      $14, (14 * 16)($16)
    sq      $15, (15 * 16)($16)
    sq      $24, (24 * 16)($16)
    sq      $25, (25 * 16)($16)
    sq      $31, (31 * 16)($16)
    mfhi    $24
    mflo    $25
    sd      $24, CONTEXT_HI($16)
    sd      $25, CONTEXT_LO($16)
    lui     $24, %hi(nesting)
    lw      $25, %lo(nesting)($24)
    addiu   $25, $25, 1
    jalr    $26
    sw      $25, %lo(nesting)($24)
    sd      $2, (2 * 16)($16)       # The answer, where $v0 is put back from
    lui     $24, %hi(nesting)
    lw      $25, %lo(nesting)($24)
    lw      $26, (3 * 16)($16)      # The call's number
    addiu   $25, $25, -1
    sw      $25, %lo(nesting)($24)
    lui     $24, %hi(reschedule)
    lw      $1, %lo(reschedule)($24)
    srl     $26, $26, 31            # A handler's form, or from inside a handler: no other
    or      $26, $26, $25           # thread takes over at this call's end
    sltiu   $26, $26, 1
    sltu    $27, $0, $1
    and     $26, $26, $27           # Another thread may be the one to run now
    bnez    $26, 5f
    or      $27, $25, $26           # A handler's form from a thread: what it made ready
4:  movz    $1, $0, $27             # waits for the next call that makes something ready,
    sw      $1, %lo(reschedule)($24) # as on the long way
    ld      $24, CONTEXT_HI($16)
    ld      $25, CONTEXT_LO($16)
    mthi    $24
    mtlo    $25
    lq      $1, (1 * 16)($16)
    lq      $2, (2 * 16)($16)
    lq      $3, (3 * 16)($16)
    lq      $4, (4 * 16)($16)
    lq      $5, (5 * 16)($16)
    lq      $6, (6 * 16)($16)
    lq      $7, (7 * 16)($16)
    lq      $8, (8 * 16)($16)
    lq      $9, (9 * 16)($16)
    lq      $10, (10 * 16)($16)
    lq      $11, (11 * 16)($16)
    lq      $12, (12 * 16)($16)
    lq      $13, (13 * 16)($16)
    lq      $14, (14 * 16)($16)
    lq      $15, (15 * 16)($16)
    lq      $24, (24 * 16)($16)
    lq      $25, (25 * 16)($16)
    lq      $31, (31 * 16)($16)
    lq      $29, (29 * 16)($16)
    mfc0    $26, $14
    addiu   $26, $26, 4
    mtc0    $26, $14
    sync.p
    lq      $16, (16 * 16)($16)
    eret
    # Whether another thread is the one to run is asked while everything a function may
    # change is still kept: if the caller is still the one, the long way isn't taken.
5:  jal     another_runs
    nop
    bnez    $2, 8f
    lui     $24, %hi(nesting)
    lw      $25, %lo(nesting)($24)
    lui     $24, %hi(reschedule)
    lw      $1, %lo(reschedule)($24)
    move    $26, $0
    b       4b
    move    $27, $25
    # Another thread is. What's kept is in the thread already, so the rest is kept beside
    # it, the thread to run is made the current one, and the way out gives back that
    # thread's: nothing of the long way's C is needed for a call that's been made.
8:  move    $26, $16
    sq      $17, (17 * 16)($26)
    sq      $18, (18 * 16)($26)
    sq      $19, (19 * 16)($26)
    sq      $20, (20 * 16)($26)
    sq      $21, (21 * 16)($26)
    sq      $22, (22 * 16)($26)
    sq      $23, (23 * 16)($26)
    sq      $28, (28 * 16)($26)
    sq      $30, (30 * 16)($26)
    KEEP_THE_REST 4
    jal     schedule
    nop
    lui     $8, %hi(reschedule)
    sw      $0, %lo(reschedule)($8)
    lui     $8, %hi(current_context)
    b       leave_with
    lw      $26, %lo(current_context)($8)
    # The shortest way (shortest.S): the list has such a call's routine with its address's
    # top bit clear, which no function of the kernel's has
7:  lui     $27, 0x8000
    beqz    $26, 9f                 # Not on the short way
    or      $26, $26, $27
    jr      $26
    andi    $27, $4, 15             # For the routines that turn a mask's bit
    .globl  long_way
long_way:
9:
    lui     $26, %hi(nesting)
    lw      $27, %lo(nesting)($26)
    bnez    $27, 1f
    nop
    lui     $26, %hi(current_context)
    b       2f
    lw      $26, %lo(current_context)($26)
1:  addiu   $26, $29, -CONTEXT_SIZE
    addiu   $27, $0, -16
    and     $26, $26, $27
2:
    .irp    n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,28,29,30,31
    sq      $\n, (\n * 16)($26)
    .endr
    mfhi    $8
    sd      $8, CONTEXT_HI($26)
    mflo    $8
    sd      $8, CONTEXT_LO($26)
    KEEP_THE_REST 0

    # The stack: the kernel's from its top for a thread's exception, under the kept registers
    # for one that came while answering another.
    lui     $8, %hi(nesting)
    lw      $9, %lo(nesting)($8)
    addiu   $10, $9, 1
    sw      $10, %lo(nesting)($8)
    bnez    $9, 3f
    move    $29, $26
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
3:  addiu   $29, $29, -32
    jal     exception
    move    $4, $26

    # Give back the registers the C named.
    .globl  leave_exception
leave_exception:
    move    $26, $2
    lui     $8, %hi(nesting)
    lw      $9, %lo(nesting)($8)
    addiu   $9, $9, -1
    sw      $9, %lo(nesting)($8)
leave_with:                         # The short way's change of thread comes in here
    lw      $8, CONTEXT_STATUS($26) # With EXL set, as it was when kept
    mtc0    $8, $12
    lw      $8, CONTEXT_EPC($26)
    mtc0    $8, $14
    sync.p
    lwc1    $f1, CONTEXT_ACC($26)
    mtc1    $0, $f0
    adda.s  $f1, $f0
    .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lwc1    $f\n, (CONTEXT_FPR + \n * 4)($26)
    .endr
    lw      $8, CONTEXT_FCR31($26)
    ctc1    $8, $31
    ld      $8, CONTEXT_HI($26)
    mthi    $8
    ld      $8, CONTEXT_LO($26)
    mtlo    $8
    ld      $8, CONTEXT_HI1($26)
    mthi1   $8
    ld      $8, CONTEXT_LO1($26)
    mtlo1   $8
    lw      $8, CONTEXT_SA($26)
    mtsa    $8
    .irp    n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,28,29,30,31
    lq      $\n, (\n * 16)($26)
    .endr
    eret

# An interrupt's way in and out. An interrupt runs the kernel's C and a program's handlers,
# which are functions: what a function may change is kept, in the thread as the short way
# keeps it, and put back. So are the registers a function has to give back, in both
# halves, once for all the handlers: the thread gets them back whatever a handler did, but
# the kernel's C between two handlers counts on each handler giving them back, as Sony's
# kernel does, which stops when one doesn't (docs/ee-kernel/interrupts.md). Sony's kernel was
# watched to give back every general register across an interrupt, with HI, LO, their
# second halves and the shift amount, and not the FPU's when a handler has changed them
# (probes/intrregs.c): so here.
#
# If the interrupt has made another thread the one to run, the rest of the thread's
# registers are kept, the FPU's with them, and the way out is the other thread's.
# An interrupt that comes inside the kernel or a handler goes the long way. So does every
# one while the watch is set, which may start the machine again from inside one: the watch
# puts the long way in the table (watch.c).
    .text
    .align  3
    .globl  interrupt_checked
interrupt_checked:                  # From a program's handlers for the lines, where the
    lui     $27, %hi(watch_bits)    # watch hasn't taken the table's place
    lw      $26, %lo(watch_bits)($27)
    bnez    $26, long_way
    nop
    .globl  interrupt_entry
interrupt_entry:
    lui     $27, %hi(nesting)
    lw      $26, %lo(nesting)($27)
    bnez    $26, long_way
    lui     $27, %hi(current_context)
    lw      $27, %lo(current_context)($27)
    sq      $29, (29 * 16)($27)
    lui     $29, %hi(_stack_top - 32)
    addiu   $29, $29, %lo(_stack_top - 32)
    sq      $16, (16 * 16)($27)     # $s0 says where they're kept, across the C
    move    $16, $27
    .irp    n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17,18,19,20,21,22,23,24,25,28,30,31
    sq      $\n, (\n * 16)($16)
    .endr
    mfhi    $8
    mflo    $9
    sd      $8, CONTEXT_HI($16)
    sd      $9, CONTEXT_LO($16)
    mfhi1   $8
    mflo1   $9
    sd      $8, CONTEXT_HI1($16)
    sd      $9, CONTEXT_LO1($16)
    mfsa    $8
    mfc0    $9, $14                 # Where it came from: a handler is started and left
    sw      $8, CONTEXT_SA($16)     # by exceptions of its own
    sw      $9, CONTEXT_EPC($16)
    mfc0    $8, $12
    lui     $9, %hi(STATUS_HANDLER)
    sw      $8, CONTEXT_STATUS($16)
    ori     $9, $9, %lo(STATUS_HANDLER)
    mtc0    $9, $12                 # As handler_status does
    sync.p
    lui     $8, %hi(nesting)
    addiu   $9, $0, 1
    sw      $9, %lo(nesting)($8)
    jal     interrupt
    mfc0    $4, $13
    lui     $8, %hi(nesting)
    bnez    $2, 1f                  # Another thread is the one to run
    sw      $0, %lo(nesting)($8)
    lw      $9, CONTEXT_EPC($16)
    lw      $8, CONTEXT_STATUS($16)
    mtc0    $9, $14
    mtc0    $8, $12
    lw      $8, CONTEXT_SA($16)
    sync.p
    mtsa    $8
    ld      $8, CONTEXT_HI1($16)
    ld      $9, CONTEXT_LO1($16)
    mthi1   $8
    mtlo1   $9
    ld      $8, CONTEXT_HI($16)
    ld      $9, CONTEXT_LO($16)
    mthi    $8
    mtlo    $9
    .irp    n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17,18,19,20,21,22,23,24,25,28,30,31,29
    lq      $\n, (\n * 16)($16)
    .endr
    lq      $16, (16 * 16)($16)
    eret
1:  move    $26, $16
    lw      $9, CONTEXT_EPC($26)
    lw      $8, CONTEXT_STATUS($26)
    mtc0    $9, $14
    mtc0    $8, $12
    sync.p
    KEEP_THE_REST 0
    jal     schedule
    nop
    lui     $8, %hi(current_context)
    b       leave_with
    lw      $26, %lo(current_context)($8)

# Starts the first thread: the way out, with nothing having come in.
    .globl  start_first_thread
start_first_thread:
    lui     $8, %hi(nesting)
    addiu   $9, $0, 1
    sw      $9, %lo(nesting)($8)
    b       leave_exception
    move    $2, $4

# Calls a program's handler: call_handler(a0, a1, a2, function, gp). It runs in user mode with
# interrupts off, on the stack kept for handlers where user mode reaches, and returns to the
# code at SHARED_HANDLER_DONE, whose system call brings the kernel to finish_handler, which
# returns here as call_handler's return.
    .globl  call_handler
call_handler:
    addiu   $29, $29, -32
    sd      $31, 0($29)
    sd      $28, 8($29)
    lui     $10, %hi(handler_stack)
    lw      $9, %lo(handler_stack)($10)
    sw      $9, 20($29)
    sw      $29, %lo(handler_stack)($10)
    mtc0    $7, $14
    sync.p
    lui     $31, %hi(SHARED_HANDLER_DONE)
    ori     $31, $31, %lo(SHARED_HANDLER_DONE)
    lui     $29, %hi(SHARED_STACK_TOP - 64)
    ori     $29, $29, %lo(SHARED_STACK_TOP - 64)
    movn    $28, $8, $8             # With none given, $gp is left as the kernel had it
    eret

# Status as a handler runs with it, the level still an exception's: set once before an
# interrupt's handlers, since each comes back from its own exception with it as it was.
# Whoever calls puts the interrupted program's back.
    .globl  handler_status
handler_status:
    lui     $8, %hi(STATUS_HANDLER)
    ori     $8, $8, %lo(STATUS_HANDLER)
    mtc0    $8, $12
    sync.p
    jr      $31
    nop

    .globl  finish_handler
finish_handler:                     # By the long way: (result, the handler's registers)
    .irp    n, 16,17,18,19,20,21,22,23,30
    ld      $\n, (\n * 16)($5)      # As the handler left them, which is as it found them
    .endr
    lui     $8, %hi(nesting)
    lw      $9, %lo(nesting)($8)
    addiu   $9, $9, -1
    sw      $9, %lo(nesting)($8)
    .globl  handler_done
handler_done:                       # The shortest way comes in here (shortest.S)
    lui     $8, %hi(handler_stack)
    lw      $29, %lo(handler_stack)($8)
    lw      $9, 20($29)
    sw      $9, %lo(handler_stack)($8)
    ld      $31, 0($29)
    ld      $28, 8($29)
    move    $2, $4
    jr      $31
    addiu   $29, $29, 32

# What runs when no thread can: nothing, with interrupts on.
    .globl  idle
idle:
    .rept   8                       # A loop of more than a branch to itself (docs/console.md)
    nop
    .endr
    b       idle
    nop

    .data
    .globl  nesting
    .align  2
nesting:
    .word   0
    .globl  handler_stack
handler_stack:
    .word   0
