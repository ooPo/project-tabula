# The pieces as module files

The parts of Tabula's IOP core that are also module files in the ROM, for a game that brings
its own core and takes the rest from the ROM.

**State, 2026-12-13: thirteen names, and the nine census games that bring their own
LOADCORE run on them.** A game whose image brings its own LOADCORE has it load
everything, and for the names its image leaves out it takes the ROM's module files
([corestart.md](corestart.md)). So those have to be module files in Tabula's ROM
too ([../milestone-4.md](../history/milestone-4.md)). The rest of the core stays one piece.

**Held by:** `scripts/pieces-test`, which needs a BIOS of Sony's: `make sony`. And the games
that load them (`scripts/game-test`).

| Name in the boot list | Module file (`iop/modules/`) | What it is |
|---|---|---|
| SYSMEM | `sysmem` | the core's `iop/heap.c` with all of memory to lend ([memory.md](memory.md)), for an image with LOADCORE and no SYSMEM. Its library's table is the first thing in its code, where LOADCORE is told to find it |
| INTRMANP, INTRMANI | `intrman` | the interrupt manager: the core's `iop/intr.c`, the exception's way in, and a thread manager's calls |
| DMACMAN | `dmacman` | the core's `iop/dmac.c` ([dmacman.md](dmacman.md)) |
| HEAPLIB | `heaplib` | the core's `iop/heaplib.c`, on SYSMEM's memory by import ([heap.md](heap.md)) |
| VBLANK | `vblank` | the core's `iop/vblank.c`, on INTRMAN's lines and the thread manager's flag by import ([vblank.md](vblank.md)) |
| SECRMAN | `secrman` | the core's `iop/secrman.c`: **the emulator only** ([secrman.md](secrman.md)). An image made with `NO_SECRMAN=1` has no such file |
| MCMAN | `mcman` | the memory cards' module ([card.md](card.md)): not a piece of the core, and not one of the pieces' check. **The emulator only,** left out with `NO_SECRMAN=1` too. Loaded when a program asks for `rom0:MCMAN` |
| OSDPAD | `pad` | the controllers' module of the first program's screens ([../osdsys.md](../osdsys.md#the-screens)): Tabula's own, with no file of Sony's by that name, and not one of the pieces' check. **The emulator only,** left out with `NO_SECRMAN=1` too |
| EXCEPMAN | `excepman` | the core's `iop/excepman.c`, and the processor's exception vector ([excepman.md](excepman.md)). The interrupt manager's piece asks it for interrupts and system calls; no game's own module asks it anything in the census |
| SSBUSC | `ssbusc` | there by name; a call stops the IOP with a line. No call came in any run, and the census has no game that asks it anything |
| TIMEMANP, EECONF, IGREETING | `leaves` | starts and leaves, with nothing kept |
| REBOOT | `reboot` | answers a restart asked under a game's own core: leaves the request as a note for Tabula's core and goes to the reset ([restart.md](restart.md)). Not one of the pieces' check: only Tabula's core reads the note |
| SIFINIT | | **no file.** All nine games ran without one |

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

Its start gives LOADCORE its table, lets no line through, and **registers two handlers
with the exception manager,** for interrupts and for system calls, at priority 2 as Sony's
was watched to be. So it runs over Tabula's EXCEPMAN or Sony's alike, and a module's own
handlers come before or after it as they do under Sony's. Until 2026-12-15 it wrote the
vector itself and the EXCEPMAN piece was a name with no calls: a module that registered
a handler stopped the IOP. What's started second under the other name finds the library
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

**Inside Sony's BIOS, 1.10 and 1.60, with twelve names stood in for at once,** all but
REBOOT, all fifteen tests print what they print over Sony's own: calls 66 lines, device 42,
dmac 47, events 35, heap 82, intr 59, memory 19, sema 26, sifcmd 51, sifman 18, sio2 35, state 14,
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

**The other eight census games that bring a LOADCORE run on them too.** Each was run
on Tabula's image and under BIOS 1.60 by `scripts/game-test`:

| Game | Its image has | On Tabula and under Sony's |
|---|---|---|
| disgaea | LOADCORE | no steps; 20 s after its image is read, a 640x224 picture with no pixel different |
| ffx | LOADCORE | all 105 steps both ways, 458 s of them into its first area, the times between within 0.07 s in all; 10 s after the last the picture is moving, 111,989 of 213,504 pixels different |
| gt4 | both | all 32 steps both ways, into a race, the times between within 0.4 s in all; 10 s after the last the picture is moving, 247,548 of 286,720 pixels different |
| jak | both | no steps; a 512x448 picture, 86,362 of 229,376 pixels different: looked at, the same title both ways |
| katamari | both | all 212 steps both ways; 10 s after the last, 6,825 of 229,888 pixels different |
| sonic | both | all 12 steps both ways, through its second program; 10 s after the last, a 704x447 picture with no pixel different |
| sotc | both | no steps; a 512x449 picture, 157,427 of 229,888 pixels different: looked at, the same moment of its opening film, a frame or so apart |
| tekken5 | not listed: its disc is a `.cue` | no steps; a 640x448 picture, 238,926 of 286,720 pixels different: looked at, the same moment of its opening film, a frame or so apart |

The games' steps were written with a formatted card in slot 1, which `scripts/game-test`
gives both runs: with an unformatted one gt4 stopped at its twentieth step under either
BIOS. No run stopped. Okami again on this image: the same scene, its brush a frame apart
(48,978 pixels in the run looked at), and the first game, which brings no core, is the
same by its steps and its modules' lines as before.

Four things stood in the way, none of them a piece's own code but the first:

- **Two images have LOADCORE and no SYSMEM** (disgaea's and ffx's), so SYSMEM became a
  file, and the starter takes the ROM's when the image has none.
- **Two system calls of the EE's kernel no test had asked for,** 10 and 11, which gt4
  makes ([../ee-kernel/interrupts.md](../ee-kernel/interrupts.md)).
- **A program file with a part of no size at address 0** (ffx's), which the core's loader
  refused, so the console went round from OSDSYS to the game and back.
- **A second program started from under the game's own core** (sonic's). The restart the
  loader asks for comes to the game's modules, not Tabula's core, which is what REBOOT's
  file is for. And the new program's library trusts three words the kernel keeps, which
  Sony's loader rewrites for the new IOP and Tabula's didn't
  ([../ee-kernel/loadexec.md](../ee-kernel/loadexec.md)).

**What Tabula says it hasn't got, over all ten games** (`scripts/game-test` lists its
lines): nothing from the nine that bring a LOADCORE, each run to the end of its steps or a
minute past its image, but the file service's call 0xFF, which Sony's ROM hasn't got
either. The first game, on the ROM's own core, has modules that import eleven functions
that aren't written, sysmem's 14 and ioman's 9 to 18, and never call them, and asks
eighteen times for a server Sony's hasn't got.

**The first game played for longer** (2026-12-14), since it's the one whose modules sit on
Tabula's own core: its three steps and then two minutes of presses, a button a second,
123 steps in all. On Tabula as under BIOS 1.60 every step came, the same ten files were
read, pictures came at 48 a second, and three minutes in both were in the same later
stage of the game, a fight won and the next begun. Tabula said nothing it hadn't said by
the first fight: the ten imports of ioman's that aren't written are still never called
(sysmem's 14 has been written since), and the server Sony's hasn't got is asked for the
same eighteen times.

**An eleventh disc** (2026-12-14), the Final Fantasy XII demo, brings its own LOADCORE
like the nine. It found one thing, in the EE's kernel and not here: the alarms' call
numbers ([../ee-kernel/alarms.md](../ee-kernel/alarms.md)). With that it does on Tabula
what it does under BIOS 1.60, which in the emulator is to read nine files and show no
picture, under either.

## Not known

- Whether a console's LOADCORE, or a game's on a console, takes these files: nothing here
  has run on a console.
- What SIFINIT is for: no game missed it.
- What Sony's REBOOT does under a game's own core.
- The test with a disc of its own under the pieces' check.
