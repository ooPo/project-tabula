/* The starter, at 0x00100000 in the IOP's RAM, where Sony's was watched to run
   (docs/iop/corestart.md). What it makes for LOADCORE lies from 0x00101900. */
ENTRY(_start)
SECTIONS {
    . = 0x00100000;
    .text : { *(.start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) *(.sdata*) }
    .bss : { *(.sbss*) *(.bss*) *(COMMON) }
    ASSERT(. < 0x00101900, "the starter has outgrown its place")
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.gnu.attributes) }
}
