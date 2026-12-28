# The SIF calls

The kernel's side of the link to the IOP. The calls: SifStopDma 0x6B, SifDmaStat 0x76,
SifSetDma 0x77, SifSetDChain 0x78, SifSetReg 0x79 and SifGetReg 0x7A. What goes over the link,
commands and remote calls, is a program's library's and not the kernel's
([sif-and-iop.md](../history/sif-and-iop.md)).

**State, 2026-12-12:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe sif --tabula`) and `make whole` (`scripts/probe
sifdma --tabula --whole`).

*Measured, 2026-12-12,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/sif.c` (25
answers, nothing sent) and `probes/sifdma.c` (9, a transfer made twice). **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers but for those that are as the loader left things. Project Emotion's
emulator running BIOS 1.60 gives the same but for what the loader left. **Every case uses the
link the probe's loader is on,** so only what couldn't break it was asked. The rest is
*watched:* seen in the emulator under BIOS 1.60, by `experiments/2026-12-12/sif/watch`, and
marked so below.

## What was found

**The numbers.**

- SifGetReg of 1 to 4 gives the link's four registers as they stand: as started, 1 was 0, 2
  the address of the IOP's buffer for commands (0x19600), 3 was 0x10000 and 4 was 0x70000
  under ps2mcp (0x30000 in the emulator, started by the BIOS).
- 0x80000000 to 0x8000001F are numbers the kernel keeps: one set to 0x1234 read back so.
  0x80000020 isn't one: set, it read 0. As started 0x80000000 held the IOP's buffer's
  address, 0x80000001 an address in the loader and 0x80000002 was 1: a program's library's
  doing, since they're its to use.
- Any other number reads 0: 0, 5 to 8 and 0x7FFFFFFF did, and 8 after being set.
- SifSetReg returned 0 in every case measured.
- *Watched:* the four registers each take a set their own way. 1 is written, and what it
  then holds comes back. 2 is left alone, and 0 comes back. 3 has the bits given set, 4 is
  written as the hardware takes a write from the EE, which clears the bits given, and each
  returns what the register then holds. Setting 0x80000000 leaves register 2 as it was.

**Transfers.**

- SifDmaStat of an id never given, 0, -1 and 0x12345678, is -1.
- SifSetDma returns an id that isn't 0, and a second call a different one. The low byte was 1
  with one transfer in the call, and the next byte up was one more in the second call:
  0x771201 then 0x771301 on the console, 0x1301 then 0x1401 in the emulator.
- SifDmaStat of a transfer of 64 bytes was -1 by the call after SifSetDma, and stayed -1
  after another transfer.
- *Watched:* SifDmaStat is 1 for a transfer of 64 KB asked about at once, and for another
  given while the first went. The id's low byte is 2 for two transfers in a call. The byte
  above went up by 2 for a call of two, and also for a call of one made while another
  went. A call of no transfers returns an id with a low byte of 0. While a transfer goes,
  channel 6's control reads 0x184 under the tag's bits, and 0x84 when it's done.
- *Watched:* channel 5's interrupt and channel 7's are let through as started, and channel
  6's isn't: nothing is told when a transfer out ends.

**The way back.**

- *Watched:* SifSetDChain returns 0x184, and channel 5's control then reads 0x184 with no
  count: going, in chain mode. SifStopDma returns 0 and leaves it 0x84: stopped.

## What Tabula does

In `ee/sif.c`: the numbers as above, with register 3 set to 0x10000 at the kernel's start;
SifSetDChain and SifStopDma as watched; and transfers by a chain of the kernel's own tags on
channel 6, with ids that count the pieces given. Each piece goes as Sony's kernel was
watched to send it: the IOP's tag and up to seven quadwords of the data, copied into a
buffer of the kernel's from memory and not through the cache, in one run of the channel, and the rest of a longer piece by a
second tag from where it is. The first form, the IOP's tag by one tag and the data by the
next, worked in the emulator and not on the console
([discoveries.md](../discoveries.md)). `scripts/probe sif --tabula` gets the
console's answers but for what the loader left. `sifdma` needs an IOP, and gets the console's
answers from Tabula's own (`make whole`, [sif-and-iop.md](../history/sif-and-iop.md)).

**One thing is its own way.** Sony's kernel takes a transfer while another goes and sends it
after. Tabula's waits in the call, with interrupts off, for the one before to end, and then
starts the new one. It keeps nothing between calls that way, and the IOP takes what's sent
whatever the EE is doing, so the wait ends. What a program could see of it: the id's
second byte goes up by one for such a call and not by two, and SifDmaStat never says 1 of
two ids at once.

Of a transfer's attributes, three are acted on: the IOP is interrupted, its transfer ends,
and the piece is sent from the scratchpad. The EE's own interrupt and the two others in
PS2SDK's `sifdma.h` are ignored.

## Open

- What Sony's does with more transfers given than it has room for. PS2SDK's library tries
  again when SifSetDma returns 0, and Tabula returns 0 for more than 32 in a call.
- What the id's upper bytes do in the end: 0x77 was the highest byte seen.
- SifStopDma's return, seen once. And whether it does anything to channel 6.
- The three attributes ignored.
- Whether a console's kernel sets register 3 itself or its IOP's start asks for it.
