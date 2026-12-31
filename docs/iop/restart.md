# The IOP's restart with an image of modules

The IOP started again by a program with an image of newer modules, as nearly every game
does.

**State, 2026-12-13: built, for the pieces the core has nothing of.** What Sony's BIOS does
when a program restarts the IOP and names an image of modules on its disc, as nine games of
the census's ten do ([milestone-3.md](../history/milestone-3.md)), and what Tabula's core does.
`scripts/restart-test` has the record, 164 lines of BIOS 2.00 in Project Emotion's emulator,
and Tabula's image gives all 164: it's one of `make whole`'s. The first five cases' 90
lines were the same under 1.10 and 1.60.
An image may bring its own SIFCMD, CDVDMAN and FILEIO, as the census's first game's does,
and that game runs on it; **an image with a module for any other piece of the core stops
the core,** with a line that names it. An image that brings its own LOADCORE replaces the
core altogether, and is [corestart.md](corestart.md)'s and [pieces.md](pieces.md)'s.

**Held by:** `make whole` (`scripts/restart-test`).

**Nothing here was measured on a console,** and nothing in it is from the ROM's code: the
image, the disc and the module in them are nobody's, made by `tools/mkrom --modules` and
`tools/mkiso` from `tests/restart/module.c`, which says what it finds when it's started.

## What was watched

**The request** is the command LoadExecPS2 was watched to send
([loadexec.md](../ee-kernel/loadexec.md)), 0x80000003, with a text: the ROM's own program
for it and what to start with. The BIOS's own requests name files of the ROM,
`rom0:UDNL rom0:OSDCNF` and `rom0:UDNL rom0:EELOADCNF`; the census's first game sends
`rom0:UDNL cdrom:\IRX\IOPRP165.IMG;1`; and many programs send no text at all.

**A module may ask too,** with `modload`'s ReBootStart and the same text. *Watched,
2026-12-27,* under BIOS 2.00: a module loaded from the disc (`tests/restart/asker.c`) asks
from a thread with the first case's text, and what follows is the first case's line for
line, the image's module started in the list's place and the IOP back for the program.
The program first puts down what SifIopReset puts down on its side, since nothing has
asked on its side. It's how ps2mcp 2.0.0's module restarts the IOP when its host asks for a
restart from ROM. The call's second argument was 0, and nothing is known of another.

**An image is a ROM's directory and files** with a first file of no bytes. The ROM's
`EELOADCNF` is one that holds only a boot list. The ten games' images hold modules and no
list.

**What's started is the ROM's boot list, name by name,** and for each name the image's file
is taken in place of the ROM's **only if the image gives it a version no lower than the
ROM's.** The versions are in the directory's file of extra information, `EXTINFO`:

- A module in the image as `SECRMAN` at version 1.3, the ROM's own, was started, and at 1.2
  wasn't: the ROM's was, with nothing said.
- As `FILEIO` with no version, or with a date and no version, it wasn't started; at 1.1,
  the ROM's own, it was.
- As `IGREETING`, which the ROM gives no version, it was started with none.
- Under a name the list doesn't have, it wasn't started, at any version.

**A module of the image's is started with no arguments,** not its name either, on a thread,
with the libraries of the modules before it in the list there and those after it not. In
IGREETING's place, the twentieth: the memory manager, the module loader, exceptions,
interrupts, the bus, DMA, timers, the C library, the heap, threads with their five
libraries, the vertical blank, files, modules' loading, printing and the SIF's lower layer;
not the SIF's commands and not the drive. In SECRMAN's, the twenty-eighth: those two also.

**A module that returns that it doesn't stay is let go,** and the restart goes on.

**The EE sees the IOP back before the list is through:** the program's wait ended before
the ROM's later modules had printed their names. What it asked next was answered.

**An image that isn't on the disc stops the IOP for good.** The request is taken and the
IOP never says it's back; the program waits for ever. No message.

**No text at all** restarts the IOP with the ROM's own list.

**A library is found by its name and its version's first number.** A module that asked for
the C library, which is 1.1, found it asked at 1.0, 1.1 and 1.2, and not at 0.1 or 2.1.

## What Tabula's does

`iop/boot.c` has the core come up as **a list of pieces under the names and versions of the
ROM's boot list,** the versions BIOS 2.00's, which are 1.10's too (read from both ROMs'
directories, 2026-12-26). Each piece adds its libraries as it starts, so
a module finds what it found under Sony's at the same place in the list.

- **The request's text is read.** Its second word names a file. One of the ROM's is one of
  Sony's own lists, and the core's own list is used. Any other is an image: the core reads
  it through its own file calls ([cdrom.md](cdrom.md)) to the top of the IOP's memory, over
  whatever was there, with every other thread held, leaves a note of where it is, and starts
  again. The reading is done on a thread, since the drive's driver waits on its interrupt.
- **Each piece is the image's file if it has one at a version no lower,** started from
  where it lies with no arguments, on a thread of its own, and let go if it says it doesn't
  stay. A file under a name the list hasn't is never looked for.
- **The image's memory is lent again** once the list is through.
- **An image that can't be read stops the core,** with a line saying so, and the EE waits
  for ever, as under Sony's.
- **The EE is told the IOP is up at the end of the list,** in EESYNC's place. Sony's tells
  it earlier, before its later modules have started; here every server is there by then.

**Pieces an image can take the place of so far:** IGREETING, CDVDFSV, SIFINIT and SECRMAN,
the ones the core does nothing for or can do without, and **SIFCMD, CDVDMAN and FILEIO.** For any other the
core says which and stops. Lifting that, piece by piece, is
[milestone-3.md](../history/milestone-3.md)'s step 4.

