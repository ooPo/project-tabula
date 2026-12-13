# TABULA.ELF's first instructions, and its way into the kernel's mode.
#
# The program is started by Sony's kernel like any other. It asks that kernel to make
# `into_kernel` a system call, and makes it: a function given so runs in kernel mode with
# interrupts off (docs/ee-kernel/setsyscall.md). From there nothing of Sony's kernel is
# relied on again, its stack included, which lies in the memory about to be written over.

    .set noreorder
    .section .start, "ax"
    .globl  _start
_start:
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     before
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
    lui     $29, %hi(_stack_top)
    addiu   $29, $29, %lo(_stack_top)
    jal     take_over
    nop
2:  b       2b
    nop

# enter(where, what it's given): the kernel's start, with the hand-over in $a0.
    .globl  enter
enter:
    move    $8, $4
    move    $4, $5
    jr      $8
    nop

# Files carried inside: the image's, and the first program when there is one.
    .section .rodata
    .balign 16
    .globl  image, image_end
image:
    .incbin "build/console/image.bin"
image_end:
    .balign 16
    .globl  first, first_end
first:
#ifdef FIRST
    .incbin FIRST
#endif
first_end:
