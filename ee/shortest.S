# The shortest way through the kernel: the calls that only answer, or turn one bit of a mask,
# done in a few instructions each with nothing kept, because nothing is touched. Sony's
# kernel answers such a call in about 80 of the EE's cycles, and the short way's keeping of
# every register a C function may change costs more than that before the function is reached
# (docs/ee-kernel/speed.md).
#
# One of these is come to from the exception's way in (exception.S) with the call's number
# in $v1, negative for the form made with interrupts off, and its arguments where the
# program put them, and the low four bits of the first in $k1. It may change $v0, which is
# the answer, and $k0 and $k1, which are the kernel's, and nothing else; it ends by going to
# `shortest_done`, or as that does. Interrupts are off
# throughout, as in any exception.
#
# Each is in syscall.c's list (`shortest`) under its numbers. A number a program replaces
# with SetSyscall is taken off, as for the short way.

    .set    noreorder
    .set    noat

    .text
    .align  3

# The semaphores' two are the forms made with interrupts off only: the threads' forms take
# less time than Sony's by the short way as it is (docs/ee-kernel/speed.md).

# GetThreadId.
    .globl  shortest_thread_id
shortest_thread_id:
    lui     $27, %hi(current)
    j       shortest_done
    lw      $2, %lo(current)($27)

# GetMemorySize: 32 MB.
    .globl  shortest_memory_size
shortest_memory_size:
    j       shortest_done
    lui     $2, 0x0200

# GsGetIMR: the mask as the kernel last wrote it, which the GS can't be asked for.
    .globl  shortest_gs_get_mask
shortest_gs_get_mask:
    lui     $27, %hi(gs_mask)
    j       shortest_done
    lwu     $2, %lo(gs_mask)($27)

# GsPutIMR(the mask): writes it, and answers the one before.
    .globl  shortest_gs_put_mask
shortest_gs_put_mask:
    lui     $27, %hi(gs_mask)
    lwu     $2, %lo(gs_mask)($27)
    sw      $4, %lo(gs_mask)($27)
    dsll32  $26, $4, 0
    dsrl32  $26, $26, 0
    lui     $27, 0xB200
    j       shortest_done
    sd      $26, 0x1010($27)

# SifDmaStat(an id): 1 for the transfer last started while it hasn't all gone, and -1 for
# any that has and for an id never given (sif.c has the rest of the link).
    .globl  shortest_dma_stat
shortest_dma_stat:
    lui     $27, %hi(last_id)
    lw      $27, %lo(last_id)($27)
    sll     $26, $4, 0
    beqz    $27, shortest_done
    addiu   $2, $0, -1
    bne     $27, $26, shortest_done
    lui     $27, 0xB001
    lw      $27, -0x3C00($27)           # The channel to the IOP's control, 0x1000C400
    andi    $27, $27, 0x100
    beqz    $27, shortest_done
    nop
    j       shortest_done
    addiu   $2, $0, 1

# EnableIntc, DisableIntc, EnableDmac and DisableDmac(a line or a channel), and their forms
# made with interrupts off: each answers 1 if it changed the mask and 0 if the bit was as
# asked already. A mask's bit is turned over by writing it, and writing none turns none, so
# what's written is the bit where it's to change and nothing where it isn't. The interrupts' mask is
# 0x1000F010, and the channels' is the high half of the DMA controller's status, 0x1000E010.
    .macro  MASK_CALL name, channels, address, to_set
    .globl  \name
\name:
    .if \channels
    lui     $26, 1                      # A channel's bit is 16 above its number
    .else
    addiu   $26, $0, 1
    .endif
    sllv    $27, $26, $27               # The bit
    lui     $26, 0xB001
    lw      $2, \address($26)
    and     $2, $2, $27                 # The bit if it's on
    .if \to_set
    xor     $2, $2, $27                 # The bit if it's off
    .endif
    sw      $2, \address($26)          # Turned over, or nothing written to turn
    sltu    $2, $0, $2
    mfc0    $26, $14                    # As shortest_done, without the jump there
    addiu   $26, $26, 4
    mtc0    $26, $14
    sync.p
    eret
    .endm

# EnableIntc of the vertical blank's start goes the short way instead, to interrupt.c's
# function: the hand-over's coloured stages are told there.
    .globl  shortest_enable_intc
shortest_enable_intc:
    addiu   $26, $27, -2
    bnez    $26, enable_intc_bit
    nop
    lui     $26, %hi(enable_intc)
    addiu   $26, $26, %lo(enable_intc)
    lui     $27, %hi(nesting)
    j       short_way
    lw      $27, %lo(nesting)($27)

    MASK_CALL enable_intc_bit, 0, -0x0FF0, 1
    MASK_CALL shortest_disable_intc, 0, -0x0FF0, 0
    MASK_CALL shortest_enable_dmac, 1, -0x1FF0, 1
    MASK_CALL shortest_disable_dmac, 1, -0x1FF0, 0

# iSignalSema and iPollSema(a semaphore's number), the forms made with interrupts off, which
# a program's handlers make every frame: sema.c's signal_sema and poll_sema again, and what
# those say is the rule. A semaphore is 24 bytes, and has whether it's there at 0, its count
# at 4 and how many threads wait on it at 12 (sema.c holds the compiler to that). A signal
# to one that has a waiter goes the short way, to the function that wakes it.
    .macro  SEMA_OF                     # Its address in $k1, or to 9 with no such semaphore
    sll     $26, $4, 0
    sltiu   $27, $26, 256               # SEMAS; a negative number fails too
    beqz    $27, 9f
    sll     $27, $26, 3
    sll     $2, $26, 4
    addu    $27, $27, $2                # 24 times the number
    lui     $2, %hi(semas)
    addiu   $2, $2, %lo(semas)
    addu    $27, $27, $2
    lw      $2, 0($27)
    beqz    $2, 9f                      # None of that number
    .endm

    .globl  shortest_signal_sema
shortest_signal_sema:
    SEMA_OF
    lw      $2, 12($27)
    bnez    $2, 1f                      # A thread waits
    lw      $2, 4($27)
    addiu   $2, $2, 1                   # Past its maximum too
    sw      $2, 4($27)
    j       shortest_done
    sll     $2, $4, 0                   # The number, as the answer
1:  lui     $26, %hi(signal_sema)
    addiu   $26, $26, %lo(signal_sema)
    lui     $27, %hi(nesting)
    j       short_way
    lw      $27, %lo(nesting)($27)
9:  j       shortest_done
    addiu   $2, $0, -1

    .globl  shortest_poll_sema
shortest_poll_sema:
    SEMA_OF
    lw      $2, 4($27)
    blez    $2, 9f                      # Nothing to take
    addiu   $2, $2, -1
    sw      $2, 4($27)
    j       shortest_done
    sll     $2, $4, 0
9:  j       shortest_done
    addiu   $2, $0, -1

# The way out: past the `syscall`, and back.
    .globl  shortest_done
shortest_done:
    mfc0    $26, $14
    addiu   $26, $26, 4
    mtc0    $26, $14
    sync.p
    eret
