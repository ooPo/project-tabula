# History

Designs that are finished, and designs that were set aside. Each is kept as it was
written, with a line at its top saying what became of it. The current pages are
[../design.md](../design.md) and [../plan.md](../plan.md); what's true now is there and
in the pages for each family of calls, not here.

The milestones in these pages are numbered as the first design numbered them: its 3 was
a first game in the emulator, its 4 a game that brings its own core, and both are within
milestones 3 and 4 of today's plan.

## Finished: built, and described now by the current pages

| Page | What it was | Where it is now |
|---|---|---|
| [design.md](design.md) | The first design, 2026-12-06 to 2026-12-15: a replacement BIOS with a monitor of its own, to be taken whole to a console. Has the first milestones, and what was measured before anything was written | [../design.md](../design.md) |
| [sif-and-iop.md](sif-and-iop.md) | The link between the processors and the first IOP: agreed 2026-12-12, built in three stages | [../ee-kernel/sif.md](../ee-kernel/sif.md), the pages of [../iop/](../iop/) |
| [console.md](console.md) | The kernel on a console: the design agreed 2026-12-12, and every try on the console in order, with what each showed | [../console.md](../console.md) |
| [milestone-3.md](milestone-3.md) | A first game in the emulator, Tekken Tag Tournament's demo: what the ten games bring, the steps, the decisions | [../iop/restart.md](../iop/restart.md) |
| [milestone-4.md](milestone-4.md) | A game that brings its own core, Okami: what such a game replaces and what it leaves to the ROM | [../iop/corestart.md](../iop/corestart.md), [../iop/pieces.md](../iop/pieces.md) |

## Shelved, 2026-12-15: Tabula's IOP on a console

On 2026-12-15 Naomi set what Tabula is for, and it came out that a console needs
Tabula's kernel only: keeping a debugger alive through a game is ps2mcp's work, and a game
replaces most of the IOP's modules with its own whatever was there. These three were
written toward a console with nothing of Sony's running.

**Their code and tests were removed on 2026-12-31,** Naomi's decision: nothing that's
run depended on them, and the IOP's core had changed under them unchecked. They were
last in the tree at commit `1a45ecc`: `console/iopover/`, `make iophandover`,
`scripts/iop-handover-test`, `scripts/image-test`, the `--handover` of
`scripts/module-test` and `scripts/restart-test`, and in the core `iop/handed.h` with
what read it. With them went the one test that started ps2mcp's own loader on Tabula's
core. The 38 functions written for ps2mcp's modules are the core's still.

| Page | What it was | How far it got |
|---|---|---|
| [console-iop.md](console-iop.md) | The IOP's side on a console, in three stages | Watched in the emulator: Sony's UDNL, loaded as a module, takes an image of modules from any device, and a restart asked by the link's command doesn't |
| [monitor.md](monitor.md) | A monitor that doesn't need Sony's IOP | ps2mcp's six IOP modules load and run on Tabula's core in the emulator, with the 38 functions they needed written |
| [iop-handover.md](iop-handover.md) | Putting Tabula's core in memory in place of Sony's IOP, by a module, and by a launched program | Runs in the emulator under Sony's BIOS: every module test passes on a core handed the IOP, and ps2mcp's loader starts on it. Never near a console |

## Set aside, 2026-12-31: the recovery note

| Page | What it was | How far it got |
|---|---|---|
| [recovery.md](recovery.md) | A note in the kernel's memory naming what to start after the machine starts again, so that a loader comes back with nobody at the console | Never built. ps2mcp's `reboot` and watchdog do this on a console, through its ROM and the card's launcher. It would matter again only where the ROM is Tabula's own |

## Removed, 2026-12-31: the kernel's watch and its reboot

| Page | What it was | How far it got |
|---|---|---|
| [reboot.md](reboot.md) | A call of Tabula's own, 0x1FF, that started the machine again from its ROM, and the kernel's watch on ps2mcp's flags that used it | Built, and run on an SCPH-30001 by the watch. Removed once ps2mcp was seen to get a console back without either |
