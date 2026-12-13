/* TABULA.ELF, at 16 MB: over the programs it may carry, which load from 1 MB, and under
   ps2mcp's loader, which sits at 26 MB (docs/console.md). */
ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
    . = 0x01000000;
    .text : { *(.start) *(.text*) *(.rodata*) *(.data*) *(.sdata*) } :all
    . = ALIGN(64);
    .bss : { *(.bss*) *(.sbss*) *(COMMON) } :all
    . = ALIGN(16);
    . += 0x4000;                /* Its stack */
    _stack_top = .;
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
