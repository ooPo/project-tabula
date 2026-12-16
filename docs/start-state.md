# The start state

What a program finds in the EE's hardware when Tabula's kernel starts it, the first program
and every one after: the same each time, whatever ran before. It's what Tabula was first made for, and the first place Tabula's kernel differs from Sony's on
purpose ([design.md](design.md)).

**State, 2026-12-13:** the table below is written, the kernel sets it, and a program that
leaves its marks everywhere leaves none for the next, in the emulator (`make startstate`)
and on the SCPH-30001 (below). Still open: the GIF's tag registers, three registers of the
VIFs' that a reset doesn't reach, and the cost in time.

**Held by:** `make startstate` (`scripts/start-state-test`).

## What Sony's kernel leaves

*Watched,* in Project Emotion's emulator under the console's own BIOS 1.10, by
`probes/leftover.c`: the program writes marks into every unit it can in user mode, starts
itself again with ExecPS2, and reads the 102 registers `probes/hardware.c` reads
([ee-kernel/hardware.md](ee-kernel/hardware.md)). Of them, twenty hold the marks still:

- **VIF0's row and column,** all eight.
- **Every data channel's count,** seven of them. On the console, under ps2mcp, five channels
  were found with the same count in them, 0x4F8E, and it was put down as someone's leavings:
  this is how they get there.
- **The DMA controller's priorities.**
- **The FPU's flags,** the four that stay set until they're cleared.

The rest it resets, as it says it does on its serial port
([ee-kernel/exec.md](ee-kernel/exec.md)). It's an emulator's account, of the registers a
program can read: a console may leave more.

A program can't write the last two timers' registers in user mode: the write is an
exception. So those two are the kernel's and its start-up code's only.

## The table

`tests/start-state.txt`, in the probes' own names. In words:

| Unit | As a program finds it |
|---|---|
| Timers 0, 1, 2 | Stopped, at zero, nothing held or reached, compare 0xFFFF |
| Timer 3 | The alarms': counting lines, compare 0xFFFF |
| The IPU | Reset |
| The GIF | Reset; its status 0 |
| VIF0, VIF1 | Reset; cycle 4 and 4; no mask, mode, base, offset or mark; row and column zero; no error masked. VIF0's last code is a NOP, VIF1's is STCOL and its mark was set, to 0, as Sony's leaves them |
| Data channels 0 to 4, 8, 9 | Stopped, with no address, count, tag address or kept address; channels 0, 2, 4 and 9 say their one direction |
| The DMA controller | On; no priorities, interleave, ring or stall address |
| The interrupt masks | The link's, and SIF2's channel, and no other |
| The FPU | No flags |

Not in it, and why:

- **The link to the IOP,** its registers and its three channels: it goes on from program to
  program, and with Sony's IOP kept it isn't Tabula's to reset.
- **The GS's registers:** the display is its own subject
  ([ee-kernel/display.md](ee-kernel/display.md)).
- **The GIF's tag registers and counts.** In the emulator a reset of the GIF leaves them.
  Whether a console's does isn't measured, so they're held to nothing yet.
- **Cause's upper bits,** which design.md names: a program can't read them in user mode, and
  no probe does.
- **The SPU2:** the IOP's side, and Sony's while its IOP is kept.
- **Memory, the scratchpad and the processor's registers.** ExecPS2 leaves all three as they
  were, as Sony's does ([ee-kernel/exec.md](ee-kernel/exec.md)); LoadExecPS2 clears the
  first two.

A program built with PS2SDK's start-up code reads three of the table's values changed,
since that code runs before the program's own: timer 2 counting, with its interrupt let
through, and channel 5's. The table has both values for those.

## What Tabula does

`ee/hardware.c`'s `set_hardware`, called at the kernel's start and whenever a program is
started in place of another (ExecPS2, LoadExecPS2), after the handlers and masks of the one
before are taken away. The FPU's flags are the starting thread's (`ee/thread.c`).

`scripts/start-state-test` runs `hardware` and `leftover` on Tabula's image and handed over
under BIOS 1.10, and holds all four to the table: 96 of 96 each. With `--sony` it shows
what BIOS 1.10 leaves, and with `--console` it runs both on a console under ps2mcp,
whatever kernel is there, `leftover` last.

## On the console

*Measured, 2026-12-13,* on the SCPH-30001 under ps2mcp with Tabula's kernel handed the EE
(`build/PLAIN.ELF`):

- **`hardware`, a program as it starts,** read the table but for four: the resets work on
  hardware at every start. The four: the vertical blank's interrupt is let through, which
  is ps2mcp's; channel 2's control reads 1 whatever is written, as it did in the first
  record; and VIF0's ITOP and VIF1's TOP hold what they held (8 and 514 one time, 0 and 2
  another), which a reset of a VIF doesn't clear on the console and does in the emulator.
  The table was changed for all four: the kernel writes channel 2's control as 1, and the
  two VIF registers are held to nothing.
- **`leftover`** first found a fault of the kernel's link to the IOP
  ([discoveries.md](discoveries.md)): its lines came garbled. With that mended, every mark
  it leaves is gone after the restart: it read the table but for VIF1's TOP and channel 2's
  control, the same two, before the table was changed for them. **That's the start state
  shown on the console:** nothing a program can write there outlasts it, of what the table
  holds.
- **Under Sony's kernel** `leftover` is stopped by the kernel, for its interrupts let
  through with no handler ([discoveries.md](discoveries.md)); what Sony's kernel leaves is
  still only watched.

`leftover` can be built with some of its marks and without its restart (`MARKS`,
`NO_RESTART`), which is how both were found.

- **A second run, with the table changed,** read it but for VIF1's ITOP, 16 where it had
  read 0 the time before: the third of the registers a VIF only changes when a microprogram
  starts, and which its reset leaves. It's out of the table with the other two. What they
  hold comes from before Tabula's kernel was there, and a program that starts a
  microprogram sets them itself.

## Open

- **The console.** Every program start will reset the GIF, the IPU and both VIFs and write
  the channels' registers, on hardware where that's only been done at the kernel's start.
  `leftover` leaves the GIF part through a packet on purpose, which is the state the reset
  has to recover from.
- **What a loader leaves after the kernel has set the state.** ps2mcp's part runs between
  the kernel and the program; the record under it has the vertical blank's interrupt let
  through, and it draws its screen through the GIF.
- **Each loader's marks,** which design.md wants read under each: only ps2mcp's are.
