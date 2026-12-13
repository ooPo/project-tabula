/* OSDSYS, an ordinary program: loaded at 1 MB, where programs are. */
ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
    . = 0x00100000;
    .text : { *(.start) *(.text*) *(.rodata*) *(.data*) *(.sdata*) } :all
    . = ALIGN(64);
    .bss : { *(.bss*) *(.sbss*) *(COMMON) } :all
    . = ALIGN(16);
    . += 0x2000;                /* Its stack */
    _stack_top = .;
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
