# What a started program finds

What Sony's kernel tells a program about its memory and its first thread once PS2SDK's
start-up code has run, asked with calls that change nothing. Nothing is built for these yet.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/start.c`, whose
17 answers are the record in `tests/results/start.txt`. Project Emotion's emulator running
BIOS 1.60 gives the same 16; the other is the GS's interrupt mask as the loader left it.
`scripts/probe start` runs it again.

## What was found

- **GetMemorySize (0x7F) returns 33,554,432,** and BIOS 1.10 has the call.
- **EndOfHeap (0x3E) returns the bottom of the first thread's stack,** the same each time
  asked, and above the program. Under PS2SDK's start-up code the stack is 128 KB and ends
  4 KB under the top of memory, so the heap's end is 132 KB under it.
- The first thread's `gp` is the program's, its first priority 0 and its current one 1.
- **FlushCache (0x64) with 0 or 2 returns 2.** With 1 it stopped the console
  ([discoveries.md](../discoveries.md)).
- GetOsdConfigParam (0x4B) returns 0 and writes the settings' word, which was 0 on this
  console and in the emulator.

## Open

- The start-up code's own calls: InitMainThread (0x3C) and InitHeap (0x3D), what they
  return and what they set, and what a program's registers hold at its first instruction.
  This is the start-state table of [design.md](../design.md).
- The settings' word on a console set to something other than what this one is.
- FlushCache's other arguments.
