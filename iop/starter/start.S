# The starter's first instructions, at 0x00100000 (starter.c): a stack at the top of memory,
# and on. The core jumps here with the image's address and size.

    .set    noreorder
    .section .start, "ax"
    .globl  _start
_start:
    li      $sp, 0x001FFC00
    j       starter
    nop

    .text
# enter(a function, its two arguments): the processor's status as Sony's start was watched
# to have it, 0x401, and the function called.
    .globl  enter
    .ent    enter
enter:
    addiu   $sp, $sp, -24
    sw      $ra, 16($sp)
    li      $t0, 0x401
    mtc0    $t0, $12
    move    $t9, $a0
    move    $a0, $a1
    jalr    $t9
    move    $a1, $a2
    lw      $ra, 16($sp)
    nop
    jr      $ra
    addiu   $sp, $sp, 24
    .end    enter
