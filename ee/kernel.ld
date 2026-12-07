/* The EE's kernel, in main memory above the exception vectors, reached through KSEG0. It ends
   well under 0x80074000, where programs' libraries copy code of their own into the kernel's
   memory (docs/ee-kernel/kernel.md). */
ENTRY(_start)
SECTIONS {
    _load = 0x80001000;
    . = _load;
    .text : { *(.header) *(.start) *(.text*) *(.rodata*) }
    .data : { *(.data*) *(.sdata*) }
    . = ALIGN(16);
    .bss : { *(.bss*) *(.sbss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x4000;                /* Its stack */
    _stack_top = .;
    _end = .;
    _memory = _end - _load;
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
