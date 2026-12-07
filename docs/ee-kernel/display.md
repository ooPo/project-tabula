# The display's calls

What a program can see of SetGsCrt and SetVSyncFlag without looking at the screen.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/display.c` (29
answers) and `probes/vsync.c` (6), kept in `tests/results`. `scripts/probe display` and
`scripts/probe vsync` run them again.

## SetVSyncFlag

System call 0x73: two places of the program's.

- **At the next vertical blank the kernel writes 1 to the first place and the GS's CSR,
  all 64 bits of it, to the second.**
- **Once.** Cleared by the program, the flag wasn't set again at the blanks after.
- Places of zero write nothing.
- The call returns nothing of its own: `$v0` comes back as it went in.

Tabula does this (`ee/interrupt.c`, `scripts/probe vsync --tabula`), at the blank's start.
Whether a console's kernel writes at the start or the end, and whether the call enables
the blank's interrupt for a program that hasn't, weren't asked: the probe had it enabled.

## SetGsCrt

System call 2: whether the display is interlaced, which display it is (2 is NTSC), and
whether its fields are fields or frames. Only NTSC was asked for, this console's own.

The GS's registers for a mode can't be read back, so the probe counts with timer 1 how
many of the display's lines pass between the starts of vertical blanks, times them, and
reads the GS's FIELD bit at each.

| Asked for | Lines in two fields | The fields' lengths | FIELD | Two fields take |
|---|---|---|---|---|
| Interlaced, fields | 525 | differ by a line | turns over each field | 9.8 million cycles |
| Interlaced, frames | 525 | differ by a line | turns over each field | 9.8 million |
| Not interlaced, fields | 526 | the same | stays at 1 | 9.9 million |
| Not interlaced, frames | 526 | the same | stays at 1 | 9.9 million |

What the call returns is whatever was there: BIOS 1.10 gave a number that's none of the
call's own, and 1.60 in the emulator gives 0.

FIELD read 1 for a display that isn't interlaced whether the interlaced one before it had
shown 2, 3, 4 or 5 fields. The two fields take a line's time longer for the line more.

Project Emotion's emulator had neither of those two: it does now, and gives every answer
but what the call returns.

## What Tabula does of SetGsCrt

**Nothing yet: the call isn't there.** What it has to write is the GS's registers for each
mode, the ones Sony's kernel writes, and where Tabula gets those numbers from is a decision
not yet made ([design.md](../design.md)): they can't be read from a console, only from
what Sony's kernel is seen to write.

## Open

- Where SetGsCrt's numbers come from.
- The other displays: PAL, and the progressive and high-definition ones.
- SetGsVParam (0x4F), which every game here calls.
