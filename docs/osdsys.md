# OSDSYS: starting a disc's program

The first program the kernel starts: on Tabula it starts the program a disc names, and keeps
the play history on the memory card.

**State, 2026-12-13:** Tabula's OSDSYS starts the program a disc names, and has nothing
else: no browser, no settings, no logo. `scripts/boot-test`, part of `make whole`, starts
Tabula's image from the reset with a disc of nobody's in the drive, and the disc's program
finds what it found under Sony's BIOS 1.60: one argument, its own name as the disc's
`SYSTEM.CNF` gives it; thread 1; and its own disc's files.

**Held by:** `make whole` (`scripts/boot-test`, `tests/history/watch.py --tabula`). Sony's
side of the history: `make sony`.

**Watched, not measured:** in Project Emotion's emulator. Sony's 1.60 was given a console's
settings, since without them it stops at its first screen, as the console's own 1.10 did.

## What it does

1. Waits for the IOP to say it has started, and starts the link as a program's library does
   (`eeload/link.h`, which EELOAD uses too: no interrupt handler, nothing of PS2SDK's).
2. Opens `cdrom0:\SYSTEM.CNF;1` through the IOP's file service, reads up to 1,008 bytes, and
   closes it ([iop/cdrom.md](iop/cdrom.md)).
3. Finds the line `BOOT2 = ` and takes what follows as the program's name.
4. In an image with the cards' module, keeps the play history on the memory card
   (below).
5. Calls LoadExecPS2 with that name and no arguments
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
- **Sony's history folder has an `icon.sys` that isn't Tabula's to copy:** see below.

## The play history Sony's keeps

*Watched, 2026-12-16:* `tests/history/watch.py`, BIOS 1.60 in Project Emotion's emulator,
its 38 lines kept in `tests/history/watched.txt`. A game is started on cards whose history
was filled in beforehand with made-up names, and the file is read afterwards.

Before a disc's program starts, Sony's first program makes a folder on the card in slot
1, `BADATA-SYSTEM` on this console (the second letter is the region's: see below), with two files: an `icon.sys` of 1,776 bytes, the same
each time, titled "Your System Configuration", and **`history`, 462 bytes: 21 entries of
22.** That's 26 pages of the card written at every start.

| Bytes | What |
|---|---|
| 16 | the name of the disc's program, as `SCUS_973.28`, with zeroes after |
| 1 | how many times it's been started |
| 1 | 1 in a new entry |
| 1 | 0 in a new entry |
| 1 | 0, and left as it was |
| 2 | the day of the last start: the year less 2000 in the top seven bits, then four of the month, then five of the day. One day's value was seen, so the packing is the reading that fits it |

- **A game not in the file gets an empty entry, chosen by a number:** of the empty
  entries in order, the one at that number's remainder by how many there are. The ten
  census games each went to entry 15 of a formatted card, so the name has no part in it.
  One number fits all fifteen placements watched, from 21 empty entries down to 11, and
  one. **It was the same number at every start,** which in an emulator says only that
  every start is alike: on a console it's taken to be drawn anew.
- **On a full file the entry started the fewest times gives way;** of those, the one with
  the oldest day; of those, the first. The count comes before the day: each was tried
  against the other.
- **A game already in the file** keeps its entry. Its count goes up by one and its day
  becomes today's, even when the day kept was later. A count stops at 127, and one above
  that is brought down to it.
- **At 63 starts and only then the two bytes after the count change:** the first gains a
  bit and the second is that bit's number. From `01 00` came `11 04`, from `03 01` came
  `13 04`, and the count went to 64. From `7f 00` came `7f 07` and from `ff 07` the same,
  with the count left at 63. How the bit is chosen isn't known: it was bit 4 both times
  one was set.
- **The folder's second letter is the region's.** *Watched, 2026-12-16,* with one disc
  under four more of Sony's: the European 1.60 makes `BEDATA-SYSTEM`, and the Japanese
  1.00 `BIDATA-SYSTEM`, with the same two files. The Japanese 1.00's files have mode 8417,
  the older card protocol's; its folder is A027 like the others.
- BIOS 1.10 and the European 2.00 left no history in 40 seconds, and hadn't started the
  disc's program by then: with the settings they were given, which are 1.60's, they don't
  go to the disc in the emulator. So it isn't known whether they keep one.

What reads the file isn't shown here. No census game asks for it.

## The history as Tabula keeps it

`osdsys/history.h`, since 2026-12-16. `tests/history/watch.py --tabula`, part of
`make whole`, starts Tabula's image on the same 38 cards and holds the file to Sony's
record: 22 lines are the same, and 16 differ only in which empty entry or which clear bit
was drawn, which the check lets be any.

Before the disc's program is started, OSDSYS loads the ROM's `SIO2MAN` and `MCMAN`
([iop/card.md](iop/card.md)), reads `/BADATA-SYSTEM/history` if it's there, changes it by
the rules above, and writes it back. With no card, or one not formatted, it does nothing.

- **It's for an emulator's card, and guarded twice.** The card module is Tabula's own and
  isn't in an image made for a console, and without it OSDSYS is built with none of this.
  And where the IOP was running before Tabula's kernel was, as when a console's EE is
  handed over, it does nothing: there `rom0:XMCMAN` would be a card module of Sony's.
- **The number that draws an entry** is the processor's count of its own cycles. Sony's
  source of it isn't known.
- **The day** is read from the time the card module stamps the file with as it's made
  anew, which is the drive's clock: OSDSYS has no call for the clock itself yet.
- **The folder's name goes by the image's region,** `BADATA-SYSTEM`, `BEDATA-SYSTEM` or
  `BIDATA-SYSTEM`, as `REGION` is A, E or J when it's built ([romver.md](romver.md)).
- **The folder and files have the modes Sony's leaves,** A027 and 8497: OSDSYS asks for
  the newer card modules, `rom0:XMCMAN`, as Sony's does, and sets the folder's mode
  ([iop/card.md](iop/card.md)).
- **`icon.sys` is Tabula's own,** 964 bytes in the layout public documentation gives: the
  title Sony's has and nothing else. Sony's is 1,776 bytes, and its contents are Sony's.
- It adds about a second before a game's program is loaded.

## Open

- The disc's logo, the check of the disc, the browser, the settings: not built
  ([features.md](features.md)). Sony's browser and settings are watched in
  [osdsys-screens.md](osdsys-screens.md).
- A PlayStation disc's `BOOT`, and the `VER` and `VMODE` lines: not read.
- In the play history: how Sony's draws an entry and a bit; whether the day follows a time
  zone; and whether BIOS 1.10 keeps one: the image here stops in its first program
  whatever its settings ([osdsys-screens.md](osdsys-screens.md#open)). The European 2.00 does
  ([osdsys-screens.md](osdsys-screens.md#the-european-and-japanese-images)).
