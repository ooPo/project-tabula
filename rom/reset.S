# The first instructions either processor runs. Both start at 0xBFC00000, in the same ROM, and
# what tells them apart is the processor's own number, PRId: the EE's is 0x2Exx. Up to the
# branch nothing is used that the IOP's R3000 hasn't got.
#
# The IOP has nothing of Tabula's to run yet, and waits. The EE gets a stack and goes on in C.
# Memory is taken to work as it stands and the caches to be fit to use, which is so in an
# emulator and isn't on a console, where a ROM has both to see to first: this image is the
# emulator's form (docs/design.md).

    .set noreorder
    .set noat
    .section .reset, "ax"
    .globl _reset
_reset:
    mfc0    $8, $15
    nop                         # An R3000's mfc0 arrives an instruction late
    andi    $8, $8, 0xFF00
    ori     $9, $0, 0x2E00
    beq     $8, $9, ee_reset
    nop

iop_reset:
    b       iop_reset
    nop

ee_reset:
    lui     $29, 0x8007         # A stack under 0x80070000, for the reset's C alone: over the kernel
    lui     $25, %hi(reset_main)
    addiu   $25, $25, %lo(reset_main)
    jr      $25
    nop
