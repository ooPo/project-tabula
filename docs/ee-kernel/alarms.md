# Alarms

A program asks for a function of its own to be called once, a number of the display's lines
from now. The calls: SetAlarm 0xFC (the lines, the function, an argument for it), ReleaseAlarm
0xFE (the alarm's number), and their forms made with interrupts off, -0xFD and -0xFF.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe alarm --tabula`), against the console's answers in
`tests/results/`.

**These aren't Sony's kernel's own alarms.** A program's library replaces them at start-up
with code of its own, copied into the kernel's memory ([kernel.md](kernel.md)): PS2SDK's
here, as Sony's library does in a game. So what's recorded is that code on that kernel,
which is what programs have always had. Tabula turns the replacement away and has to give
the same itself.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/alarm.c`: 26
answers in `tests/results/alarm.txt`. Project Emotion's emulator running BIOS 1.60 gives
the same but for the timer's counts, which are whatever they were. `scripts/probe alarm`
runs it again.

## Sony's kernel's own alarms, and what Tabula gives for them

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator
(`experiments/2026-12-30/ownalarm`). Calls 0x18 and 0x19, with 0x1E and 0x1F for a
handler, are the kernel's own SetAlarm and ReleaseAlarm, which a program's library never
reaches: it puts its own at 252 to 255.

- **In a program that starts the ordinary way, an alarm of the kernel's own stops the
  machine when it comes due.** Set for 100 lines, it returned 0, timer 3 was set to
  interrupt 100 lines on, and nothing came after.
- **In a program that starts without its library's start-up, it never rings.** Set and
  waited for twice over, its function wasn't called, and it was still there to release.
  There are 64 of them, numbered from 0; the 65th is refused with -1. Release returned 0
  for one just set, 9602 for the one long overdue, and -1 for one not set.

**Tabula's kernel answers these four with alarms that work,** Naomi's decision of
2026-12-30, where there was nothing of Sony's to copy but a machine that stops. They're
the same alarms the library's numbers give, one kind by either set of numbers: an alarm
set by 0x18 rings as one set by 252 does, the two share the 32 numbers, and either
number releases the other's. Call 0x52 counts the ones set by Sony's numbers
([small.md](small.md)). There are 32 where Sony's has 64, and a release answers as the
library's does, the timer's count less the time, where Sony's answered 0 for one just
set.

`probes/ownalarm.c` holds it, 17 answers in `make test`. Its record is Tabula's own, a
choice and not a console's answer, and it isn't for a console or for Sony's kernel.

## What was found

- **Timer 3 keeps the time.** Its mode reads 0x83 with no alarm set: counting the display's
  lines. A thousand lines took ten times a hundred, and a line came to 19 thousand
  processor cycles, which is as fine as the probe keeps it (an earlier run that kept
  hundreds had 187 on the console and 188 in the emulator).
- SetAlarm returns the alarm's number, **the lowest free:** one set after another had rung
  got the same number.
- **There are 32.** The 33rd is refused with -1.
- **The function is called once,** with the alarm's number, **the timer's count it was due
  at** (the count when it was set plus the lines asked for, exactly), and its argument.
- It's called as an interrupt handler is: Status's low bits and EIE read 0x10010.
- Two alarms ring in the order they're due when the later is set first. **Set the earlier
  first and it never rings** (*measured, 2026-12-26,* on an SCPH-70011 under BIOS 2.00, and
  the same in the emulator, by `probes/alarmorder.c`): the second set puts its own time in
  the timer's compare value, the later alarm rings alone, and the earlier is still set
  after, and still set when the program has ended. That's the library's code, and nothing
  holds Tabula to it.
- **Not explained: `probes/alarm.c` on the SCPH-70011** rang only the alarm of 600 lines
  of its pair, set first, and never the one of 300, three runs of three, where the
  SCPH-30001 and the emulator under BIOS 2.00 ring both. That console started with 31
  alarms free and not 32. It gave the same again on 2026-12-31, a fourth run.
  **The missing alarm is left by a program run before, and isn't there at the console's
  start** (*measured* the same day, `experiments/2026-12-31/alarmfree`): after `alarmlong`,
  `alarm` and `counts` a program could set 31, number 1 being taken, and as the first
  program after ps2mcp's `reboot` it could set all 32. Its pair of 600 and 300 lines both
  rang each time, the 300 first, with 31 free as with 32. So an alarm outlives the
  program that set it there, which the emulator doesn't show. **It's `alarm.c`'s own:**
  run first on the console after a `reboot`, it gave the same 20 of 26, and the program
  after it found number 1 taken; `alarmlong` run first left all 32. So the three answers
  are one event. The second alarm of its pair, the one of 300 lines, is never rung on
  that console; it's still set when the probe counts how many it can set, which makes
  31; and it stays set after the program ends. What differs from the pair that rings is
  what the probe did before it: an alarm of 2,000 lines set and released before it
  rang, and two releases that are refused. Why that loses the alarm on an SCPH-70011
  and not on an SCPH-30001 or in the emulator isn't known. It's the library's code under
  Sony's, as above, and nothing of it holds Tabula. `probes/alarmorder.c` doesn't show it there, with the same pair
  alone, around the timer's wrap, after a release, with another alarm held, or after all
  that `alarm.c` does before its pair; nor does the emulator with an alarm left unrung.
  What starts ps2mcp on that console, FreeMcBoot, was guessed to leave an alarm of its own
  library's behind; it doesn't (below). Tabula's kernel has its own alarms, so nothing of
  this reaches it, and `alarm`'s record was the SCPH-30001's until 2026-12-31. It's the SCPH-70011's since, with the three answers of the lost alarm set
  aside as the library's (`tests/results/loaders.txt`), where Tabula gives what Sony's
  2.00 gives in the emulator: both ring, and 32 can be set.
- **An alarm that has rung is set no longer:** releasing it returns -1.
- ReleaseAlarm on one that hasn't rung stops it ringing. **It returned the timer's count less
  the 2000 lines the alarm was set for,** in the one case asked. A second release, and a
  release of -1, return -1.
- **That's a number of 16 bits, which goes round.** *Watched, 2026-12-30,* under BIOS 2.00
  in the emulator (`experiments/2026-12-30/alarmtime`): for thirteen times from 1 to
  65535, with the count at 15, the answer was the count less the time and 65536 more
  where that's below 0: 14 for a time of 1, 65451 for 100, 5551 for 60000, 16 for 65535.
  The measured case couldn't tell, its count being more than its time. Tabula's answered
  below 0 for those, and answers as watched since: `probes/calls.c` holds a time of 60000.
  Whose code that is under Sony's, the kernel's or the library's a program brings
  (above), wasn't looked at: it's what a program gets.
- A thread that an alarm's function wakes with iWakeupThread runs after the one call.
- **An alarm of more than half the timer's round waits for its own time.** *Measured,
  2026-12-31,* on an SCPH-70011 under BIOS 2.00, by `probes/alarmlong.c`
  (`tests/results/alarmlong.txt`, nine answers, and the emulator's the same before it): one of 40000 lines, set first, hadn't
  rung when one of 100 set after it had, and rang at its time, about 760 million
  cycles on. Three set the latest due first, for 300, 200 and 100 lines, rang soonest
  first. Tabula's rang the long one with the short one until that day: it took an alarm
  more than half a round away for one that was late.
- **The interrupt controller's line for the timer, 12, reads on throughout:** before any
  alarm, with one set, inside its function, after it has rung, and after a release.
  *Watched, 2026-12-31* (`experiments/2026-12-31/alarmmask`), and the same in a program
  without its library (`experiments/2026-12-30/ownalarm`). The timer's mode read 0x83
  before and after.

## Two libraries, two numberings

**The four numbers aren't the same four calls in every program,** because the calls are
the library's own code and not the kernel's.

| | 252 | 253 | 254 | 255 |
|---|---|---|---|---|
| PS2SDK's library | SetAlarm | SetAlarm for a handler, made as -253 | ReleaseAlarm | ReleaseAlarm for a handler, made as -255 |
| The library in games | SetAlarm | ReleaseAlarm | not seen | not seen |

PS2SDK's row is its library's own code. The games' row is what two were seen to do under
BIOS 1.60 in the emulator: the Final Fantasy XII demo made call 252 1,224 times and call
253 1,223 times in forty seconds, each 253 with the number the 252 before it had returned
and nothing else of meaning, and Gran Turismo 4 makes three of each. No game of the census
makes 254 or 255.

Under Sony's kernel it makes no difference, since each library answers its own numbers.
**Under a kernel that says it has alarms, both leave their code out and go on calling their
own numbers:** the demo, like PS2SDK's programs, gave the kernel no function for 252 to
255 on Tabula, where under BIOS 1.60 it gives four. Tabula first answered PS2SDK's
numbering alone, so the demo's every release set another alarm, with whatever its
registers held for a function, and the kernel stopped at the first that rang
(2026-12-14). Gran Turismo 4 had been doing the same and got away with it.

**The sign tells them apart** (`probes/alarmsign.c`, a probe of what Tabula chose, run
on no other kernel). 253 made as a thread makes a call is the games'
ReleaseAlarm, and made as a handler does, negative, is PS2SDK's SetAlarm. 254 is
answered the same way round, on the guess that the games' library has its SetAlarm for
a handler there: positive is PS2SDK's ReleaseAlarm, measured, and negative would be the
games' SetAlarm, which nothing has been seen to make.

## What Tabula does

All of the above, in `ee/alarm.c`, on timer 3 and the interrupt controller's line 12:
`scripts/probe alarm --tabula` gets the console's answers but for the timer's counts and
its mode, which reads 0x183: the compare interrupt's bit is how a library sees a kernel
that has alarms.

The alarms that are set are kept in a list, soonest due first, each with the line it's due
at counted in 32 bits, so ringing looks at the first and the timer is pointed at the
first. Two due at the same line ring in the order they were set. The timer's line is on
from the reset, as watched; with no alarm set the timer's interrupt comes once a round,
about every four seconds, to nothing.

## Open

- What the games' library calls from a handler: -254 and -255 are a guess from its 252
  and 253.
- What ReleaseAlarm returns on a console for a time more than the count: watched only.
- An alarm of no lines, and one of more than half the timer's round on a console: the
  second is watched only.
- What an alarm's function may call, and whether one set from inside another's function
  rings.
- A program that uses timer 3 itself.
