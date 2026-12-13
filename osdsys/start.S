# Where OSDSYS starts: it takes a stack of its own and goes on in C (osdsys.c), which doesn't
# come back.

    .set noreorder
    .section .start, "ax"
    .globl  _start
_start:
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     osdsys_main
    nop
1:  b       1b
    nop
