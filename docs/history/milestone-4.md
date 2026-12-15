# Milestone 4: a game that brings its own core

**Finished, 2026-12-13.** What it built is described in [../iop/corestart.md](../iop/corestart.md) and [../iop/pieces.md](../iop/pieces.md); the plan is [../plan.md](../plan.md), whose milestones are numbered differently. Kept as it stood.

**State, 2026-12-13: done, and the other eight census games that bring a LOADCORE run
too ([iop/pieces.md](../iop/pieces.md)), on thirteen names' files; SIFINIT has none and no
game missed it. What follows is as it stood when Okami first ran, with eleven.**

Okami runs on Tabula to its
opening, on its own sixteen modules and eleven module files of Tabula's
([iop/pieces.md](../iop/pieces.md)). REBOOT and SIFINIT have no file: this game came up
without them. Naomi took the recommendations
at the end as written (2026-12-13). The game is Okami, her choice, one of the nine census games whose image replaces
the core's own pieces. Emulator only, as milestone 3 was.

## What Okami brings, and what it leaves

Its image, `IOPRP300.IMG`, has sixteen modules, for sixteen of the boot list's 29 names:
SYSMEM, LOADCORE, SYSCLIB, THREADMAN, TIMEMANI, IOMAN, MODLOAD, ROMDRV, STDIO, SIFMAN,
SIFCMD, LOADFILE, CDVDMAN, CDVDFSV, FILEIO and EESYNC. **Memory, modules' loading, threads,
files, the link and the drive are all its own.** Nearly everything Tabula's IOP core does
today is in that list, and none of it runs once the game has restarted the IOP.

What it leaves to the ROM is the other thirteen names: EXCEPMAN, INTRMANP, INTRMANI, SSBUSC,
DMACMAN, TIMEMANP, HEAPLIB, EECONF, VBLANK, IGREETING, REBOOT, SIFINIT and SECRMAN. The
other eight games' images cut at nearly the same place (`scripts/asked-of-iop`).

**What the game's modules call of those,** counted in its run under Sony's BIOS: `intrman`
(4 to 7, 9, 14, 17, 18, 23, 28, 30), `dmacman` (4, 6, 8, 9, 14, 15, 28, 32 to 34),
`heaplib` (4, 6), `vblank` (5, 8), and `secrman` (4, 5, 6). Its own modules bring the pads,
the card and sound.

## What the watching says has to be true

1. **Sony's LOADCORE loads the modules it's handed, as files.** The starter gives it a
   list of 29 addresses, each a module's file. So what Tabula keeps has to be **real module
   files in Tabula's ROM,** each loaded, linked and started by the game's LOADCORE like any
   other. A core that stays in memory as one piece has no place in that list.
2. **They link against the game's libraries, by import tables.** Tabula's interrupt
   manager would ask the game's LOADCORE to register it, and the game's THREADMAN would
   call it.
3. **Tabula needs a starter:** what copies the image's files in, makes the list and the
   record, loads SYSMEM's place at 0x800 and LOADCORE's where SYSMEM answers, and starts
   each with what was watched.
4. **Some of what crosses is Sony's own inside interface,** and it isn't known: what
   THREADMAN asks of `intrman` to switch threads from an interrupt (14, 28, 30 are not
   written here), what `heaplib` gives it, what LOADCORE does with the record's other
   words, and what REBOOT asks of the game's MODLOAD at the game's second restart. Each is
   watched the way everything else has been: a module of ours calling it under Sony's BIOS.
   Where a call can't be understood from outside, the game doesn't run, and that's said.

## The choice of structure

**A. Tabula's IOP core becomes modules throughout.** Its own SYSMEM, LOADCORE, THREADMAN
and the rest become module files, started the same watched way; a game's image replaces any
of them, in any mix. One way of starting, the same as Sony's, and the ten games' images are
all the same case. The cost is the largest: every direct call inside the core becomes an
import, and the core's own LOADCORE has to take the record and the list.

**B. Only the thirteen left-over pieces become modules; the rest stays one core.** With an
image that has SYSMEM and LOADCORE, the starter runs and Tabula's part is the thirteen
files. With any other image, or none, the core starts as it does today. Much less to
change, and nothing that works now is touched. The cost is two ways of starting, and the
interrupt manager, the DMA controller's calls, the heap and the vertical blank each built
two ways from one source.

**C. Keep the core in memory under the game's modules,** registered with the game's
LOADCORE by one small module. It doesn't fit: the game's SYSMEM owns all of memory and its
THREADMAN all the threads, so the core would be hiding from both.

**Recommended: B first, written so that it's A's first half.** The thirteen pieces are
small and are what all nine games need; the suites of milestones 1 to 3 keep holding the
core as it is; and if the pieces prove themselves as modules, the core can load its own
copies the same way later, which is A, a step at a time.

## Proposed steps

1. **What's handed over, watched.** *Done* ([iop/corestart.md](../iop/corestart.md)).
2. **The inside calls, watched,** each by a module of ours under Sony's BIOS: `intrman`
   14, 28 and 30 and whatever else the pieces' own libraries have that a THREADMAN uses;
   `heaplib` 4 to 8; `dmacman`'s register calls; `excepman`'s. This is where a stop is most
   likely, and it comes before anything is built on it. *Done:* the thread manager's three
   calls ([iop/corestart.md](../iop/corestart.md)), which turned out to be readable from
   outside in full; the heap ([iop/heap.md](../iop/heap.md)) and the DMA controller's register
   calls, both now written in the core; and no game's module calls `excepman` or `ssbusc`.
3. **The starter,** checked with `scripts/core-watch`: the watching module in SYSMEM's
   place and LOADCORE's, on Tabula's image, finds what it found under Sony's. *Done*
   ([iop/corestart.md](../iop/corestart.md)): Okami's own SYSMEM and LOADCORE start on
   Tabula, with a list that has its sixteen modules and none of the thirteen yet.
4. **The pieces as module files,** one at a time, each checked by being loaded under
   Sony's BIOS in its ROM module's place, from an image, with the suites' module tests run
   against it there: Tabula's INTRMAN under Sony's THREADMAN is the same cut as under
   Okami's. *Done* for eleven of the thirteen names ([iop/pieces.md](../iop/pieces.md)), by
   `scripts/pieces-test`: with all eleven stood in for at once, inside BIOS 1.10 and
   1.60, all fifteen tests without a disc of their own print what they print over Sony's.
5. **Okami's image on Tabula:** its sixteen modules started by its own LOADCORE from
   Tabula's list. *Done.*
6. **Okami run and compared,** by `scripts/game-test okami --from IRX.IMS --after 30`.
   *Done:* a picture both ways thirty seconds after the game reads its modules' archive,
   the same scene a frame apart. The game needs no presses, so there are no steps to
   compare; its picture is counted from a file the game reads itself, because Sony's BIOS
   takes seconds of its own before the game starts.

## Decisions that were Naomi's

All taken as recommended, 2026-12-13: structure B, and Tabula's modules may be tested
inside Sony's BIOS in the emulator.

1. **The structure:** B, as recommended, A, or another.
2. **Step 4's check runs Tabula's modules inside Sony's BIOS in the emulator,** in the
   place of Sony's own. It's the strongest test there is of a piece, and it's the first
   time Tabula's code and Sony's run in one IOP by design rather than a game's doing. Say
   if that isn't wanted.
3. **SECRMAN** stays as decided for milestone 3: in the emulator a library that answers
   and computes nothing; on a console, Sony's own.
