# BACK.ELF's start, and its way into kernel mode: back.c has the rest.

    .set noreorder
    .section .start, "ax"
    .globl  _start
_start:
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     restart_iop
    nop
    addiu   $3, $0, 0x74            # SetSyscall(300, into_kernel)
    addiu   $4, $0, 300
    lui     $5, %hi(into_kernel)
    addiu   $5, $5, %lo(into_kernel)
    syscall
    nop
    addiu   $3, $0, 300
    syscall
    nop
1:  b       1b                      # It doesn't come back
    nop

into_kernel:
    lui     $8, 0x0040              # Status: the ROM's vectors, and the error level, as
    ori     $8, $8, 0x0004          # after a reset
    mtc0    $8, $12
    sync.p
    lui     $8, 0xBFC0
    jr      $8
    nop
    .rept   8
    nop
    .endr
