# OSDSYS: the program the kernel starts. On a console it's what shows the browser and starts a
# disc. Tabula's has nothing to show yet: it says so and sleeps.
#
# It is here already because the name is part of the interface: programs start `rom0:OSDSYS`
# to go back to it, and Project Emotion's emulator swaps a program given with --elf in where
# the image's OSDSYS starts.

    .set noreorder
    .text
    .globl _start
_start:
    lui     $8, %hi(line)
    addiu   $8, $8, %lo(line)
    lui     $9, 0x1000              # The EE's serial port, 0x1000F180
    ori     $9, $9, 0xF180
1:  lbu     $10, 0($8)
    beq     $10, $0, 2f
    addiu   $8, $8, 1
    b       1b
    sb      $10, 0($9)
2:  addiu   $3, $0, 0x32            # SleepThread, for ever
    syscall
    b       2b
    nop
line:
    .asciz  "tabula: OSDSYS has nothing to start yet\n"
