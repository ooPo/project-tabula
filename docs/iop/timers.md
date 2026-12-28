# The timers' library: timrman

The library a module takes one of the IOP's timers with.

**State, 2026-12-13:** a module can ask for a timer, give it back, ask which interrupt's
line it has, and find the timer that's always going. `scripts/module-test timers`, part of
`make whole`, gets Sony's 30 lines from Tabula's image; AllocHardTimer, SetTimerMode and
GetTimerCounter were watched before ([modules.md](modules.md)).

**Held by:** `make whole` (`scripts/module-test timers`).

**Watched, not measured:** `tests/modules/timers/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's public ones
(`timrman.h`), and so is the table of what each timer can count.

## What was watched

- **A timer's number is its registers' address divided by four:** 0xBF801490 is
  803,210,532.
- **AllocHardTimer** (what it counts, its width, the most it divides by). What it counts
  is a bit for each: 1 the IOP's clock, 2 the picture's dots, 4 its lines; a timer that
  counts any of the bits asked for will do. The IOP's clock in 32 bits gave the fifth
  timer and then the fourth, and then -150: **the sixth is never lent.** In 16 bits it
  gave the third; the dots the first; the lines the second; clock or dots (3) the third.
  8 bits, or the third timer divided by 16, -150.
- **GetHardTimerIntrCode:** the six timers' lines are 4, 5, 6, 14, 15 and 16. -1 for a
  number that isn't a lent timer's.
- **FreeHardTimer** answers 0, and -150 again or for a number never given.
- **ReferHardTimer** (what it counts, its width, mode bits, a mask) answered **the sixth
  timer's number** for the IOP's clock in 32 bits, with no mode asked for and with mode
  bit 0 asked to be 0; -150 with bit 0 asked to be 1, and for 16 bits. It finds a timer
  that's going already: the kernel's own. A game's card manager asks for it.

- **The registers' calls:** SetTimerCompare writes what the timer counts to and
  GetTimerCompare reads it; SetTimerCounter writes the count; GetTimerStatus reads the mode
  register, which read 0x450 after 0x50 was written and 0x400 after 0. All three read 0
  for a number never given.

## What Tabula does

`iop/library.c` keeps the five lent timers in the order they were seen lent. The sixth is
the one the core counts time with and aims alarms by ([semaphores.md](semaphores.md)), as
Sony's seems to be: ReferHardTimer answers its number when its mode, 0x50 here, has the
asked bits.

**Not as Sony's, or not known:** what mode Sony's sixth timer has beyond bit 0, so a
caller that asks for other bits may be answered differently. The rest of the library's
calls (13 to 15) aren't written.
