/* The reset's code, run where it lies in the ROM. Nothing here may be written to. */
ENTRY(_reset)
SECTIONS {
    . = 0xBFC00000;
    .text : { *(.reset) *(.text*) *(.rodata*) }
    /DISCARD/ : { *(.data*) *(.bss*) *(.sbss*) *(.sdata*) *(COMMON) *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
