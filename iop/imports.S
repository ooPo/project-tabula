# The file service's way to the core's files: an import table, as a loaded module has for each
# library it calls. The table names the library, `ioman`, and each stub is a jump to the
# function with the export's number after it, in an instruction that does nothing.
#
# The core could call its own functions directly. It goes this way because Project Emotion's
# emulator answers the `host:` device at IOMAN's imports, by the library's name and these
# numbers, so a program's files on `host:` are the emulator's and the rest are the core's
# (docs/history/sif-and-iop.md). The numbers are IOMAN's public ones (PS2SDK's ioman.h).

    .set noreorder
    .text
    .balign 4
    .word   0x41E00000, 0, 0x00000101
    .ascii  "ioman\0\0\0"

    .globl ioman_open
ioman_open:
    j       core_open
    addiu   $0, $0, 4
    .globl ioman_close
ioman_close:
    j       core_close
    addiu   $0, $0, 5
    .globl ioman_read
ioman_read:
    j       core_read
    addiu   $0, $0, 6
    .globl ioman_write
ioman_write:
    j       core_write
    addiu   $0, $0, 7
    .globl ioman_lseek
ioman_lseek:
    j       core_lseek
    addiu   $0, $0, 8
    .word   0, 0
