# The first instructions either processor runs. Both start at 0xBFC00000, in the same ROM, and
# what tells them apart is the processor's own number, PRId: the EE's is 0x2Exx. Up to the
# branch nothing is used that the IOP's R3000 hasn't got.
#
# The IOP says it got here, through the port the emulator's form has for it
# (docs/history/sif-and-iop.md), which a console hasn't, then finds its core in the ROM, copies it
# into its RAM and goes on there. The EE gets a stack and goes on in C.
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
    lui     $8, %hi(iop_line)
    addiu   $8, $8, %lo(iop_line)
    lui     $9, 0xBF80              # The console port, 0x1F802023
1:  lbu     $10, 0($8)
    nop                             # An R3000's load arrives an instruction late
    beq     $10, $0, 2f
    addiu   $8, $8, 1
    b       1b
    sb      $10, 0x2023($9)

# The IOP's core is the file IOPCORE: the directory is found by its first name, RESET, at
# some 16 bytes, and its entries are walked, adding up the files' sizes to know where each
# lies (tools/mkrom). The core is copied to 0x80001000 and entered there.
2:  lui     $8, 0xBFC0
    lui     $9, 0x4553
    ori     $9, $9, 0x4552          # "RESE"
3:  lw      $10, 0($8)
    nop
    beq     $10, $9, 4f
    nop
    b       3b
    addiu   $8, $8, 16
4:  lui     $11, 0xBFC0             # Where the entry's file lies
    lui     $12, 0x4350
    ori     $12, $12, 0x4F49        # "IOPC"
    lui     $13, 0x0045
    ori     $13, $13, 0x524F        # "ORE"
5:  lw      $10, 0($8)
    lw      $14, 4($8)
    lw      $15, 12($8)             # Its size
    beq     $10, $0, 9f             # The directory's end: there's no core
    nop
    bne     $10, $12, 6f
    nop
    beq     $14, $13, 7f
    nop
6:  addiu   $15, $15, 15
    srl     $15, $15, 4
    sll     $15, $15, 4
    addu    $11, $11, $15
    b       5b
    addiu   $8, $8, 16
7:  lui     $9, 0x8000
    ori     $9, $9, 0x1000
    addu    $16, $9, $0
8:  blez    $15, 10f
    nop
    lw      $10, 0($11)
    addiu   $11, $11, 4
    sw      $10, 0($9)
    addiu   $9, $9, 4
    b       8b
    addiu   $15, $15, -4
10: jr      $16
    nop
9:  b       9b
    nop
iop_line:
    .asciz  "tabula: the IOP's reset is reached\n"
    .balign 4

ee_reset:
    lui     $29, 0x8007         # A stack under 0x80070000, for the reset's C alone: over the kernel
    lui     $25, %hi(reset_main)
    addiu   $25, $25, %lo(reset_main)
    jr      $25
    nop
