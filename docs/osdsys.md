# OSDSYS: starting a disc's program

**State, 2026-12-13:** Tabula's OSDSYS starts the program a disc names, and has nothing
else: no browser, no settings, no logo. `scripts/boot-test`, part of `make whole`, starts
Tabula's image from the reset with a disc of nobody's in the drive, and the disc's program
finds what it found under Sony's BIOS 1.60: one argument, its own name as the disc's
`SYSTEM.CNF` gives it; thread 1; and its own disc's files.

**Watched, not measured:** in Project Emotion's emulator. Sony's 1.60 was given a console's
settings, since without them it stops at its first screen, as the console's own 1.10 did.

## What it does

1. Waits for the IOP to say it has started, and starts the link as a program's library does
   (`eeload/link.h`, which EELOAD uses too: no interrupt handler, nothing of PS2SDK's).
2. Opens `cdrom0:\SYSTEM.CNF;1` through the IOP's file service, reads up to 1,008 bytes, and
   closes it ([iop/cdrom.md](iop/cdrom.md)).
3. Finds the line `BOOT2 = ` and takes what follows as the program's name.
4. Calls LoadExecPS2 with that name and no arguments
   ([ee-kernel/loadexec.md](ee-kernel/loadexec.md)): the IOP is started again, and the
   program is loaded from the disc and started.

With no disc, no such file, or no such line, it says so on the EE's serial port and sleeps.

## Where it differs from Sony's

- **Sony's shows a logo first,** from a program of the ROM's that reads the disc's first
  sectors, and loads the disc's program after it. Tabula has no logo, and nothing checks the
  disc.
- **Sony's checks the name against the drive's key for the disc** (Project Emotion's
  emulator makes that key from the name). Tabula asks the drive nothing of the kind, and
  starts whatever a disc names. It sends none of the drive's S commands.
- **Only `BOOT2` is read.** A PlayStation disc's `BOOT`, and the `VER` and `VMODE` lines,
  aren't.
- **Sony's makes the settings and the card's checks first,** and goes to the browser with no
  disc. Those are later work.

## The first game, today

Started with the census's first game's disc, Tabula's image reads its `SYSTEM.CNF`, loads
its program from the disc and starts it. The program opens a socket of the development
link's ([ee-kernel/deci2.md](ee-kernel/deci2.md)), asks the drive's servers two things, and
restarts the IOP naming its module image, which the core reads
([iop/restart.md](iop/restart.md)). The core stops at the image's SIFCMD, a piece it can't
leave out yet: [milestone-3.md](history/milestone-3.md)'s step 4.
