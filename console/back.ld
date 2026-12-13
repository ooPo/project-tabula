/* BACK.ELF, at 2 MB, clear of TABULA.ELF at 16 MB, which a test packs it into, and of
   ps2mcp's loader at 26 MB (docs/console.md). */
ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
    . = 0x00200000;
    .text : { *(.start) *(.text*) *(.rodata*) *(.data*) *(.sdata*) } :all
    . = ALIGN(64);
    .bss : { *(.bss*) *(.sbss*) *(COMMON) } :all
    . = ALIGN(16);
    . += 0x4000;                /* Its stack */
    _stack_top = .;
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
