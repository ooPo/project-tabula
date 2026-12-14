# vblank's table, for the core (exports.S) and for the piece that's a module of its own
# (modules/vblank.S): what follows the table's label.
    .word   0x41C00000, 0, 0x0101
    .ascii  "vblank\0\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_vblank_wait_start, lib_vblank_wait_end    # 4, 5
    .word   lib_vblank_wait_in, lib_vblank_wait_out       # 6, 7
    .word   lib_vblank_handler, lib_vblank_release        # 8, 9
    .word   0
