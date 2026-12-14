# For threads.c: a wait with every register that's kept across a call holding a mark, so
# that the place an interrupt keeps them can be told, and a second place to be resumed at.

    .set    noreorder
    .text
    .globl  wait_marked
    .globl  wait_loop
    .globl  wait_loop_end
    .globl  elsewhere
    .ent    wait_marked
wait_marked:                    # (the address of a word that becomes nonzero)
    la      $t0, wait_kept
    sw      $s0, 0($t0)
    sw      $s1, 4($t0)
    sw      $s2, 8($t0)
    sw      $s3, 12($t0)
    sw      $s4, 16($t0)
    sw      $s5, 20($t0)
    sw      $s6, 24($t0)
    sw      $s7, 28($t0)
    sw      $ra, 32($t0)
    sw      $sp, 36($t0)
    li      $s0, 0x7E570010
    li      $s1, 0x7E570011
    li      $s2, 0x7E570012
    li      $s3, 0x7E570013
    li      $s4, 0x7E570014
    li      $s5, 0x7E570015
    li      $s6, 0x7E570016
    li      $s7, 0x7E570017
    li      $t1, 0x7E570009
    li      $v1, 0x7E570003
wait_loop:
1:  lw      $v0, 0($a0)
    nop
    beqz    $v0, 1b
    nop
wait_loop_end:
    li      $v0, 0
2:
    la      $t0, wait_kept
    lw      $s0, 0($t0)
    lw      $s1, 4($t0)
    lw      $s2, 8($t0)
    lw      $s3, 12($t0)
    lw      $s4, 16($t0)
    lw      $s5, 20($t0)
    lw      $s6, 24($t0)
    lw      $s7, 28($t0)
    lw      $ra, 32($t0)
    lw      $sp, 36($t0)
    jr      $ra
    nop
elsewhere:                      # Resumed here, the wait answers what $s0 then holds
    b       2b
    move    $v0, $s0
    .end    wait_marked

# invoke_marked(a function): CpuInvokeInKmode of it with 1, 2 and 3, with a mark in $s0.
    .globl  invoke_marked
    .ent    invoke_marked
invoke_marked:
    addiu   $sp, $sp, -32
    sw      $ra, 24($sp)
    sw      $s0, 20($sp)
    li      $s0, 0x7E5700B0
    li      $a1, 1
    li      $a2, 2
    jal     CpuInvokeInKmode
    li      $a3, 3
    lw      $ra, 24($sp)
    lw      $s0, 20($sp)
    jr      $ra
    addiu   $sp, $sp, 32
    .end    invoke_marked

# plain_syscall(): a system call instruction, with a mark in $s0; answers what $v0 holds after.
    .globl  plain_syscall
    .globl  syscall_at
    .ent    plain_syscall
plain_syscall:
    addiu   $sp, $sp, -32
    sw      $ra, 24($sp)
    sw      $s0, 20($sp)
    la      $t0, syscall_stack
    sw      $sp, 0($t0)
    li      $s0, 0x7E5700C0
#ifndef NUMBER
#define NUMBER 0
#endif
    li      $v1, 0x7E5700C1
    li      $v0, NUMBER             # What $v0 holds may say what's asked: scripts/core-watch --define NUMBER=n
syscall_at:
    syscall
    nop
    lw      $ra, 24($sp)
    lw      $s0, 20($sp)
    jr      $ra
    addiu   $sp, $sp, 32
    .end    plain_syscall

    .bss
    .globl  syscall_stack
syscall_stack:
    .space  4
    .align  4
wait_kept:
    .space  40
