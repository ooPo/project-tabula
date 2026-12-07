# Discoveries

What was expected, what a console or the emulator said, and what it took to see, as it
happens. The newest is last. *Measured* is a console's answer; *seen in the emulator* is
Sony's BIOS run by Project Emotion's emulator, which shows what its code does but is one
version of it, 1.60, where the console here has 1.10.

## The ROM is read at about 4.4 MB a second, by either processor, cached or not

*Measured, 2026-12-07,* on an SCPH-30001 with ps2mcp's `measure`: 64 loads between two readings
of the clock, from the ROM and from main memory, and the difference taken
([experiments/2026-12-07/rom-speed](../experiments/2026-12-07/rom-speed)).

| | The EE, in its cycles | The IOP, in its cycles |
|---|---|---|
| A word through KSEG1, more than main memory's | 335 | 27, which makes 34 with main memory's own 7 |
| A byte through KSEG1, more than main memory's | 130 | 3 |
| Eight bytes through KSEG1, more than main memory's | 590 | |
| A cache line through KSEG0, more than main memory's | 4,120 for its 64 bytes | 26 for its one word |
| The same address again through KSEG0 | nothing more | nothing more |

The EE pays about 65 of its cycles for each byte, whether the bytes are a word asked for or a
cache line being filled, and the IOP about 8.5 of its own: 4.5 and 4.3 MB a second. It's one
ROM on one bus, and both processors wait for it alike. The IOP's figures agree with Project
Emotion's, which had 34 a load.

What it means for the image:

- **Copying all 4 MB takes about a second.** A boot that copies what it runs is cheap.
- **Nothing hot can run from the ROM uncached.** An instruction fetched through KSEG1 costs
  the IOP 33 cycles where a cached one costs 1.
- **Through KSEG0, code runs at full speed once it's in the cache,** and pays the ROM's price
  for every line that isn't: on the EE 4,120 cycles for 16 instructions, on the IOP at least
  33 for 4 (its instruction lines weren't measured, loads can't fill them). The IOP's cache
  is small: Project Emotion measured straight-line code slowing past 2,048 instructions. So code that runs once, or rarely, could stay in the ROM and save
  the IOP's memory, and anything that loops over more than the cache holds can't.
- **This is the emulator's form only.** On a console Tabula's image is in main memory, and
  the ROM's speed doesn't come into it.

## The IOP is restarted by a jump into the ROM, at IOPBOOT and not at the reset's address

*Seen in the emulator, 2026-12-07,* under BIOS 1.60, by counting every jump the IOP makes from
main memory into the ROM. The expectation was one of two: that a restart is the IOP's modules
loading themselves again, in memory, or that it goes through the reset's address,
`0xBFC00000`. It's neither. Nothing ever jumps to `0xBFC00000`. Each restart is a jump to
`0xBFC4A000`, which is where the ROM's file `IOPBOOT` begins: once on the way to the browser
with no disc, and four to six times in each of the ten games from its reset
([census.md](census.md)). The only other place memory jumps to in the ROM is `0x3A4` into
the same file, about as often.

*Measured, the same day:* the console's 1.10 has `IOPBOOT` at the same place and the same
size, and `REBOOT` and `UDNL` of the same sizes as 1.60's, read from its directory. Its
restart wasn't watched.

What it means: **a restart leaves memory for Sony's code in the ROM, at a fixed address, and
that code builds the IOP's kernel again.** A program doesn't make the jump itself. It asks, by
a SIF command, and a module of the ROM's makes it. So:

- With Sony's IOP kept, as in milestone 2, a restart brings Sony's IOP back, which is what's
  wanted, and the EE's kernel isn't touched by it.
- With Tabula's IOP, the request arrives at Tabula's own module, which never needs to make
  that jump. A game's modules would have to jump into the ROM by address to get past it, and
  none of the ten games' did anything but through the ROM's own modules.
- In an emulator the image is the ROM, and `0xBFC4A000` is whatever Tabula puts there.

Still to see: which module makes the jump (`UDNL`, by every sign, loaded by `REBOOT`), and a
console's restart watched, which wants a program that survives one.
