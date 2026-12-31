# What a started program finds

What Sony's kernel tells a program about its memory and its first thread once PS2SDK's
start-up code has run, asked with calls that change nothing.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe start --tabula`), against the console's answers in
`tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/start.c`, whose
19 answers are the record in `tests/results/start.txt`. Project Emotion's emulator running
BIOS 1.60 gives the same 18; the other is the GS's interrupt mask as the loader left it.
`scripts/probe start` runs it again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers but for the two of the settings' call (below).

## What was found

- **GetMemorySize (0x7F) returns 33,554,432,** and BIOS 1.10 has the call.
- **EndOfHeap (0x3E) returns the bottom of the first thread's stack,** the same each time
  asked, and above the program. Under PS2SDK's start-up code the stack is 128 KB and ends
  4 KB under the top of memory, so the heap's end is 132 KB under it.
- The first thread's `gp` is the program's, its first priority 0 and its current one 1.
- **FlushCache (0x64) with 0 or 2 returns 2.** With 1 it stopped the console
  ([discoveries.md](../discoveries.md)), and did again on the SCPH-70011 on 2026-12-31,
  in the thread's form and in the handler's made by a thread
  (`experiments/2026-12-31/iflush`): the call doesn't come back and no thread of the
  program runs after, though interrupts are still taken. A word the program had stored
  just before read as it was before the store, so what the data cache held unwritten
  looks to have been thrown away, the program's stack with it. With 0 and with 2, in
  both forms, it came back there in 1,800 to 3,000 cycles.
- GetOsdConfigParam (0x4B) returns 0 and writes the settings' word, which was 0 on the
  first console and in the emulator: a program started this way comes before Sony's first
  program has set it. On the SCPH-70011, where ps2mcp is started from the card after it,
  the word was set: 0xE201401B, and the four bytes of the second pair 02 70 02 01
  (2026-12-29), which Tabula's kernel is given when it's handed that console
  ([console.md](../console.md)). A disc's program, started after, got 0x21C12010 in the emulator
  ([osdsys-screens.md](../osdsys-screens.md#what-the-settings-ask-of-the-drive)).
- **A second pair of calls, SetOsdConfigParam2 (0x6E) and GetOsdConfigParam2 (0x6F),
  sets and gets bytes the kernel keeps,** by a size and a place among them. *Watched,
  2026-12-17,* by a disc's program under Sony's 1.10 and 1.60 in the emulator
  (`tests/boot`, held by `scripts/boot-test` in `make whole`): they were zeros, 128 were
  got at once, eight set were got back, and each call returned 0. The record since is
  BIOS 2.00's, where the first four were 02 00 02 01 and the word 0x21C14010: its first
  program sets them, the second byte from the clock's options in the console's settings,
  and Tabula's sets the same (`osdsys/settings.c`). What the other three say isn't known. How many are kept wasn't found;
  Tabula keeps 128. PS2SDK's start-up code asks for them when bits 13 to 15 of the first
  word aren't 0, which they are once a first program has set it.
- **GsPutIMR (0x71) returns the mask there was,** which is what GsGetIMR (0x70) returns:
  0xFF00 under ps2mcp. Only putting back the mask it had was asked.

## The registers at a program's first instruction

`probes/entry.c` starts ahead of PS2SDK's start-up code and keeps all the registers, which
are in `tests/results/entry.txt` as the console had them. **They're the loader's leftovers,
and a PS2SDK program needs none of them.** Under ps2mcp's loader `$gp` was 0, `$sp` the
loader's own stack and `$ra` an address in the loader. As Project Emotion's emulator starts
a file under BIOS 1.60 every one of them differs, and the same programs run from both. So
there's no table of start values for Tabula to match for these programs: what a program
gets, it gets from the start-up code's own calls. What ExecPS2 hands a program, `$a0` and
`$a1` for its arguments and `$gp` and `$sp` as asked, is for when Tabula has ExecPS2.

## What Tabula does

The calls above answer as the console's did (`scripts/probe start --tabula`), in
`ee/thread.c` and `ee/syscall.c`. FlushCache returns 2 and
empties the cache asked for with the processor's own operations, on both ways of every
line: the data cache, written back, for 0, and the instruction cache for 2, which are
PS2SDK's names for the two. For 1 it does nothing. At first it did nothing at all, and a
test of Project Emotion's that times a load from a cache just emptied got 4 cycles for the
console's 36.

## Open

- What InitHeap (0x3D) returns. InitMainThread (0x3C) returns 0x2A0 under the stack's
  top and fills in the program's arguments ([exec.md](exec.md)).
- The settings' word on a console set to something other than what this one is.
- FlushCache's other arguments on a console (its form for a handler returned 2 for all four in the emulator, [small.md](small.md)), and how long Sony's takes: Tabula's hasn't been held to it.
