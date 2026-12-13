/* EELOAD, under where programs are and over what the kernel shares with them (ee/kernel.h):
   the kernel puts it at 0xA0000, with the arguments it's given in the page before
   (ee/thread.c). */
ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS {
    . = 0x000A0000;
    .text : { *(.start) *(.text*) *(.rodata*) *(.data*) *(.sdata*) } :all
    . = ALIGN(64);
    .bss : { *(.bss*) *(.sbss*) *(COMMON) } :all
    . = ALIGN(16);
    . += 0x2000;                /* Its stack */
    _stack_top = .;
    ASSERT(. < 0x00100000, "EELOAD has outgrown its place")
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
