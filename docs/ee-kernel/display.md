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

`ee/display.c` sets the GS going for NTSC's television (2) and PAL's (3), and gives the
console's answers: `scripts/probe display --tabula`, in `make test`. For any other display
the call does nothing yet.

### Where the numbers come from

The registers are write-only, so nothing here could be read from a console. Agreed
2026-12-07: each number is worked out from the television standards and public
documentation, and checked on a console as far as a program can see; only what that leaves
open is taken from watching what Sony's kernel leaves in the registers in an emulator, and
is marked *watched*. `experiments/2026-12-07/gscrt/watch` does the watching, and its
output from BIOS 1.60 is kept beside it. Every register Tabula writes comes out the same
as that kernel's.

The registers' layouts are PS2SDK's (`ee/libgs/include/libgs.h` for SMODE1 and SMODE2) and,
for SYNCH1, SYNCH2 and SYNCV, the layout under which the standards' numbers below fall out
of the watched values whole: that agreement is the evidence for it.

| Register | Field | NTSC | PAL | From |
|---|---|---|---|---|
| SMODE1 | RC, LC, T1248 | 4, 32, 1 | the same | PS2SDK's table; *standard:* 13.5 MHz × 32 / 4 / 2 is 54 MHz, four times the 13.5 MHz both standards sample a line at |
| | SPML | 4 | 4 | PS2SDK; divides the clock back to 13.5 MHz |
| | CMOD | 2 | 3 | PS2SDK: the colour carrier |
| | CLKSEL, NVCK, SLCK2, VCKSEL | 1, 1, 1, 1 | the same | PS2SDK; their meaning isn't known here |
| | PRST, SINT | set, then PRST alone left | the same | PS2SDK for the order; *watched* that PRST stays |
| SMODE2 | INT, FFMD | the arguments | | PS2SDK; *watched* that FFMD isn't kept when not interlaced |
| SYNCH1 | HS | 254 | 254 | *standard:* the sync pulse, 4.7 µs at 54 MHz |
| | HSEQ | 124 | 127 | *standard:* an equalising pulse, 2.3 µs and 2.35 µs |
| | HSVS | 1462 | 1474 | *standard:* half a line (1716, 1728) less a sync pulse |
| | HFP, HBP | 64, 222 | 48, 262 | *watched* |
| SYNCH2 | HF, HB | 1240, 1652 | 1212, 1680 | *watched;* *standard* for the sum: with HS, HFP and HBP they make the line, 3432 and 3456 |
| SYNCV | VS | 6 | 5 | *standard:* the vertical sync's lines, both fields' |
| | VFPE, VBPE | 6, 6 | 5, 5 | *standard:* the equalising lines before and after |
| | VDP | 480 | 576 | *standard:* the lines of picture |
| | VFP, VBP | 1, 26 | 1, 33 | *watched;* *standard* for the sum, which makes the frame 525 and 625 |
| | VFP, not interlaced | 2 | 4 | *measured* for NTSC's total of 526 (above); *watched* that the line more is here, and all of PAL's 628 |
| SRFSH | | 8 | 8 | *watched* |

So of 21 numbers a television has, the watched ones are HFP, HBP, HF, HB (three free
choices, their sum being the standard's), the split of VFP and VBP, PAL's lines when not
interlaced, and SRFSH. What would settle them without watching is a screen: they place the
picture and the colour burst, and a wrong one shows as a shifted or colourless picture.

**Not checked on a console's screen.** Tabula has only run in the emulator, which uses
SYNCV's sum, SMODE1's divider and SMODE2 and nothing else of these.

## Open

- The watched numbers, by a screen.
- PAL on a console: none of it is measured, the console here being NTSC's.
- What else SetGsCrt does: whether it resets the GS, or touches PMODE or the interrupt mask.
- The other displays: the progressive, high-definition and VESA ones. PS2SDK's table has
  their SMODE1.
- BIOS 1.10's own numbers: the watching was of 1.60. PS2SDK's table notes that an old
  BIOS sets GCONT.
- SetGsVParam (0x4F), which every game here calls.
