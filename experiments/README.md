# Experiments

One-off questions, by the date each was first asked. Each folder has the program or script
that asked, a line at its top saying how to run it, and what came back, kept as text. None
of them is part of a check: what an experiment found that Tabula is held to has a probe
and a record of its own (`probes/`, `tests/results/`), and the page named here says what
was made of it.

Two kinds of answer, as everywhere in these pages: **measured,** on a console, and
**watched,** in Project Emotion's emulator under a BIOS of Sony's. The file's name or its
first line says which, and which console or BIOS. Nothing here holds anything of Sony's
or of a game's: registers read, counts and times only.

| Folder | What was asked | Answered by | Where it went |
|---|---|---|---|
| `2026-12-07/kernel-vector` | Can a program put its own code at the EE's exception vector, and put Sony's back? | An SCPH-30001, measured | [discoveries](../docs/discoveries.md), and the hand-over ([console.md](../docs/console.md)) |
| `2026-12-07/rom-speed` | How fast each processor reads the BIOS ROM | An SCPH-30001, measured | [discoveries](../docs/discoveries.md) |
| `2026-12-07/screen` | Which displays SetGsCrt sets, for a person at a screen and by counting lines | An SCPH-30001, measured, and its screen | [the display's calls](../docs/ee-kernel/display.md) |
| `2026-12-07/gscrt` | What SetGsCrt leaves in the GS's mode registers, which a console can't be asked | BIOS 1.60, watched | [the display's calls](../docs/ee-kernel/display.md) |
| `2026-12-12/vparam` | What SetGsVParam changes of that | BIOS 1.60, watched; a console's screen | [the display's calls](../docs/ee-kernel/display.md) |
| `2026-12-12/sif` | What the link's calls do that would end a console's session with its loader | BIOS 1.60, watched | [the link's calls](../docs/ee-kernel/sif.md) |
| `2026-12-12/vhandler` | What SetVTLBRefillHandler and SetVCommonHandler return | BIOS 1.10, watched | [a program's exception handlers](../docs/ee-kernel/vhandlers.md) |
| `2026-12-12/host` | Whether a program on Tabula's image reaches the emulator's `host:` files | Tabula's image | [history](../docs/history/sif-and-iop.md) |
| `2026-12-12/calltime` | How long the kernel's calls take, beside Sony's | BIOS 1.60 and then 2.00, watched, and Tabula's image | [how long the calls take](../docs/ee-kernel/speed.md) |
| `2026-12-27/cardtime` | How long the card's module takes to write and read, and what it sends the card | BIOS 2.00, watched, and Tabula's image | [the memory card](../docs/iop/card.md) |
| `2026-12-30/promise` | How much of a program's registers Sony's kernel gives back changed, call by call | BIOS 2.00, watched | [the way in, thought through again](../docs/ee-kernel/way-in.md) |
| `2026-12-30/alarmtime` | What ReleaseAlarm answers across the times an alarm can be set for | BIOS 2.00, watched, and Tabula's image | [the alarms](../docs/ee-kernel/alarms.md) |
| `2026-12-30/fpu` | Whether Sony's kernel leaves the FPU off for a thread that hasn't used it | BIOS 2.00, watched | [the way in, thought through again](../docs/ee-kernel/way-in.md) |
| `2026-12-30/calltable` | Which of the kernel's call numbers Sony's has a function behind | BIOS 2.00, watched | [every call number](../docs/ee-kernel/calls.md) |
| `2026-12-30/smallcalls` | What GetGsDxDyOffset gives for every display number | BIOS 2.00, watched | [nine small calls](../docs/ee-kernel/small.md) |
| `2026-12-30/vinterrupt` | Whether SetVInterruptHandler given 0 brings the kernel's interrupts back | BIOS 2.00, watched | [the interrupts](../docs/ee-kernel/interrupts.md) |
| `2026-12-30/counts` | What calls 0x50 to 0x53 return as the kernel's state changes | BIOS 2.00, watched | [the small calls](../docs/ee-kernel/small.md) |
| `2026-12-30/ownalarm` | What Sony's kernel's own alarms do, with a library's in place and without | BIOS 2.00, watched | [the alarms](../docs/ee-kernel/alarms.md) |
| `2026-12-31/alarmmask` | Whether the interrupt controller's line for the alarms' timer is on with no alarm set | BIOS 2.00, watched | [the alarms](../docs/ee-kernel/alarms.md) |
| `2026-12-31/nowatch` | Whether ps2mcp gets a console back from under Tabula's kernel with no watch in the kernel | BIOS 2.00 with ps2mcp 2.0.0's loader, watched | [the plan](../docs/plan.md#after-the-first-six) |
| `2026-12-31/alarmfree` | What a program finds of the alarms before it sets one: how many are free, and whether a pair both ring | An SCPH-70011, measured, and BIOS 2.00, watched | [the alarms](../docs/ee-kernel/alarms.md) |
| `2026-12-31/iflush` | Which of the cache's calls comes back when a thread makes it: FlushCache and its handler's form, given 0 to 3 | BIOS 2.00, watched; not yet a console | [the console](../docs/console.md) |
| `2026-12-30/intrtime` | How long an interrupt takes in and out, with one handler and two, with calls inside and with a thread woken | BIOS 2.00 and Tabula, watched | [the kernel's speed](../docs/ee-kernel/speed.md) |
| `2026-12-30/cpuconfig` | What CpuConfig, KSeg0, EnableCache and DisableCache do to the Config register | BIOS 2.00, watched | [the small calls](../docs/ee-kernel/small.md) |
| `2026-12-28/exports` | Who answers each export a game's module calls, on Tabula | The census's counts and the tree | [the plan](../docs/plan.md), and the IOP's pages |

**To run one,** see its first lines. Those that build a program use the toolchain's
container through `scripts/ps2dev`, and those that run one need Project Emotion's emulator
beside this folder, with a BIOS image of your own console's for the ones that watch Sony's.
The three for a console (`kernel-vector`, `rom-speed`, `screen`) go by
[ps2mcp](https://github.com/ooPo/ps2mcp); `calltime` and `cardtime` are for the emulator
only and say so.