**SIFCMD, the first real cut.** The core's own servers (loading, memory, files, the card,
the drive's two) and its answer to the restart's request no longer touch the link: they're
clients of `sifcmd`'s library, by whichever SIFCMD is registered (`iop/servers.c`). Under
it are the handlers of interrupt lines and event flags
([interrupts.md](interrupts.md)) and the link's lower layer ([sifman.md](sifman.md)). The
census's first game's image brings Sony's SIFCMD, CDVDMAN, CDVDFSV and FILEIO. All four
start on Tabula's core, the core's servers register with that SIFCMD, and the game's
commands, binds and calls are answered through it: its first drive call gets the answer it
gets under Sony's BIOS. The game then loads its six modules from the disc, by Sony's
drive driver, and runs ([milestone-3.md](../history/milestone-3.md), step 6).

**What it took, each watched first:** a module's device comes before the core's own of its
name ([devices.md](devices.md)), so the image's `cdrom` is the one that's read; memory,
modules and stacks at plain addresses ([memory.md](memory.md)), because a SIFCMD tells the
EE its buffer's address as it is; semaphores and alarms ([semaphores.md](semaphores.md));
the link said to be up, and its way in opened, when the lower layer starts, before any
SIFCMD; and the system's flag below.

**When the EE is told the IOP is up.** Sony's FILEIO waits in its start for the EE's side
of remote calls, and a program waits to be told the IOP is up before it starts that side.
So with a FILEIO from an image the EE is told at SIFINIT's place, just before it, and
otherwise at the list's end as before.

**What kind of start this was** (loadcore's QueryBootMode): Sony's has one boot mode, the
fourth. A module loaded by a program after the reset finds the word 0x00040000 there
(`tests/modules/state`), and one started from an image's list finds 0x00040003. Tabula
answers those two; what the low bits say, and what a restart with no image gives, isn't
known.

**The system's flag** (thbase's GetSystemStatusFlag) is an event flag of the kernel's own.
A module started from the list finds 0x208 set in it, early in the list and late; a module
a program loads after its side of the link is up finds 0xB01. Sony's SIFCMD waits on bits
of it: made with 0xB01 from the start, as Tabula's first was, that SIFCMD took the EE to
have said where it takes commands and sent its first command to address 0. Tabula's starts
at 0x208, its own SIFCMD sets 0x100 when the EE says where its buffer is and 0x800 when it
asks for remote calls, and the list's end puts 0x008 down and sets 0x001. Which bit says
what is taken from the two readings and from what made Sony's SIFCMD wait, not watched bit
by bit.

**Libraries that are there by name alone:** a module finds `excepman`, `ssbusc`, `dmacman`,
`heaplib`, `thevent`, `thsemap`, `thmsgbx`, `thfpool`, `thvpool`, `vblank`, `modload` and
`sifman`, as it does under Sony's, and none has a function written yet: a module that calls
one stops the core with a line. They're step 6's.

**Before its restart, a game asks the ROM's own drive servers a little.** The census's
first game makes two calls, watched on the link under BIOS 1.60, and `iop/cdvdfsv.c`
answers those two as Sony's did: the start, and the drive's S command 0x22, for which
nothing is sent to the drive. Another game asks the S server's call 3 with nothing sent,
and under BIOS 1.60 got 0x12 for its disc, a CD: the disc's type, which is what's answered
here, from the drive's register. Under BIOS 1.60 that game's call to the start server came
back as 1, 0x20B, 0x20B, 0, where Tabula's answers 1 and zeros; what the two numbers are
wasn't looked at.

**And the ROM's file service a call it hasn't got.** Two games make call 0xFF of the file
service before their restart; their own newer one answers it. Sony's ROM's prints that it
doesn't recognize the code, and what comes back starts with 0. So does Tabula's. It also asks eighteen times for a server Sony's hasn't got,
0x80000596, and goes on.

**A restart asked while a game's own core runs** isn't the core's to answer: nothing of
Tabula's is running but its module files. REBOOT's file (`iop/modules/reboot.c`) registers
for the request's command with whichever SIFCMD is there, and when it comes leaves the
request's text as a note in the last bytes under 0x20000 (`iop/again.h`) and jumps to the
ROM's reset. Tabula's core starts as from a reset, and at the end of its list, before it
tells the EE it's up, finds the note: if the text names an image, it restarts with it as
it would have had the request come to itself. So such a restart goes through the reset
twice, and the EE hears of the IOP once. A game that starts another program of its disc
from under its own core does this: the loader's restart names the ROM's list, and the new
program's own names its image.

## Not known

- What an image's own SYSMEM and LOADCORE are handed is in [corestart.md](corestart.md).
- What Sony's REBOOT does under a game's own core, and so whether the file here could be
  checked inside Sony's BIOS: it leaves a note only Tabula's core reads.
- What an image's own boot list does. None of the ten games' has one.
- What Sony's does with an image whose module can't be loaded or linked.
- Whether a date decides between two files of the same version.
- A console's own answer: the test is an ordinary program with a disc of its own, and
  restarting the IOP is what every game does, but a missing image there costs the
  console's button.

**A restart's names are opened by the IOP that starts** (watched, 2026-12-14, BIOS 1.10
and 1.60, by a test since removed with the IOP's hand-over, 2026-12-31): with the module to run first, or the image, on a device
a module had added, the device was never opened and the IOP didn't come back
([../console-iop.md](../history/console-iop.md)).
