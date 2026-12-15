# Milestone 3: a first game, reviewed

**Finished, 2026-12-13.** All ten of the census's games start on Tabula since; the plan is [../plan.md](../plan.md), whose milestones are numbered differently. Kept as it stood.

**State, 2026-12-13: agreed,** the steps and the five proposals under "Decisions" as written, by Naomi the same day. Steps 1 to 3 are done, step 5 for the pieces the core can do
without, step 4 for SIFCMD, CDVDMAN and FILEIO, and step 6 as far as ttt asks: **the game
runs on Tabula in the emulator,** and step 7 finds it the same as under Sony's BIOS as far
as its character select. Step 8, the census, is done too. **Next is the second game,** which is a decision: most of
the census's games bring an image that replaces the core's own pieces, LOADCORE and the
threads among them (`scripts/asked-of-iop` lists each one's), which ttt's doesn't. [design.md](design.md) left milestones 3 to 5
as a sketch to look at again after 2, with the census in hand. This is that look for
milestone 3: what the ten games of the census bring and ask for, which should be first, the
steps to it, and the decisions that are Naomi's. Two steps that every version of the plan
needs are built already: a disc's files by name ([iop/cdrom.md](../iop/cdrom.md)) and a disc's
program started from the reset ([osdsys.md](../osdsys.md)).

Everything here is from Project Emotion's emulator under Sony's BIOS 1.60, counted by its
`scripts/usage` and read by `scripts/asked-of-iop`, new with this review. Nothing was run on
a console.

## What the review found

**The sketch's words were "the IOP's core, with games' modules linked against it." For nine
games of the ten, the game replaces the core.** A game restarts the IOP with a module image
from its disc, and the image holds new copies of the ROM's own modules, which are started in
place of the ROM's:

| Game | Its image | What the image replaces | Other modules of the disc's that made a call |
|---|---|---|---|
| ttt | `IOPRP165.IMG` | SIFCMD, FILEIO, CDVDMAN, CDVDFSV | 6: SIO2MAN, MTAPMAN, PADMAN, MCMAN, MCSERV, RSPU2DRV |
| disgaea | `IOPRP270.IMG` | LOADCORE, SIFCMD, SIFMAN, THREADMAN, IOMAN, MODLOAD, FILEIO, CDVDMAN, CDVDFSV, LOADFILE, TIMEMANI, ROMDRV, EESYNC, SYSCLIB, STDIO | in archives: none as files |
| ffx | `IOPRP234.IMG` | the same fifteen | 6 |
| katamari, okami, tekken5, gt4, sotc | `IOPRP300.IMG` | those and SYSMEM | none as files, but gt4 24 and sotc 9 |
| jak | `IOPRP310.IMG` | the same sixteen | 7 |
| sonic | `0APRP310.IMG` | the same sixteen | none as files |

No image has a boot list of its own: the ROM's list says what's started and in what order,
and each name is taken from the image if it's there and from the ROM if not.

So under Tabula, with a game of the nine, **what's left of Tabula's on the IOP is what no
image replaces:** the restart itself, which reads the image from the disc and joins the two;
the start of the first modules; and the ROM's modules below the image's, which the image's
modules call by their public numbers and by whatever else passes between them at the start.
The ROM's list has 29 names. The ones no image of the ten replaces: EXCEPMAN, INTRMANP and
INTRMANI, SSBUSC, DMACMAN, TIMEMANP, HEAPLIB, EECONF, VBLANK, IGREETING, REBOOT, SIFINIT and
SECRMAN, and SYSMEM for the two earlier images. The exception and interrupt managers, the
bus's and the DMA controller's, the timers', the heap library and the vertical blank's are
libraries the image's modules call; SECRMAN is decision 3 below.

**That boundary is not the public one.** A module's imports are public and counted. What the
ROM's start hands SYSMEM and LOADCORE, and what LOADCORE expects of the modules started
before and after it, isn't in the census: it's Sony's own modules talking to each other.
Tabula's rule is that it's learned by watching what crosses, in the emulator, and never from
the modules' code.

**ttt is different, and is the first game.** Its image is the earliest of the ten and replaces four
modules, all above the core: the command layer, the file service's server, the drive's
driver and its server. Everything below stays the ROM's, which under Tabula is Tabula's own
core. Its ten modules ask 122 exports of 19 libraries, of which the core has 34:

```
cdvdman     11 asked,   6 not written      sifman       9 asked,   9: the library isn't there
dmacman      5 asked,   5: not there       sio2man     15 asked,  12 not written
intrman      9 asked,   6 not written      stdio        1 asked,   0
ioman        6 asked,   2 not written      sysclib      7 asked,   5 not written
loadcore     3 asked,   3: not there       sysmem       1 asked,   1: not there
mcman       13 asked,  13: the disc's own  thbase      11 asked,   4 not written
modload      1 asked,   1: not there       thevent      5 asked,   5: not there
secrman      3 asked,   3: not there       thsemap      5 asked,   5: not there
sifcmd       9 asked,   3 not written      timrman      7 asked,   4 not written
                                           vblank       1 asked,   1: not there
```

`scripts/asked-of-iop ttt <its disc>` prints the numbers. The census gave ttt two modules of
its own: it tells a module by a hash of its imports, and eight of ttt's ten import what a
module of the ROM's does.

**The core has to come apart where ttt's image cuts it.** Today the core takes the SIF's
commands, serves files and drives the disc in one piece. ttt brings its own SIFCMD, FILEIO
and CDVDMAN, and they call down: SIFCMD asks `sifman` for nine things, CDVDMAN asks
`intrman`, `dmacman` and `ioman` to add its device. So the core needs a `sifman` under its
own command layer, an `ioman` that devices are added to, and its own SIFCMD, FILEIO and
CDVDMAN as pieces that can be left out when an image brings them. The nine other games need
the same cut and more of it.

## What ttt does, in order

From the emulator's log of its start under BIOS 1.60, the BIOS's own screens left out:

1. `OSDSYS` opens `cdrom0:\SYSTEM.CNF;1` and reads the program's name. *Tabula's can: built.*
2. It starts the logo program from the ROM, which shows the logo and goes on. *Tabula
   shows no logo and has none to show: skipped.*
3. The IOP is restarted, and `cdrom0:\SCED_500.41;1` is loaded and started: LoadExecPS2.
   *Tabula's does: built.*
4. **The game restarts the IOP with its image.** New: the restart reads the image from the
   disc, starts Tabula's core, and starts the image's four modules in place of Tabula's.
5. It loads six modules from `cdrom:\IRX\`, through the image's CDVDMAN, which has added
   itself as the device: SIO2MAN, MTAPMAN, PADMAN, MCMAN, MCSERV, RSPU2DRV. New: the
   libraries above, as each asks.
6. It opens files of its own on the disc and reads them, shows its pictures, plays its
   sound, and reads the pads. The emulator's checkpoints for it are the logo, the character
   select and a fight.

## Proposed steps

Each is its own piece of work, checked in the emulator against Sony's BIOS running the same
thing, and none needs a console.

1. **A disc's files by name.** *Done* ([iop/cdrom.md](../iop/cdrom.md)).
2. **A program started from a disc.** *Done* ([osdsys.md](../osdsys.md)): `OSDSYS` reads
   `SYSTEM.CNF` and starts what it names, and LoadExecPS2 takes `cdrom0:`. ttt's own program
   is loaded and started this way already, and stops where step 5 begins.
3. **What crosses at the cut, watched.** *Done* ([iop/restart.md](../iop/restart.md)): a
   module of ours started by Sony's restart from an image of nobody's. It's handed nothing:
   no arguments, a thread, and the libraries of the list's modules before it. An image's
   file is taken only at a version no lower than the ROM's. What the image's modules then
   ask is by their imports, which `scripts/asked-of-iop` counts.
4. **The core in pieces:** `sifman` under the command layer, an `ioman` that takes devices,
   and SIFCMD, FILEIO and CDVDMAN as pieces an image can replace. The suites of milestone 1
   and 2 hold it: nothing they see should change. *Done for ttt's image:* the core's servers
   are clients of whichever SIFCMD is there, a module's device comes before the core's, and
   ttt's SIFCMD, CDVDMAN, CDVDFSV and FILEIO start and answer the game.
5. **The restart with an image:** the request names a file on the disc; Tabula reads it,
   and starts each of the list's names from the image or from its own. *Built*
   ([iop/restart.md](../iop/restart.md)) for the pieces the core can do without; ttt's image is
   read, its modules start, and the game loads its six modules from the disc; see step 6.
6. **The libraries ttt's modules ask for,** a family at a time, each watched under Sony's
   first as the threads were: event flags and the rest of semaphores, the interrupt
   manager's own calls, the DMA controller's, the timers', the vertical blank's, the module
   loader's. *So far:* event flags, semaphores, alarms, interrupt handlers, devices, memory,
   the DMA controller's five calls, the timers', and `secrman` for the emulator
   ([iop/secrman.md](../iop/secrman.md)). the vertical blank's handlers and waits, and in the EE's kernel the `$gp` a handler
   runs with ([ee-kernel/interrupts.md](../ee-kernel/interrupts.md)). **ttt's six disc modules
   load and start, and the game runs:** it polls the pads, drives its sound driver, and
   plays the fight of its demonstration, as it does under Sony's BIOS.
7. **ttt, run and compared** with its run under Sony's BIOS by what it does: the files it
   opens, the modules it loads, and the pictures at the emulator's checkpoints. *Done,* by
   `scripts/game-test ttt`, which runs the game both ways in the emulator with Project
   Emotion's steps of input for it (start at the title, ARCADE, then the character
   select). On Tabula and under Sony's BIOS 1.60 all three steps come; the second comes
   1.520 s after the first on Tabula and 1.532 s under Sony's, and the third 16.483 s after
   the second under both, to the cycle. The six lines the game's own modules print are
   the same. Ten seconds after the last step both show the character select, with the same
   character chosen and the same count on its clock; the rows above the moving background
   are the same pixel for pixel, and the background's lightning is at another moment.
   **Not compared:** sound, the memory card's use (Sony's run has an empty card file, and
   Tabula's none), and anything past the character select.
8. **The census, refined:** a game's count begun where its own program starts, so the
   browser's opens aren't in it; and a module told by its file as well as its imports.
   *Done:* Project Emotion's emulator notes what's asked before the game's program is
   opened apart, and `scripts/census` reads each game's disc for its modules. The ROM's
   files a game's run opens went from 21 to 8 and the ROM's modules at work from 45 to 34.
   `scripts/asked-of-iop` leaves out the libraries a disc's own modules have, and by it
   ttt asks nothing of the core that isn't written.
   Small, and can be done any time before step 7.

After ttt, the next is a game with an image that replaces the core, and that's a second
piece of watching: the start's handing-over to SYSMEM and LOADCORE. It's milestone 4's first
question, not this one's: [milestone-4.md](milestone-4.md).

## Decisions that were Naomi's

All five were agreed as proposed, 2026-12-13.

1. **ttt first?** It's the only one of the ten whose image leaves the core alone. The cost is
   that it proves less: a game that boots on Tabula's own threads and modules, which eight
   of the other nine would never use. *Proposed: yes,* because the pieces it needs (the cut,
   the restart with an image, the lower libraries) are needed by all ten.
2. **Does Tabula's core stay worth finishing?** Nine games in ten bring their own threads,
   module loader and file layer. Tabula's own are needed by ttt, by probes, by homebrew that
   brings no image, and by the BIOS's own programs. *Proposed: finish what ttt and the
   probes ask and no more,* and put the effort where no game brings a replacement.
3. **`secrman`.** ttt's own MCMAN imports three calls of it, and so do ffx's, jak's, gt4's
   and sotc's: the card's authentication. It's also a name in the ROM's list that no image
   replaces, so every restart starts the ROM's. Tabula writes no cryptography. In the emulator a
   library under that name could answer that every card is authenticated, with nothing
   computed, which an emulated card accepts; on a console Sony's own stays. The other choice
   is a library that says no card passes, and a game that sees no card. *Proposed: the
   first,* and it's yours to say, since it's the one place a game calls into what's been
   ruled out.
4. **Sound.** ttt's sixth module is its sound driver and drives the SPU2 itself. It needs
   nothing of Tabula's but its libraries. Nothing to decide unless the sketch meant
   otherwise.
5. **The order after step 2.** Steps 3 to 5 are the cut and 6 is breadth. *Proposed: as
   numbered,* since 6 can't be checked with ttt until 5 works.
