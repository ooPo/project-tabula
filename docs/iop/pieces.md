# The pieces as module files

**State, 2026-12-13: one of thirteen.** A game whose image brings its own SYSMEM and
LOADCORE has its own LOADCORE load everything, and for the names its image leaves out it
takes the ROM's module files ([corestart.md](corestart.md)). So those thirteen have to be
module files in Tabula's ROM too ([../milestone-4.md](../milestone-4.md)). The rest of the
core stays one piece.

| Name in the boot list | Module file | State |
|---|---|---|
| INTRMANP, INTRMANI | `iop/modules/intrman.S`, `intrman.c`, with `iop/intr.c` | written, and checked inside Sony's BIOS |
| EXCEPMAN, SSBUSC, DMACMAN, TIMEMANP, HEAPLIB, EECONF, VBLANK, IGREETING, REBOOT, SIFINIT, SECRMAN | | not yet |

## How one is built

`make build/modules/<name>.irx`. A piece's lines-and-handlers code is the core's own
source, built a second time: `iop/intr.c` includes `modules/piece.h` in place of `core.h`
when it's built as a piece, which gives it the few things of the core it uses. What's the
module's own is beside it in `iop/modules/`: its export table, its start, and for INTRMAN
the exception's way in.

**The file is made with the toolchain's link script for modules and its `iopfixup`,** the
same two the tests' modules are made with. They're tools, and nothing of PS2SDK's is
linked in: no library, no start file.

## INTRMAN

Its start gives LOADCORE its table, lets no line through, and makes the exception vector
jump to its own way in. What's started second under the other name finds the library
there and answers that it needn't stay.

- **An interrupt** keeps all 38 words below the interrupted stack, goes to the module's own
  stack, runs the lines' handlers (`iop/intr.c`, the core's own), then asks the thread
  manager's two functions as watched, with the status at 0, and goes on with what the
  second answers.
- **A system call** does what register 2 asks for, as watched: 0x20 is a thread's switch,
  0x0C the call in kernel mode, 4 and 0x10 answer the status, 0 and 8 come back.
- **Going on with what's kept** puts back the registers its first word names, the status,
  and the interrupts' switch from word 36.
- Exports 4 to 9, 14, 17, 18, 23, 24 and 28 to 31 are written. The others stop the IOP
  with a line that names the caller: none was called in any run so far.

## How one is checked

`scripts/module-test <test> --bios <Sony's BIOS> --over INTRMANP=intrman --over INTRMANI=intrman`

The EE's loader first restarts the IOP with an image that has the piece under the names
it stands in for, so Sony's own LOADCORE starts it in Sony's module's place and Sony's
other twenty-seven modules run over it. Then the test's module is loaded as ever. The
lines are held against **the same restart with an image that stands in for nothing,**
not against the record: the restart itself changes a few lines (the boot mode's word, an
address), and those aren't the piece's.

**The lines go out through the emulator's own two console ports there.** The emulator
reads Sony's console at fixed places in Sony's modules, and a piece of another size moves
them, so nothing shows: the first tries looked like a dead IOP and were a silent one. The
build gives the test's module and loader a `printf` of their own for this
(`tests/modules/over-print.c`, `over.c`).

A test with a disc of its own (cdvd) can't run this way: the image is on the disc.
`scripts/pieces-test` runs the fifteen that can, under the BIOS it's given.

`scripts/core-watch --case INTRMAN+THREADMAN` puts the watching module of
[corestart.md](corestart.md) over the piece, and `--case INTRMAN+EARLY` and
`INTRMAN+LATE` read the registers after it.

## What was found

Under BIOS 1.10 and under 1.60, all fifteen tests print over Tabula's INTRMAN what they
print over Sony's: calls 66 lines, device 42, dmac 47, events 35, heap 82, intr 59, memory 16, sema
26, sifcmd 51, sifman 18, sio2 35, state 14, threads 36, timers 30, vblank 22. The
watching module's lines are Sony's too, but for addresses.

Getting there took four things the watching hadn't said yet, each then watched
([corestart.md](corestart.md), [interrupts.md](interrupts.md)):

- **The interrupts' switch is word 36 of what's kept.** Without it Sony's thread manager
  left interrupts off for good the first time it went from a thread that had asked for a
  switch to one an interrupt had paused.
- **A switch's first two arguments are the kept answers.** Without it every call that
  waits answered 32, the number that asks for the switch.
- **A DMA channel's line with 0x200 added sets the bit that lets a tag interrupt.**
- **No line is let through once INTRMAN has started.**

## Not known

- Whether a console's LOADCORE takes these files: nothing here has run on a console.
- The test with a disc of its own under the same check.
