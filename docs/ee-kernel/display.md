# The display's calls

What a program can see of SetGsCrt and SetVSyncFlag without looking at the screen.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe display --tabula`, `scripts/probe vsync --tabula`),
against the console's answers in `tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/display.c` (29
answers) and `probes/vsync.c` (6), kept in `tests/results`. `scripts/probe display` and
`scripts/probe vsync` run them again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers but for those that are as the loader left things.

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

## SetGsVParam and GetGsVParam

System calls 0x4F and 0x4D. SetGsVParam takes one number, and every one of the census's ten
games calls it at its start.

*Measured, 2026-12-12,* by `probes/vparam.c` on the SCPH-30001 (39 answers), and *watched*
in the emulator under BIOS 1.60 (`experiments/2026-12-12/vparam`):

- **It's the video output: 1 for a component cable's signal, 0 for an RGB cable's.**
  *Watched:* after SetGsVParam with 1, SetGsCrt leaves SMODE1's GCONT set for every
  television and high-definition display, and after 0 clear; nothing else in the six
  registers changes, and a VGA display never has it. *Seen,* 2026-12-12, by Naomi on the
  SCPH-30001's component cable (`experiments/2026-12-12/vparam/screen.c`): that console's
  own SetGsCrt gives a picture after SetGsVParam with 1 and none after 0, turn about. So
  BIOS 1.10 does the same.
- **A console started with it at 1,** under ps2mcp: GetGsVParam returned 5. The emulator's
  BIOS, started before its own menu runs, has 0. So something in a console's start sets
  it, from the console's settings it's supposed: that isn't shown.
- **GetGsVParam's lowest bit is the number.** Above it BIOS 1.10 has 4 and BIOS 1.60 0x84,
  the same after each set; **2.00 has 0x84 too,** as an SCPH-70011 gave it (133 as started,
  132 after a set of 0), and that's Tabula's since 2026-12-26.
- What SetGsVParam returns is nothing of its own: 0x40 and 0x41 from BIOS 1.10, 0 from 1.60.
- **A program can't see it otherwise:** the lines, the time and FIELD of NTSC's and PAL's
  displays, interlaced and not, are the same after 0 and after 1.

Tabula keeps the number, starts with 0, gives it back with 0x84 above it, and sets GCONT
from it in SetGsCrt: `scripts/probe vparam --tabula`, in `make test`. Handed a console,
it starts with the number Sony's kernel had, since 2026-12-29: without it a component
cable's picture was tinted ([console.md](../console.md)).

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

### The other displays, counted

*Measured, 2026-12-07,* by `experiments/2026-12-07/screen/modes.c` on the same console: it
calls SetGsCrt for each display, counts timer 1's horizontal blanks between every other
vertical blank, times them by the processor's 294.912 MHz, and reads FIELD at three blanks.
BIOS 1.10 took all seven and returned. The log is kept beside the program.

| Display (SetGsCrt's number) | Lines in two fields | Fields | Cycles | Fields a second | FIELD |
|---|---|---|---|---|---|
| NTSC, interlaced (2) | 525 | 263, 262 | 9,840,162 | 59.94 | turns over |
| PAL, interlaced (3) | 625 | 313, 312 | 11,796,336 | 50.00 | turns over |
| PAL, not interlaced | 628 | 314, 314 | 11,852,956 | 49.76 | stays at 1 |
| 480p (0x50) | 1050 | 525, 525 | 9,840,188 | 59.94 | stays at 1 |
| 1080i (0x51) | 1125 | 563, 562 | 9,830,272 | 60.00 | turns over |
| 720p (0x52) | 1500 | 750, 750 | 9,830,320 | 60.00 | stays at 1 |
| VGA 640 × 480 at 60 Hz (0x1A) | 1050 | 525, 525 | 9,786,540 | 60.27 | stays at 1 |

- **PAL's watched numbers are measured now:** 625 lines interlaced and 628 not, each line
  PAL's 64 microseconds (18,874 cycles).
- **A line is the clock's ticks in it:** NTSC's 3432 ticks of 54 MHz are 18,743.3 cycles,
  and 18,743.2 were counted. The high-definition displays run at 60 fields a second exactly,
  not 59.94, which is what PS2SDK's SMODE1 for them gives: 13.5 MHz × 22 / 2 / 2 is
  74.25 MHz. The VGA display's 60.27 is 50.625 MHz over 1600 ticks and 525 lines, the
  same way.
- The same rule for FIELD holds in all: it turns over for an interlaced display and reads 1
  for one that isn't.

*Seen, 2026-12-07,* by Naomi on the same screen, a photograph of each read for the scaler's
measure. The scaler locked to all seven, and its measures are the program's:

| Display | The scaler's measure | The picture |
|---|---|---|
| NTSC, interlaced | 1716 × 525i, 15.73 kHz, 59.94 Hz, "480i" | whole |
| PAL, interlaced | 1728 × 625i, 15.62 kHz, 50.00 Hz, "576i" | whole |
| PAL, not interlaced | 1728 × 314p, 15.62 kHz, 49.76 Hz, "288p" | whole |
| 480p | 1716 × 525p, 31.47 kHz, 59.94 Hz, sampled at 54.00 MHz | whole, with the picture's left edge repeated at the right |
| 1080i | 2200 × 1125i, 33.75 kHz, 60.00 Hz, sampled at 74.25 MHz | locked, and flickering badly: torn across in the photograph |
| 720p | 1650 × 750p, 45.00 kHz, 60.00 Hz, sampled at 74.25 MHz | steady; its right edge off the screen. Seen to roll once, perhaps at the change |
| VGA 640 × 480 | 1716 × 525p as it guessed, 31.64 kHz, 60.27 Hz | locked, **in wrong colours:** white is magenta |

- The scaler samples a television's line at 27 MHz, half the GS's 54: its 1716 and 1728
  samples are the 3432 and 3456 ticks. The high-definition lines are 2200 and 1650 ticks of
  74.25 MHz.
- **The VGA display comes out as red, green and blue,** which a component input takes for
  something else: so it's GCONT that chooses between the two, clear for a VGA display as
  PS2SDK's code has it, and set for a television's on this console. And its sync is there
  on the green wire, since the scaler locked.
- The repeated edge at 480p, the cut edge at 720p and most of 1080i's trouble are this
  program's own: PS2SDK's table's places and widths with a 640 by 448 picture, which reads
  past the picture's width at 480p, and at 1080i shows a still picture of thin lines a
  field at a time at twice its height. They say nothing of the kernel's numbers. Whether
  any of 1080i's flicker is the signal's isn't known.

## What Tabula does of SetGsCrt

`ee/display.c` sets the GS going for six displays: NTSC's television (2) and PAL's (3),
480p (0x50), 1080i (0x51), 720p (0x52) and a VGA display of 640 by 480 at 60 Hz (0x1A). It
gives the console's answers: `scripts/probe display --tabula` and `scripts/probe modes
--tabula`, both in `make test`. For any other number the call does nothing yet: PS2SDK's
table has fifteen more VGA displays and 576p.

Only a television is interlaced or not as asked. *Measured* (`probes/modes.c`, 44 answers):
480p, 720p and the VGA display are the same asked for either way, and 1080i is interlaced
either way.

**A number that no display has leaves the display as it was,** and the call returns:
*measured* for 4 and 0x7F, asked for after PAL not interlaced, whose 628 lines stayed.
**0 and 1 set NTSC's television,** on this NTSC console and in the emulator's NTSC BIOS;
what a PAL console's kernel makes of them wasn't asked. Tabula does both.

### Where the numbers come from

The registers are write-only, so nothing here could be read from a console. Agreed
2026-12-07: each number is worked out from the television standards and public
documentation, and checked on a console as far as a program can see; only what that leaves
open is taken from watching what Sony's kernel leaves in the registers in an emulator, and
is marked *watched*. `experiments/2026-12-07/gscrt/watch` does the watching, and its
output from BIOS 1.60 is kept beside it. Every register Tabula writes comes out the same
as that kernel's.

The registers' layouts are PS2SDK's (its `libgs.h` for SMODE1 and SMODE2) and,
for SYNCH1, SYNCH2 and SYNCV, the layout under which the standards' numbers below fall out
of the watched values whole: that agreement is the evidence for it.

| Register | Field | NTSC | PAL | From |
|---|---|---|---|---|
| SMODE1 | RC, LC, T1248 | 4, 32, 1 | the same | PS2SDK's table; *standard:* 13.5 MHz × 32 / 4 / 2 is 54 MHz, four times the 13.5 MHz both standards sample a line at |
| | SPML | 4 | 4 | PS2SDK; divides the clock back to 13.5 MHz |
| | CMOD | 2 | 3 | PS2SDK: the colour carrier |
| | CLKSEL, NVCK, SLCK2, VCKSEL | 1, 1, 1, 1 | the same | PS2SDK; their meaning isn't known here |
| | GCONT | SetGsVParam's number | | *watched,* and *screen* (below) |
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

### The other four displays' numbers

The same way, 2026-12-12: the standard each display is of, PS2SDK's table for SMODE1, and
for the rest what BIOS 1.60 was watched to leave (`experiments/2026-12-12/vparam`). Every
register Tabula writes for them comes out as that kernel's, with SetGsVParam at 0 and at 1.
The clock and the line and frame each standard gives are what the console and the scaler
measured (above).

| | 480p | 1080i | 720p | VGA 640 × 480 | From |
|---|---|---|---|---|---|
| The standard | CEA-861 | SMPTE 274M | SMPTE 296M | VESA's | |
| RC, LC, T1248: the clock | 4, 32, 1: 54 MHz | 2, 22, 1: 74.25 MHz | the same | 2, 15, 1: 50.625 MHz | PS2SDK; *standard:* twice 27 MHz, the standards' 74.25, and twice the nearest to VESA's 25.175 |
| SPML, VCKSEL, VHP | 2, 1, 1 | 1, 0, 0 | 1, 0, 1 | 2, 0, 1 | PS2SDK |
| The line, in ticks | 1716 | 2200 | 1650 | 1600 | *standard* |
| HSEQ | 128 | 44 | 40 | 192 | *standard* for the last three: their sync pulse. 480p's is 124 in the standard: *watched* |
| HS | 128 | 104 | 104 | 192 | *standard* for VGA; *watched* |
| HSVS | 730 | 1056 | 785 | 608 | *standard:* half a line less HSEQ |
| HFP, HBP, HF, HB | 43, 105, 625, 815 | 41, 135, 867, 1053 | 67, 199, 528, 752 | 43, 85, 523, 757 | *watched;* *standard* for their sum |
| VS, VFP, VBP, VDP | 6, 9, 30, 480 | 10, 5, 28 and VBPE 2, 1080 | 5, 5, 20, 720 | 2, 10, 33, 480 | *standard,* all of them |
| SRFSH | 4 | 4 | 4 | 4 | *watched* |
| PRST left set | yes | no | no | no | *watched;* PS2SDK's code for the order, and for the 2.5 ms it gives the clock |
| GCONT | SetGsVParam's | SetGsVParam's | SetGsVParam's | never | *watched;* *screen* for VGA's colours |

So of 21 numbers a television has, the watched ones are HFP, HBP, HF, HB (three free
choices, their sum being the standard's), the split of VFP and VBP, PAL's lines when not
interlaced, and SRFSH. What would settle them without watching is a screen: they place the
picture and the colour burst, and a wrong one shows as a shifted or colourless picture.

### Seen on a screen

*Seen, 2026-12-07,* by Naomi: the SCPH-30001 on a component cable into a RetroTINK 4K, whose
status page measures what comes in. `experiments/2026-12-07/screen/pattern.c` shows a framed
test picture and goes round stages: that console's own kernel's SetGsCrt, then Tabula's
numbers written to the same registers by the program. Photographs of each were read for
this and aren't kept here.

| Shown | The scaler's measure | The picture |
|---|---|---|
| The kernel's NTSC, interlaced | 1716 × 525i, 15.73 kHz, 59.94 Hz, "480i" | whole, framed in the background's blue |
| Tabula's numbers, as watched from BIOS 1.60 | | **no signal, or garbled** |
| Tabula's numbers with SMODE1's GCONT | the same as the kernel's | the same, in the same place |
| The kernel's NTSC, not interlaced | 1716 × 263p, 15.73 kHz, 59.83 Hz, "240p" | whole |
| Tabula's for it, with GCONT | the same | the same, in the same place |
| 32 ticks moved from HBP to HFP | as the first | not moved, to within a hundredth of the picture's width |
| 12 lines moved from VBP to VFP | as the first | not moved, to within a hundredth of its height |
| The kernel's, after SetOsdConfigParam with the video output bit turned over | as the first | the same |

What that says:

- **GCONT has to be set here,** and the console's kernel had set it: SetGsVParam's number
  was 1 when the program started (above). The emulator's BIOS 1.60 leaves it clear only
  because nothing had set the number there. The configuration's video output bit doesn't
  reach SetGsCrt by itself, in either.
- **With it, Tabula's numbers are a console's own to a scaler's eye,** in both modes: the
  line's length, the lines in a field, the rates, and where the picture sits.
- The scaler's 263 lines at 59.83 Hz for a display that isn't interlaced are the 526 lines
  and the line more of time that `probes/display.c` counted, by another instrument.
- **Moving a line's or a frame's porch from back to front didn't move the picture.** So the
  picture's place isn't set by how those four fields split, and a screen on this cable
  doesn't settle the watched split: the watched numbers stay marked watched. What the
  split does change, the colour burst perhaps, a component cable doesn't show.

## Open

- The watched numbers: a component cable's screen doesn't tell them apart. A composite
  or S-Video picture might, by its colour.
- What sets SetGsVParam's number at a console's start, and from what. An RGB cable's
  picture, which hasn't been seen.
- Whether ExecPS2 keeps the number.
- PAL's picture on a screen; its lines and time are measured.
- What else SetGsCrt does: whether it resets the GS, or touches PMODE or the interrupt mask.
- The fifteen other VGA displays and 576p. PS2SDK's table has their SMODE1.
- What 0 and 1 set on a PAL console.
- The four other displays' pictures by Tabula's numbers, on a screen.
- BIOS 1.10's own numbers beyond GCONT: the watching was of 1.60, and a screen shows no
  difference.
- SetGsVParam (0x4F), which every game here calls.
