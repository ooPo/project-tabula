# The starter's program, kept in the core to be copied to its place (starter/starter.c).

    .section .rodata
    .globl  starter_program
    .globl  starter_program_end
    .align  4
starter_program:
    .incbin "build/starter.bin"
starter_program_end:
