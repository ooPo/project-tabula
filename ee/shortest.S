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

# The way out: past the `syscall`, and back.
    .globl  shortest_done
shortest_done:
    mfc0    $26, $14
    addiu   $26, $26, 4
    mtc0    $26, $14
    sync.p
    eret
