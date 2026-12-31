# Design

What Project Tabula is, and the rules it's built by. Where the work stands is in
[plan.md](plan.md). How it got here, with the designs that are finished or were set aside,
is in [history/](history/README.md). Agreed by Naomi, 2026-12-15, after a first design of
2026-12-06.

## What it is

**The PlayStation 2's BIOS, documented and written again with nothing of Sony's in it.**
It's there so that programs and games start from a state that's known and the same every
time: first for Project Emotion's probes, which Sony's BIOS was getting into by what it
leaves uninitialised or undefined, and then for any emulator that wants a BIOS it can ship.

- **For emulators it's one ROM image:** the EE's kernel and loader, the IOP's core and
  modules, and a first program of its own.
- **On a console it's the EE's kernel alone,** put in memory over Sony's by a program
  that's run there, for probes that need the known start ([console.md](console.md)).
  Sony's IOP stays, and with it Sony's own authentication of memory cards.
- **It has no monitor of its own.** [ps2mcp](https://github.com/ooPo/ps2mcp) is the
  debugger everywhere, and staying through a game is ps2mcp's work, under Sony's BIOS as
  under Tabula. The kernel is to know nothing of ps2mcp ([plan.md](plan.md#after-the-first-six)).

Work on a console is judged by whether it serves the known start for probes, and not by
how much of Sony's it puts aside.

## What it won't hold

- **No code, data or keys of Sony's,** and nothing taken from disassembling Sony's BIOS.
  What a console's kernel does when asked is a fact, and so is how its ROM is arranged. Its
  code is not ours to describe line by line, and no page will.
- **No cryptography.** MagicGate, the DVD player and PlayStation 1 games are left out for
  good. On a console a memory card is authenticated by Sony's own modules, which are in the
  console's ROM and stay there ([iop/secrman.md](iop/secrman.md)).
- **None of PS2SDK's libraries in the kernel or the IOP's core.** Its public headers are
  read as documentation. Its modules may be loaded as they're built, as any program's are.
- **Nothing written that lasts:** not a console's settings, and not a memory card unless a
  program asks.

## How it's specified: measured, or watched

Everything is asked of the real thing before it's written, in one of two ways, and each
page says which:

- **Measured:** asked of a console by a small program kept here (`probes/`), with the
  console's answers kept as the record (`tests/results/`). Tabula's kernel is held to the
  record (`make test`). Twenty-three of the records are an SCPH-70011's, with BIOS
  2.00; `alarm` and `execkeep` are still an SCPH-30001's, with BIOS 1.10, and `exec` is
  watched under 2.00
  ([plan.md](plan.md#toward-bios-200)).
- **Watched:** seen in Project Emotion's emulator running Sony's BIOS, where a console
  can't be asked or hasn't been. The IOP's side is specified this way: a test module or
  program runs under Sony's BIOS 2.00, what it prints is kept, and Tabula's core is held
  to it; until 2026-12-26 the records were 1.10's, with 1.60 checked against them (`tests/`, `make whole`). A watched fact is the
  emulator's account of Sony's code, and is weaker than a measured one.

Some of what a kernel writes can't be read back from a console, the GS's registers for a
display mode first among them. Such a number is worked out from a standard or from public
documentation and checked on a console as far as a program can see; what that leaves open
is watched, and marked so ([ee-kernel/display.md](ee-kernel/display.md)).

The records only observe, so nothing of Sony's comes with them, and they'd serve anyone
writing a kernel for an emulator.

**Which console, from 2026-12-24.** The SCPH-30001 has a modchip
([discoveries.md](discoveries.md)), so what's asked from here on is asked of an SCPH-70011
nobody has modified, whose BIOS is 2.00. **From 2026-12-26 that's the BIOS Tabula is held
to** ([plan.md](plan.md#toward-bios-200)); until then it was 1.10. The records the
SCPH-30001 gave stand until each is asked again, and a record says which console gave it.
When the console's answer and the emulator's under 2.00 differ, the emulator is what's
wrong until shown otherwise.

## What gets written down

The documentation is a product, as Project Emotion's is of the hardware:

- **Sony's BIOS, as measured or watched.** What each system call and each export does and
  in which cases, what a program finds when it starts, how the ROM is laid out. A page for
  each family ([ee-kernel/](ee-kernel/), [iop/](iop/)), each with what was asked and what's
  still open.
- **Tabula's own behaviour.** Where it does what Sony's does, the same page says so. Where
  it differs on purpose, the page says what, why, and why a game can't tell.
- **Findings as they happen,** in [discoveries.md](discoveries.md): what was expected,
  what came, and what it took to see.

## The rule for compatibility

**A game must not be able to tell, unless it asks.** What a game can see, and so what's
kept:

- **The EE's system calls,** by number, with `SetSyscall`: a program's library replaces
  some of the kernel's calls as it starts.
- **How a program starts:** its address, arguments and registers, and what the loader does
  to the IOP first.
- **The IOP's exports,** by library and number. Most games bring an image of newer modules
  and restart the IOP with it, taking from the ROM only the names their image leaves out
  ([iop/restart.md](iop/restart.md), [iop/pieces.md](iop/pieces.md)).
- **The services between the processors,** for files, modules, the disc, the card and the
  pad, by their numbers.
- **Files by name in `rom0:`,** and the disc's boot file.
- **Time, roughly:** how long a call takes and which thread runs next, closely enough that
  no race in a game goes the other way.

Anything Tabula does differently is either invisible to a game, as the start state is, or
a switch that's off unless asked for.

## The start state

Before each program the kernel puts the hardware a program can reach into a state kept in
a table, the same every time: [start-state.md](start-state.md). Sony's kernel resets some
of it and not the rest, and each loader leaves its own marks, which is what Project
Emotion's probes had to work around.

## The image

A ROM in the format Sony's uses: reset code first, a directory of names and sizes, then
the files (`tools/mkrom`, [romver.md](romver.md)). Games ask for the ROM's files by name,
so the format is part of the interface. An emulator runs it from the reset vector with
nothing else there, so it has to be whole: an emulator needs nothing of Sony's, and has
no fallback.

## In C

C with a little assembly, built with the PS2 toolchain's compiler and linker.

## Later

Neither is planned, and neither has a milestone.

- **A general replacement on hardware:** Tabula's IOP on a console, and games there over
  the whole of it. What was designed and built toward it before 2026-12-15 was shelved,
  and its code removed on 2026-12-31 ([history/](history/README.md) says where it was
  last), which is where it would start. The card's
  authentication would stay with Sony's modules whatever came.
- **Enhancements:** a crash screen, a disc served from a file, a note of what to start
  after a reboot where the ROM is Tabula's own, which is the one case ps2mcp's restart
  can't reach ([history/recovery.md](history/recovery.md)), a console that runs the
  suites by itself, a console and an emulator run in step and compared. Each would be a
  switch that's off unless asked for, so that the image stays what was watched.
