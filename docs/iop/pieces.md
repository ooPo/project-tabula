# The pieces as module files

**State, 2026-12-13: eleven of the thirteen names, and the census's second game runs on
them.** A game whose image brings its own SYSMEM and LOADCORE has its own LOADCORE load
everything, and for the names its image leaves out it takes the ROM's module files
([corestart.md](corestart.md)). So those thirteen have to be module files in Tabula's ROM
too ([../milestone-4.md](../milestone-4.md)). The rest of the core stays one piece.

| Name in the boot list | Module file (`iop/modules/`) | What it is |
|---|---|---|
| INTRMANP, INTRMANI | `intrman` | the interrupt manager: the core's `iop/intr.c`, the exception's way in, and a thread manager's calls |
| DMACMAN | `dmacman` | the core's `iop/dmac.c` ([dmacman.md](dmacman.md)) |
| HEAPLIB | `heaplib` | the core's `iop/heaplib.c`, on SYSMEM's memory by import ([heap.md](heap.md)) |
| VBLANK | `vblank` | the core's `iop/vblank.c`, on INTRMAN's lines and the thread manager's flag by import ([vblank.md](vblank.md)) |
| SECRMAN | `secrman` | the core's `iop/secrman.c`: **the emulator only** ([secrman.md](secrman.md)). An image made with `NO_SECRMAN=1` has no such file |
| EXCEPMAN, SSBUSC | `excepman`, `ssbusc` | there by name; a call stops the IOP with a line. No call came in any run |
| TIMEMANP, EECONF, IGREETING | `leaves` | starts and leaves, with nothing kept |
| REBOOT, SIFINIT | | **no file.** The game ran without them; what a game that asks for them needs isn't looked at |

`make` builds them and puts them in the image under those names.

## How one is built

`make build/modules/<name>.irx`. A piece's working code is the core's own source, built a
second time: `iop/intr.c`, `dmac.c`, `heaplib.c`, `vblank.c` and `secrman.c` include
`modules/piece.h` in place of `core.h` when built as a piece. What's the module's own is
beside it in `iop/modules/`: its start in `<name>.c`, and in `<name>.S` its tables, which
say what it asks of other libraries. The three tables the core has too are one file each
in `iop/tables/`, included by both. `piece.inc` and `common.c` are what every piece
starts with.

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

`scripts/pieces-test --bios <Sony's BIOS>`, or for one test and chosen pieces
`scripts/module-test <test> --bios <Sony's BIOS> --over INTRMANP=intrman --over INTRMANI=intrman`

The EE's loader first restarts the IOP with an image that has the pieces under the names
they stand in for, so Sony's own LOADCORE starts each in Sony's module's place and
Sony's other modules run over them. Then the test's module is loaded as ever. The lines
are held against **the same restart with an image that stands in for nothing,** not
against the record: the restart itself changes a few lines (the boot mode's word, an
address), and those aren't the pieces'.

**The lines go out through the emulator's own two console ports there.** The emulator
reads Sony's console at fixed places in Sony's modules, and a piece of another size moves
them, so nothing shows: the first tries looked like a dead IOP and were a silent one. The
build gives the test's module and loader a `printf` of their own for this
(`tests/modules/over-print.c`, `over.c`). With a port each, which of an EE's line and an
IOP's comes first is only their timing, so each processor's lines are held in their own
order: one test had two such lines swap under the pieces.

A test with a disc of its own (cdvd) can't run this way: the image is on the disc.

`scripts/core-watch --case INTRMAN+THREADMAN` puts the watching module of
[corestart.md](corestart.md) over the interrupt manager, and `--case INTRMAN+EARLY` and
`INTRMAN+LATE` read the registers after it.

## What was found

**Inside Sony's BIOS, 1.10 and 1.60, with all eleven names stood in for at once,** all
fifteen tests print what they print over Sony's own: calls 66 lines, device 42, dmac 47,
events 35, heap 82, intr 59, memory 16, sema 26, sifcmd 51, sifman 18, sio2 35, state 14,
threads 36, timers 30, vblank 22. The watching module's lines over the interrupt manager
are Sony's too, but for addresses.

**The census's second game runs on them** (`scripts/game-test okami --from IRX.IMS --after
30`). Its own SYSMEM and LOADCORE load its sixteen modules and Tabula's eleven files; its
modules from the disc load over those; it finds the card in slot 1 through its own card
manager and Tabula's SECRMAN, and goes on to its opening. Thirty seconds after it reads
its modules' archive the picture is the one under Sony's BIOS with the one thing that
moves a frame apart: 6,044 of 229,376 pixels differed in the run looked at.

Getting there took six things the watching hadn't said yet, each then watched or, for
the last, reasoned from what was
([corestart.md](corestart.md), [interrupts.md](interrupts.md)):

- **The interrupts' switch is word 36 of what's kept.** Without it Sony's thread manager
  left interrupts off for good the first time it went from a thread that had asked for a
  switch to one an interrupt had paused.
- **A switch's first two arguments are the kept answers.** Without it every call that
  waits answered 32, the number that asks for the switch.
- **A DMA channel's line with 0x200 added sets the bit that lets a tag interrupt.**
- **No line is let through once INTRMAN has started.**
- **VBLANK's start sets a bit of the system's flag** ([vblank.md](vblank.md)).
- **The DMA controllers' line has to be answered until no flag is up.** The game's pad
  module's first call never came back until it was. This one was the core's own fault
  too, in the source the two share.

## Not known

- Whether a console's LOADCORE, or a game's on a console, takes these files: nothing here
  has run on a console.
- What REBOOT and SIFINIT are for a game that brings its own SIFCMD and SIFMAN: the one
  game tried came up without either. The other eight census games aren't tried.
- A second restart from inside a game that has its own core.
- The test with a disc of its own under the pieces' check.
