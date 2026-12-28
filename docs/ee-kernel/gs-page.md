# The GS's first page of registers

The GS's registers that set up the display are at 0x12000000, and every program writes them
in user mode. The record of the kernel's TLB, `tests/results/tlb.txt`, has the entry for
that page **not valid.** That turned out to be the loader's doing, not the kernel's, and
this page is how it was found.

**State, 2026-12-12:** measured on the console, and settled: the page is the loader's doing,
and Tabula's kernel maps it.

**Held by:** `make test` (`scripts/probe tlb --tabula`), against the console's answers in
`tests/results/`.

## What a console showed

*Measured, 2026-12-12,* on the SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/gspage.c`, 10
answers in `tests/results/gspage.txt`. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers but for one that depends on what ran before. What was found:

- Entry 11 reads the same before and after a write in user mode: 0x00480015 for the first
  4 KB, not valid, and 0x00480057 for the next.
- The write returns all the same, with the program in user mode.
- Writes to the first page take three times as long as to the second: 110 of the bus
  clock's ticks each against 37.

So something takes the exception a write raises and does the write itself.

## Whose doing it is

**ps2mcp's.** The console's BIOS was read out the same day and run in Project Emotion's
emulator with no loader: there entry 11 has the GS's first 64 KB valid (0x0001E000,
0x12000000, 0x00480017, 0x00480415), a write goes straight through, and BIOS 1.60 has the
same. ps2mcp's stub changes the entry and keeps what a program writes, which is how it can
say what the display was set to; its protocol's document says it keeps those registers "by
another means".

For a day this page said the two BIOS versions differed. They don't: the record was a
console's kernel with a loader over it.

## What Tabula does

The kernel's own entry. `tests/results/loaders.txt` lists the answers in the records that
are this loader's doing, with the kernel's own beside each, and `scripts/probe --tabula`
holds Tabula to those.

Before this, Tabula had the record's entry and no answer to the exception, and eleven of
Project Emotion's GIF suites stopped at their first write.

## What it says about the other records

A record made under a loader shows the loader wherever the loader has changed something,
whatever the case is called. With the console's BIOS runnable in the emulator, a record can
be held beside the same probe run there with no loader, and what differs looked into. The
TLB's record differs in entry 11 alone, and in the addresses of nine entries that map
nothing.

## Open

- The pages the kernel's own table keeps a program from writing: 0x10001000, the last two
  timers, and 0x1000C000, the link's two DMA channels. Tabula has the same entries, and no
  answer to a write there. What Sony's kernel does with one isn't asked yet.
