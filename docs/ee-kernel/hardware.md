# What the kernel leaves the hardware as

A program finds the EE's hardware as the kernel left it, and some depend on it without
knowing: Project Emotion's VIF suites unpack with the cycle they find.

**State, 2026-12-12:** measured on the console, and built into the start state.

**Held by:** `make startstate`, for what the kernel sets. The record itself,
`tests/results/hardware.txt`, is held by nothing: it has the loader's doing in it.

*Measured, 2026-12-12,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/hardware.c`:
102 registers a program can read in user mode, each read once before the program touches
anything, in `tests/results/hardware.txt`. Nothing is written. **A loader's doing shows
too,** so the record alone doesn't say what's the kernel's: it's held beside the same read
in Project Emotion's emulator under BIOS 1.60, started the emulator's way. 83 are the same
in both, and those are taken as the kernel's. **Since 2026-12-26 the record is the
SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, where 18 of the 102 read otherwise; the 83
were counted with the first console's.

## What both have

- **Every timer's compare is 0xFFFF.** Timers 0 and 1 are stopped, with a mode of 0.
  Timer 2's mode is 0x382 and timer 3's 0x83: counting lines.
- **Both VIFs' CYCLE is 0x404.** VIF0's last code is 0. VIF1's is 0x31000000, STCOL, its
  mark has been set, to 0, and its column reads 0.
- **Three DMA channels' control reads 1,** their direction: 0 (VIF0), 4 (the IPU's way in)
  and 9 (the scratchpad's way in). The rest read 0, and every address and count the
  emulator has reads 0. The controller is on.
- **The interrupt mask has bit 1,** the link's, and bits 11 and 12, the last two timers'.
  **The DMA mask has channel 7's,** and channel 5's, which a program's library sets.
- The FPU's control reads 0x01000001.
- The GIF's status reads 0xE00: PATH3 holding the way out, part through a packet.

## What differed

The console had counts left in the DMA channels (0x4F8E in five of them), channel 2's
control at 1, a row and a column left in VIF0, VIF1's TOP at 2, a stall address, and bit 2
of the interrupt mask. Any of these may be the loader's or the console's last program's.
They aren't BIOS 1.10's: the console's own BIOS, read out and run in the emulator, leaves
what 1.60 does. Unsettled, and left alone.

## What Tabula does

**Since 2026-12-13 this is the start state's,** set before every program and not only at the
kernel's start, and it resets more than is listed here: [start-state.md](../start-state.md).

`ee/hardware.c`, at the kernel's start: the timers' compares, the VIFs' state by codes given
through their FIFOs, the three directions, and the two masks' bits. With it Project
Emotion's 23 VIF suites give under Tabula's image what they give under BIOS 1.60.

Three of what both have, Tabula hasn't:

- **Timer 3's mode is 0x183,** with the compare's interrupt on, where a console has 0x83
  with no alarm set. It's how a program's library sees that the kernel has alarms of its
  own ([alarms.md](alarms.md)).
- **The interrupt mask's bit 12** is on only while an alarm is set.
- **The GIF's status is 0.** What packet Sony's kernel leaves unfinished isn't known.

## Open

- Whether ExecPS2 puts all this back. Sony's kernel says it initialises again.
- The GIF's state, and what the kernel sends the GS.
- Which of what differed is the kernel's.
