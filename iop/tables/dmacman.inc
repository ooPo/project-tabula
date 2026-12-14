# dmacman's table, for the core (exports.S) and for the piece that's a module of its own
# (modules/dmacman.S): what follows the table's label.
    .word   0x41C00000, 0, 0x0101
    .ascii  "dmacman\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_dma_set_address, lib_dma_address    # 4, 5
    .word   lib_dma_set_count, lib_dma_count        # 6, 7
    .word   lib_dma_set_control, lib_dma_control    # 8, 9
    .word   not_written, not_written, not_written, not_written   # 10 to 13
    .word   lib_dma_set_bits, lib_dma_bits          # 14, 15
    .word   lib_dma_set_bits_2, lib_dma_bits_2      # 16, 17
    .word   not_written, not_written                # 18, 19
    .word   not_written, not_written, not_written, not_written   # 20 to 23
    .word   not_written, not_written, not_written, not_written   # 24 to 27
    .word   lib_dma_slices                          # 28
    .word   not_written, not_written, not_written   # 29 to 31
    .word   lib_dma_start, lib_dma_priority         # 32, 33
    .word   lib_dma_on, lib_dma_off                 # 34, 35
    .word   0
