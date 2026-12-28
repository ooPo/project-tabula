# The link's lower layer for modules: sifman

How a module sends memory to the EE and learns that it went.

**State, 2026-12-13:** a module can send memory to the EE's, ask whether a send has ended,
read and set the two words of flags and the two buffer addresses, and ask whether the link
is up. `scripts/module-test sifman`, part of `make whole`, gets Sony's 18 lines from
Tabula's image. Written so that a game's own SIFCMD module can sit on it; the core's own
layer of commands doesn't go through it yet.

**Held by:** `make whole` (`scripts/module-test sifman`).

**Watched, not measured:** `tests/modules/sifman/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. The calls' names and numbers are PS2SDK's public ones
(`sifman.h`). Only calls that leave the link as it was were made, since the ROM's layer of
commands goes on using it: sceSifInit, sceSifSetDChain and sceSifSetSubAddr weren't called.

## What was watched

- **sceSifCheckInit** answers 1 once the link is up.
- **The flags.** A bit the EE set is found by sceSifGetMSFlag. **sceSifSetMSFlag with that
  bit puts it down,** for the IOP and for the EE: the IOP's write to the EE's word clears.
  sceSifSetSMFlag sets a bit in the IOP's word, and the EE reads it.
- **The buffers.** sceSifGetSubAddr is the address the IOP takes commands at.
  sceSifGetMainAddr answered 0 with the EE's layer of commands up: where the EE takes
  commands is told to the IOP in a command, and that word isn't where it's kept.
- **sceSifSetDma** with one piece and with two answers a number that isn't 0, a different
  one each time, and all of it arrives. A piece of 40 bytes arrived with the byte after it
  changed: a piece goes as whole sixteens.
- **sceSifDmaStat** right after the send, with interrupts off, answered 0 or more: not
  ended. After two thousandths of a second it answered -1, and so did a number never
  given.

## What Tabula does

`lib_sif_send` waits for the way out to be free, makes the chain of up to 32 pieces and
starts it. The number it answers counts sends. `lib_sif_sent` answers 0 for the last send
while the channel is going and -1 otherwise. A piece with the attribute that interrupts
the EE (4, PS2SDK's `SIF_DMA_INT_O`) goes with the tag that stops the EE's channel, which
is how a command is told from memory.

**Not as Sony's, or not known:** Sony's send returns at once and queues; Tabula's waits
for the send before it. What sceSifDmaStat's answers above 0 mean wasn't watched. The
attributes 1, 2 and 8 aren't looked at.
