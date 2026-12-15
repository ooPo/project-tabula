# ps2mcp's loader as built, for first.c to put in its place.
    .data
    .balign 16
    .globl loader
loader:
    .incbin LOADER_FILE
