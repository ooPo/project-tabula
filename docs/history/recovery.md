# The recovery note: what to start after the machine starts again

**Set aside, 2026-12-31,** by Naomi: ps2mcp does this on a console. Its `reboot` and its
watchdog start a console again from its ROM, the memory card's launcher brings ps2mcp
back with nobody at the button, and a word the loader leaves says what started it again.
Nothing of this plan was built. It's kept as written, below, for the one case ps2mcp
can't reach: a console whose ROM is Tabula's own ([../design.md](../design.md), "Later").

A plan, not built: how a loader could be brought back after the machine starts again.

**State, 2026-12-13:** a possible plan, kept and put off. Nothing of it is built, and none
of what's under "To agree" is agreed. Naomi's word that day: wait until Tabula does more of
what a BIOS does, which may show a better way, and don't go after loading the IOP's modules
for it until it's sure that's the way.

**Held by:** nothing: none of it is built.

A machine that has hung, or been rebooted ([reboot.md](../ee-kernel/reboot.md)), comes up in whatever its
BIOS starts first. For someone working on the machine from another computer that's the
wrong program: what they want back is the one they were working through, a loader such as
ps2mcp, with nobody at the console. On the console today that's done by the memory card's
launcher, which Tabula can't count on being there. The note is the BIOS's own way: a file's
name, left where the next start finds it, to be loaded in place of the first program.

It's Tabula's own. No console's kernel was found to have anything like it, so there's no
console's answer to hold it to, and a program that never asks sees nothing of it.

## What can't be done

**Under a console's own ROM the note does nothing.** Once Sony's ROM starts, Sony's start
decides what runs: a disc it accepts, or its update file on a card or a disk, which has to
be signed for the card with MagicGate, and that Tabula never does
([design.md](../design.md)). So on a console handed to Tabula's kernel, a reboot to the ROM
ends where the console's own set-up puts it. The note is for a start that is Tabula's.

**A kernel stopped with interrupts off can't be asked for anything.** The button is what's
left, and then the note is read only if the memory it's in is still there, which hasn't
been measured and can't be while the ROM is Sony's (below).

## The note

A few hundred bytes of memory in the kernel's first page, at 0x80000400, between the
processor's vectors and where the kernel is copied to. Nothing of Tabula's is there, a
program's memory doesn't reach it, LoadExecPS2's clearing starts above it, and Tabula's
reset doesn't write it.

| Field | |
|---|---|
| mark | A word that says this is a note |
| check | A sum of the rest, so that memory that was lost, or never written, isn't taken for one |
| uses | How many starts may still take it |
| count | The arguments' count |
| name | The file, as LoadExecPS2 takes one: `mc0:/APPS/PS2MCP/ps2mcp.elf`, `host:loader.elf`, `rom0:NAME` |
| arguments | Their text, one after the other |

## The calls

- **SetRecovery(name, count, arguments, uses)**, number 0x1FE, beside Reboot's 0x1FF. It
  writes the note; with no name it takes the note away. It answers 0, or -1 for a name or
  arguments too long to keep.
- **Reboot** is as it is. It doesn't take a file: what starts after is the note's to say,
  whoever asked for the reboot, a program, the watch, or a hand on the button.

## The start

Tabula's kernel, starting from its ROM, looks for the note before it looks for `OSDSYS`.
A note with its mark, a right sum and a use left has one use taken, and the kernel starts
the file as LoadExecPS2 would have: its own `EELOAD`, with the note's name and arguments,
which restarts the IOP, has it load the file, and starts it
([loadexec.md](../ee-kernel/loadexec.md)). A file that can't be loaded gives way to `rom0:OSDSYS`, as
LoadExecPS2's does. With no note, or none left to use, the start is as it is now.

**The uses are what stops a loop.** A note that names a program which itself hangs or
reboots would otherwise bring the same program up for ever. Each start by the note takes a
use; the program it starts, once it's sure of itself, writes the note again. Whoever sets
the note chooses how many tries that's worth.

**A file on a memory card needs the card's modules first.** On the console's BIOS 1.10 the
IOP, restarted, has nothing that reads a card: its LoadExecPS2 from `mc0:` was seen to leave
a black screen (Project Emotion, 2026-12-03). Programs load `rom0:SIO2MAN` and `rom0:MCMAN`
themselves for that, and ps2mcp's loader was seen to read the card after doing so. So for a
name on `mc0:` or `mc1:`, Tabula's `EELOAD` asks the IOP to load those two, by those names,
before it asks for the file. That's more than Sony's 1.10 does, on purpose, and for
LoadExecPS2 as well as the note. Whose modules answer to the names is the ROM's affair:
the console's own on a console, which do the card's authentication as agreed, and Tabula's
own in an image of Tabula's, when it has them (milestone 3).

## A start that isn't from the ROM

On a console handed to Tabula's kernel, the only start Tabula has is one it makes itself:
the kernel, in memory, started again from its first instruction, with what it was handed
kept. It isn't needed for the note in an image of Tabula's, and it's the only way the note
can be tried on the console while the ROM there is Sony's: reboot, kernel again, IOP
restarted, card's modules, `mc0:/APPS/PS2MCP/ps2mcp.elf` loaded and running under Tabula's
kernel, with nothing of the old session left.

It would be asked for as the ROM's reboot is: the same call with an argument that says
which, and for ps2mcp's `reboot` a kernel told at the hand-over which of the two the bit
means. It's a stage of its own, after the note works in the emulator.

## Stages

1. **The note, the call and the start, in the emulator**, in an image of Tabula's: a test
   that leaves a note for a file on `host:`, reboots, and finds the file's program running
   with its arguments; that the uses run out and `OSDSYS` comes back; that a note with a
   wrong sum is passed over; that a missing file gives way to `OSDSYS`.
2. **Card names in `EELOAD`**: the two modules asked for first. In the emulator under the
   console's BIOS with Tabula's kernel handed the EE, where the IOP and its card modules
   are Sony's and the emulator has a card.
3. **The start that isn't from the ROM**, in the emulator and then on the console, each
   console try asked for: recovery into ps2mcp from the card, under Tabula's kernel.

## Open

- **Whether memory outlasts the reset button.** If it doesn't, the note is lost with a
  press and the start is the ordinary one, which the sum makes safe. It can be measured
  only when the ROM that starts after the press is one that doesn't clear memory first:
  not on this console as it is.
- **Whether a console's kernel uses 0x80000400.** It doesn't matter to an image of
  Tabula's. A kernel handed a console writes the note over whatever Sony's kernel kept
  there, which is gone by then anyway.
- **A way to hold the note off from the console itself**, a button held at the start, waits
  for the pad's driver (milestone 3).

## To agree

1. **The uses**: a note that's taken a set number of times and written again by the program
   it starts, as above; or a note that stands until it's taken away, with nothing to stop a
   loop but the button.
2. **Where the note is kept**: memory, as above, which a reboot keeps and the button may
   not; a file on the card would outlast both, and would be written at every change.
3. **The card's modules loaded by `EELOAD`** for LoadExecPS2 too, where the console's 1.10
   doesn't.
4. **The start that isn't from the ROM**, stage 3: wanted, or left until Tabula is the ROM.
