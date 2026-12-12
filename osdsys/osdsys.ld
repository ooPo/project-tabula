/* OSDSYS, an ordinary program: loaded at 1 MB, where programs are. */
ENTRY(_start)
PHDRS { text PT_LOAD; }
SECTIONS {
    . = 0x00100000;
    .text : { *(.text*) *(.rodata*) } :text
    /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.comment) *(.pdr) *(.eh_frame) *(.note*) *(.mdebug*) *(.gnu.attributes) }
}
