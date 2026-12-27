/* The IOP's core, at 0x80001000 in the IOP's RAM. It ends under 0x0001F000; a restart's note
   and the others are in the last bytes under 0x00020000 (notes.h), where what the core lends starts (heap.c).
   Where commands from the EE arrive is at a fixed place, 0x00019600: it's where Sony's BIOS
   1.10 and 1.60 were watched to take them, and a core handed an IOP of theirs has to go on
   taking them there (handed.h). What's marked as lying after it is put after it. */
ENTRY(_start)
SECTIONS {
    . = 0x80001000;
    .text : { *(.start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.sdata*) }
    . = ALIGN(16);
    _bss_start = .;
    .bss : { *(.sbss*) *(.bss) *(COMMON) }
    ASSERT(. <= 0x80019600, "the core has grown over where commands arrive")
    . = 0x80019600;
    .incoming (NOLOAD) : { *(.bss.incoming) }
    .after (NOLOAD) : { *(.bss.after) }
    . = ALIGN(16);
    _bss_end = .;
    ASSERT(. < 0x8001F000, "the core has outgrown its place")
    ASSERT(again_copy_end - again_copy <= 0xC0, "the code that copies the core in has outgrown its place (notes.h)")
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.gnu.attributes) }
}
