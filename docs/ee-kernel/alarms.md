# Alarms

A program asks for a function of its own to be called once, a number of the display's lines
from now. The calls: SetAlarm 0xFC (the lines, the function, an argument for it), ReleaseAlarm
0xFE (the alarm's number), and their forms made with interrupts off, -0xFD and -0xFF.

**These aren't Sony's kernel's own alarms.** A program's library replaces them at start-up
with code of its own, copied into the kernel's memory ([kernel.md](kernel.md)): PS2SDK's
here, as Sony's library does in a game. So what's recorded is that code on that kernel,
which is what programs have always had. Tabula turns the replacement away and has to give
the same itself.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/alarm.c`: 26
answers in `tests/results/alarm.txt`. Project Emotion's emulator running BIOS 1.60 gives
the same but for the timer's counts, which are whatever they were. `scripts/probe alarm`
runs it again.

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
- Two alarms ring in the order they're due, whichever was set first.
- **An alarm that has rung is set no longer:** releasing it returns -1.
- ReleaseAlarm on one that hasn't rung stops it ringing. **It returned the timer's count less
  the 2000 lines the alarm was set for,** in the one case asked. A second release, and a
  release of -1, return -1.
- A thread that an alarm's function wakes with iWakeupThread runs after the one call.

## What Tabula does

All of the above, in `ee/alarm.c`, on timer 3 and the interrupt controller's line 12:
`scripts/probe alarm --tabula` gets the console's answers but for the timer's counts and
its mode, which reads 0x183: the compare interrupt's bit is how a library sees a kernel
that has alarms.

## Open

- What ReleaseAlarm returns, from more than one case.
- An alarm of no lines, and one of more than half the timer's round.
- What an alarm's function may call, and whether one set from inside another's function
  rings.
- A program that uses timer 3 itself.
