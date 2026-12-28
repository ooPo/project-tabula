# The DMA controller's library: dmacman

The library a driver sets up a DMA channel with.

**State, 2026-12-13:** the five calls a driver makes to set a channel up and start it.
`scripts/module-test dmac`, part of `make whole`, gets Sony's 38 lines from Tabula's image.
The getters and setters of single registers (4 to 27) and the three calls for the link's
channels (29 to 31) aren't written: nothing has asked for them.

**Held by:** `make whole` (`scripts/module-test dmac`).

**Watched, not measured:** `tests/modules/dmac/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10, on channels 5, 8 and 12, each put back as it was. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names
and numbers are PS2SDK's public ones (`dmacman.h`).

## What was watched

Each channel has four bits in one of the controller's two registers: 0xBF8010F0 for the
first seven, 0xBF801570 for the rest.

- **sceEnableDMAChannel** sets the fourth of them, and **sceDisableDMAChannel** puts it
  down: 7 became F, and B became 3.
- **sceSetDMAPriority** puts the number's low three bits in the other three: 5 made F into
  D, and 0x1B made it B.
- **sceSetSliceDMA** (channel, address, size, count, direction) answers 1 and writes the
  channel's three registers: the address's low 24 bits, the count's low 16 above the
  size's low 16, and a control of 0x40000200 to memory (direction 0) or 0x00000201 from it.
  A kernel address lost its top byte; a size and count of 0x12345 were written as 0x2345
  each. For channel 13 it answers 0 and writes nothing.
- **sceStartDMA** sets bit 24 of the control: 0x40000200 read 0x41000200 after, on a
  channel with nothing behind it.

**The register calls** (4 to 9, and 14 to 17): each writes or reads one of a channel's three
registers, or one of the controller's two, as it is; a channel there isn't reads 0. A
drive's driver in a game's image sets its transfers up with them. Watched and written
2026-12-13; the test has 47 lines.

## What Tabula does

`iop/dmac.c`, as watched. A channel number of 13 or more does nothing.

**As a module of its own** ([pieces.md](pieces.md)) its start writes 0x07777777 to both
controllers' words of priorities: every channel at the lowest and none of them on. In
the module's place after Sony's DMACMAN both read that, where the module before it had
found 0x0777F777 and 0x07BB7777 (`scripts/core-watch --case AFTER-DMACMAN`).
