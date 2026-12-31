# Reboot: the machine started again from its ROM

The kernel's way of starting the whole machine again from its ROM, and what uses it.

**State, 2026-12-13:** in the kernel (`ee/reboot.c`), tried in the emulator three ways
(`make reboot`), and run on the console by the watch, handed the EE under the SCPH-30001's
BIOS 1.10: the console's ROM started and its own kernel was there after
([console.md](../console.md)). The call itself hasn't been made on a console.

**Held by:** `make reboot`.

No console's kernel was found to have such a call: a program that wants the console's start
again has no way but the reset button. This one is Tabula's own, agreed 2026-12-13, and
nothing a console's answers can be held to.

## What it does

0. A core of Tabula's that was handed the IOP is first told that this restart isn't to be
   its own again, by a command of Tabula's own, 0x8000001E
   ([iop-handover.md](../history/iop-handover.md)). Sony's IOP passes it over.
1. The IOP is asked to start again, with the command and words `EELOAD` sends for
   LoadExecPS2 ([loadexec.md](loadexec.md)), and waited for. A reset starts both processors;
   the kernel can only start its own, so it asks. In the emulator the console's ROM, started
   with the IOP left as it was, waited on it for ever.
2. With the IOP started, or after some seconds without it, the kernel goes to the
   processor's reset vector, 0xBFC00000, with Status as a reset leaves it: the ROM's
   vectors, the error level.

What starts is whatever the ROM holds. Tabula's own reset starts Tabula's kernel again, and
that starts the image's first program. On a console handed to Tabula's kernel the ROM is
the console's, and its own start runs: the way back to the console's kernel
([console.md](../console.md)). Memory isn't cleared by the reboot itself; what the ROM's
start clears is the ROM's affair. `probes/reboot.c` finds a mark it left at 31 MB after
Tabula's own start.

## How it's asked for

- **A call, number 0x1FF**, the last of the kernel's table, with no arguments. It doesn't
  come back. A console's kernel has nothing under the number.
- **A bit of the link's flags**, by the watch ([console.md](../console.md)): a kernel handed
  a console is told which bit, 0x800 for ps2mcp, and a bit left set at two looks running
  is taken. ps2mcp's own resident, when there's one, takes it first and does the same
  steps itself.

Both need the kernel running: the call a thread to make it, the watch its timer's
interrupt. A kernel stopped with interrupts off can't be asked.

## What isn't there

A note of what to start after the reboot, a file's name for Tabula's own start to load in
place of its first program, was a plan and is set aside: on a console ps2mcp's restart
does that work ([../history/recovery.md](../history/recovery.md)).
