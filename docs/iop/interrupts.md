# Interrupt handlers and event flags

A module's handlers for the IOP's interrupt lines, and the event flags they wake threads
with.

**State, 2026-12-13:** a module gives a line a handler and lets it through, by intrman's
six calls, and the core's own drivers take their lines the same way. `scripts/module-test
intr`, part of `make whole`, gets Sony's 59 lines from Tabula's image. Event flags are
watched, 35 lines (`scripts/module-test events`).

**Held by:** `make whole` (`scripts/module-test intr`, `scripts/module-test events`).

**Watched, not measured:** `tests/modules/intr/module.c` and `tests/modules/events/module.c`
in Project Emotion's emulator, under the console's own BIOS 1.10; the first gave the same
under 1.60. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. The calls' names and numbers are PS2SDK's public ones (`intrman.h`,
`thevent.h`).

## Interrupt handlers: what was watched

The module takes the third timer's line, 6, which nothing else was seen to use, and sets
the timer by its registers so the line is raised about every 54 microseconds.

**Which numbers are lines.** 0 to 45, and 62 and 63: 26, 31, 44 and 45 took a handler, and
46, 47, 48, 64 and -1 answered -101. 49 to 61 weren't tried. Line 43, the link's way in,
answered -104: the ROM's SIFCMD has it. 0 to 31 are the interrupt controller's bits. 32 up
are the DMA controller's channels, which all come in on line 3.

**RegisterIntrHandler** answers 0, and -104 for a line that has a handler. Its `mode`, 0 to
3, made no difference that was seen.

**A line isn't let through until EnableIntr.** With a handler and the timer going, the
handler wasn't called once. EnableIntr answers 0, for a line with no handler too.

**The handler** is given what was registered with it, and is in an interrupt as
QueryIntrContext has it. **A handler that answers 0 has its line stopped:** it wasn't
called again until the line was let through again, and then once. One that answers 1 goes
on being called.

**DisableIntr** answers 0 and writes the line's number where it's told to. Of a line that
isn't let through, with a handler or without, it answers -103 **and writes -103 there**.

**Only the low byte of the number is the line, for EnableIntr and DisableIntr.** Sony's own
SIFCMD lets its line through as 0x22B, 43 with 0x200 added. With 0x100, 0x200 or 0x400
added the line was let through and stopped as without, and DisableIntr wrote the plain
number. RegisterIntrHandler doesn't take them: -101.

**On a DMA channel's line the added bit sets one more bit in the controller's word,** and
stopping the line leaves it set. Watched on three channels with nothing going (37, 41
and 45), each with 0, 0x100, 0x200 and 0x400 added:

| Channel | Added | Set by EnableIntr | Left by DisableIntr |
|---|---|---|---|
| one of the first seven (37) | 0x100 | the channel's bit from bit 16, and its bit from bit 0 | its bit from bit 0 |
| one of the other six (41, 45) | 0x200 | the channel's bit from bit 16, and its bit from bit 7 | its bit from bit 7 |
| any | anything else | the channel's bit from bit 16 | nothing |

The second is how SIFCMD has the link's way in interrupt when a tag asks for it: bit 10
of the second controller's word, for channel 10.

**The DMA controllers' line is answered until no channel's flag is up.** The line is
raised once, as the first flag goes up. A flag that goes up while another channel's
handler runs raises nothing, and if it were left up no later one would raise anything
either: every DMA interrupt after it would be lost. The core answered each flag it found
once and went back, which the core's own drivers never tripped over and a game's did: its
pad module's first call never came back, three flags up and the line quiet
([pieces.md](pieces.md)). Not watched under Sony's as such; it's what the line's being
raised once asks for.

**ReleaseIntrHandler** answers 0, and -105 when there's none.

**CpuDisableIntr** answers 0, and -102 when interrupts are off already. CpuEnableIntr
answers 0 either way.

**A thread woken from a handler** with iWakeupThread, which answers 0, runs after it: fifty
times in five thousandths of a second.

## What Tabula does

`iop/intr.c` keeps a handler for each line. At an interrupt, every line that's raised and
let through is put down and its handler called, the lowest first; line 3 is the DMA
controller's, and each channel that says it has ended and is let through is put down in
the controller's register and its line's handler called. A handler that answers 0 has its
line stopped.

The drive's driver, the pad port's and the link's way in register and enable theirs
through the same calls. So a module that takes one of those pieces' place takes its line
too, and one that asks for a line a piece of the core's has is answered -104, as under
Sony's.

**Not as Sony's, or not known:** `mode` isn't looked at, every handler runs with all of
what was running kept. Whether Sony's puts a DMA channel's ended bit down before the
handler or leaves it to the handler wasn't watched; Tabula's puts it down. Lines 49 to 61
are taken not to be lines.

## Event flags: what was watched

An event flag is 32 bits. `tests/modules/events/watched.txt` has the lines.

- **CreateEventFlag** answers a number above 0. Attributes that aren't 0 or 2 are refused.
  The flag starts with the bits it was made with.
- **SetEventFlag** adds bits and answers 0. **ClearEventFlag keeps only the bits it's
  given:** given 3 with 7 set, 3 is left, and given 0, nothing.
- **PollEventFlag and WaitEventFlag** are asked for bits, all of them or any, and answer 0
  with **the whole of what's set,** not only what was asked for. Asked to clear, **every
  bit is cleared,** not only those asked for. Poll answers -421 when they aren't set and
  writes nothing. Asked for no bits, both answer -423. A wait with nowhere to put the
  answer is taken.
- **A flag made for one waiter** answers -422 to a second.
- **A flag made for many:** two waited for either of two bits, the one of lower priority
  first, clearing. One set let that first one on, with the bits, and cleared them, and the
  other went on waiting. So waiters are seen to in the order they asked, and a clear ends
  the round.
- **Set from an interrupt's handler** with iSetEventFlag, which answers 0, the waiter goes
  on.
- **A number that isn't a flag's** answers -409. **A flag deleted under a waiter** answers
  0, and the waiter goes on with -425.
