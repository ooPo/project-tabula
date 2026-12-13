# Renewing the EE's caches, by the processor's own operations on every line, by index, on
# both ways: 64 lines of 64 bytes a way for data, each written back and emptied, and 128 for
# instructions, each emptied, and then the processor's memory of where branches went.
#
# Both are leaves with no address of their own in them, and are called by their addresses in
# KSEG1 (kernel.h's AROUND_THE_CACHE), so that the instructions doing it aren't fetched
# through the cache being emptied. The kernel's FlushCache uses them, and TABULA.ELF, which
# has no kernel to ask (console/takeover.c).

    .set noreorder
    .text
    .globl  renew_data_cache
renew_data_cache:
    lui     $8, 0x8000
    addiu   $9, $8, 64 * 64
1:  sync.l
    cache   0x14, 0($8)
    sync.l
    cache   0x14, 1($8)
    sync.l
    addiu   $8, $8, 64
    bne     $8, $9, 1b
    nop
    jr      $31
    nop

    .globl  renew_instruction_cache
renew_instruction_cache:
    lui     $8, 0x8000
    addiu   $9, $8, 128 * 64
1:  sync.p
    cache   0x07, 0($8)
    sync.p
    cache   0x07, 1($8)
    sync.p
    addiu   $8, $8, 64
    bne     $8, $9, 1b
    nop
    sync.p
    cache   0x0C, 0($0)             # And the branch targets the processor remembers: new
    sync.p                          # code at an old branch's address mustn't be taken for it
    jr      $31
    nop
