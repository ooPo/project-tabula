/* The IOP's core, at 0x80001000 in the IOP's RAM. It ends under 0x00010000, and what it
   lends starts at 0x00020000 (heap.c). */
ENTRY(_start)
SECTIONS {
    . = 0x80001000;
    .text : { *(.start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.sdata*) }
    . = ALIGN(16);
    _bss_start = .;
    .bss : { *(.sbss*) *(.bss*) *(COMMON) }
    . = ALIGN(16);
    _bss_end = .;
    ASSERT(. < 0x80010000, "the core has outgrown its place")
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.gnu.attributes) }
}
