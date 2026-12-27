# ROMVER

The file in the ROM that says which BIOS this is. Every program reads it: all ten games of
the census open `rom0:ROMVER`, and PS2SDK's start-up asks the IOP's heap service to load
`rom:ROMVER` ([census.md](census.md), [sif-and-iop.md](history/sif-and-iop.md)).

**State, 2026-12-12:** agreed and built: the image has the file, with the date of the
source's last commit.

**Held by:** nothing of its own. Every game of the census reads the file on its way up
(`scripts/game-test`).

**The form** is 16 bytes: a version in four digits, a letter for the region, a letter for
the kind of machine, a date as year, month and day, a new line and a zero. The SCPH-30001's
is `0110AC20000727`, and the bytes after it are 0x0A and 0x00.

## What Tabula's says (agreed with Naomi, 2026-12-12; the version hers, 2026-12-26)

`0200AC` and the date of the source's last commit: `0200AC20261226` as this is written.
Until 2026-12-26 it said `0160AC`.

- **The version is 0200:** the Sony BIOS whose behaviour Tabula gives. Programs don't read
  the number as a name. They hold it against Sony's numbers to choose what to work around,
  so a number of Tabula's own would be misread. Tabula is held to 2.00 since 2026-12-26
  ([plan.md](plan.md#toward-bios-200)): its records are an SCPH-70011's and 2.00's in the
  emulator, and where 2.00 hands a program something other than 1.60 did, Tabula gives
  2.00's. It said 0160 while it was measured on 1.10 and watched under 1.60.
- **The region is A,** the Americas, as the console and the BIOS that Tabula is held to. It's
  `REGION` in the Makefile: `make REGION=E` for Europe, `J` for Japan. The build remembers
  which it last was, so a plain `make` afterwards makes the American image again. Programs read it to
  choose between NTSC and PAL.
- **The kind is C,** a console as sold.
- **The date is the source's,** which is how an image is seen not to be Sony's: no ROM of
  Sony's has a date after the console's last.

## What was checked

PS2SDK's start-up was run with 0100, 0160 and 0230 in the file, and did the same each time
as far as a probe's run shows: the same lines, and no call the kernel hasn't got. So nothing
of PS2SDK's start hangs on the number here. What games do with it hasn't been looked into:
the census counts the opens, not what's done with the bytes.

## Open

- What games do with the version and the region.
- A PAL image's other differences: the display the kernel starts with, for one.
