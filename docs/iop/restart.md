# The IOP's restart with an image of modules

**State, 2026-12-13: watched, not built.** What Sony's BIOS does when a program restarts
the IOP and names an image of modules on its disc, as nine games of the census's ten do
([milestone-3.md](../milestone-3.md)). `scripts/restart-test` has the record, 76 lines, the
same under BIOS 1.10 and 1.60 in Project Emotion's emulator. **Tabula's core starts again as
itself whatever the request says,** and gets 2 of the 76: it isn't one of `make whole`'s yet.

**Nothing here was measured on a console,** and nothing in it is from the ROM's code: the
image, the disc and the module in them are nobody's, made by `tools/mkrom --modules` and
`tools/mkiso` from `tests/restart/module.c`, which says what it finds when it's started.

## What was watched

**The request** is the command LoadExecPS2 was watched to send
([loadexec.md](../ee-kernel/loadexec.md)), 0x80000003, with a text: the ROM's own program
for it and what to start with. The BIOS's own requests name files of the ROM,
`rom0:UDNL rom0:OSDCNF` and `rom0:UDNL rom0:EELOADCNF`; the census's first game sends
`rom0:UDNL cdrom:\IRX\IOPRP165.IMG;1`; and many programs send no text at all.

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

## What Tabula's has to do

- Read the request's text: the second word names a file, on `rom0:`, `cdrom:` or
  `cdrom0:`, which the core can already read ([cdrom.md](cdrom.md)).
- Keep the image through its own restart: it's read before the core starts again, and the
  core as it is clears itself on the way.
- Give its own pieces the names and versions of the BIOS it stands for, so that the same
  images replace the same pieces, and start a file of the image's in place of each it has.
- Be in pieces where images cut: [milestone-3.md](../milestone-3.md)'s step 4.

## Not known

- What an image's own boot list does. None of the ten games' has one.
- What Sony's does with an image whose module can't be loaded or linked.
- Whether a date decides between two files of the same version.
- A console's own answer: the test is an ordinary program with a disc of its own, and
  restarting the IOP is what every game does, but a missing image there costs the
  console's button.
