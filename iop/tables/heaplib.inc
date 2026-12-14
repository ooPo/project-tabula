# heaplib's table, for the core (exports.S) and for the piece that's a module of its own
# (modules/heaplib.S): what follows the table's label.
    .word   0x41C00000, 0, 0x0101
    .ascii  "heaplib\0"
    .word   nothing, nothing, nothing, nothing
    .word   lib_heap_create, lib_heap_delete        # 4, 5
    .word   lib_heap_allocate, lib_heap_free        # 6, 7
    .word   lib_heap_free_size                      # 8
    .word   0
