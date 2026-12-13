# Where EELOAD starts: the kernel gives it where its arguments are, in $a0 (ee/thread.c). It
# takes a stack of its own and goes on in C, which doesn't come back.

    .set noreorder
    .section .start, "ax"
    .globl  _start
_start:
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     loader_main
    nop
1:  b       1b
    nop
