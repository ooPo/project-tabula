/* The IOP's core, at 0x80001000 in the IOP's RAM. It ends under 0x0001F000; a restart's note
   is in the last bytes under 0x00020000 (boot.c), where what the core lends starts (heap.c). */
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
    ASSERT(. < 0x8001F000, "the core has outgrown its place")
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.gnu.attributes) }
}
