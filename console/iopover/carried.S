# What the hand-over's module carries, and its two pieces of assembly.

    .set noreorder
    .data
    .balign 16
    .globl carried
    .globl carried_end
carried:
    .incbin "build/console/carried.bin"
carried_end:

    .text
    nop

# run_on(stack_top, function): interrupts off for good, another stack, and the function,
# which doesn't return.
    .globl run_on
run_on:
    mtc0    $0, $12
    nop
    addu    $29, $4, $0
    jr      $5
    nop

# 16 KB of instructions that do nothing: four times an R3000's 4 KB of instruction cache.
    .balign 16
    .globl sled
sled:
    .fill   4096, 4, 0
    jr      $31
    nop
