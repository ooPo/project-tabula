# Where the EE's kernel begins: what the reset reads to load it (rom/reset.c), then its first
# instructions, which give it a stack and call its C.

    .set noreorder
    .section .header, "a"
    .word   0x4B4C4254          # "TBLK"
    .word   _load
    .word   _start
    .word   _memory

    .section .start, "ax"
    .globl  _start
_start:
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     kernel_main
    nop
1:  b       1b
    nop
