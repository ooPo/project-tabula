# Design

**Superseded, 2026-12-15,** by [../design.md](../design.md) and [../plan.md](../plan.md). Kept as it stood: the first design, its milestones as first numbered, and what was measured before anything was written.

Started 2026-12-06, from a conversation between Naomi and Claude, when nothing was built.
Each part says whether it's **agreed**, a **goal**, **later** or **open**. Naomi agreed the
first sections on 2026-12-06, and what it is and its milestones again on 2026-12-15;
"Milestones" has what's built.

## What it is (as agreed again, 2026-12-15)

**The PlayStation 2's BIOS, documented and written again with nothing of Sony's in it.**
It's there so that programs and games start from a state that's known and the same every
time: first for Project Emotion's probes, which Sony's BIOS was getting into by what it
leaves uninitialised or undefined, and then for any emulator that wants a BIOS it can ship.

- **For emulators it's one ROM image:** the EE's kernel and loader, the IOP's core and
  modules, and a first program of its own.
- **On a console it's the EE's kernel alone,** put in memory over Sony's by a program
  that's launched there, for probes that need the known start. Sony's IOP stays, and with
  it Sony's own authentication of memory cards.
- **It has no monitor of its own.** ps2mcp is the debugger everywhere, and staying through
  a game is ps2mcp's work, under Sony's BIOS as under Tabula (ps2mcp's `docs/games.md`).
  Tabula's kernel gives ps2mcp's code on the EE a place that lasts, and that's all.
- **Everything is measured on a console, or watched under Sony's BIOS in the emulator,
  before it's written,** and what's written down of that is a product of its own.
- **What doesn't change:** no code, data or keys of Sony's; no cryptography; none of
  PS2SDK's libraries in the kernel or the core.

It was first set down, 2026-12-06, as a replacement BIOS with a monitor of its own in the
image, to be taken whole to a console. Naomi gave its purposes in order on 2026-12-15:
documenting the BIOS, implementing it for emulators, the hardware so that ps2mcp survives
during games, a general replacement if that follows, and then enhancements. The third
turned out to be ps2mcp's to do, which leaves Tabula the form above.

Work on a console is judged by whether it serves the known start for probes, and not by
how much of Sony's it puts aside.

## Agreed

- **Its own repository,** beside Project Emotion and ps2mcp, under the same licence.
- **Aligned with ps2mcp.** ps2mcp is the monitor, on a console and for an emulator, so the
  tools that work on a console today work with Tabula. Where a change to ps2mcp makes more
  sense than bending Tabula, ps2mcp changes. (Until 2026-12-15 this said Tabula would have
  a monitor of its own that spoke ps2mcp's protocol.)
- **A small core, with two interfaces over it.** The core is written for today: its own
  threads, memory and devices. Sony's interfaces, the EE's system calls by number and the
  IOP's exports by library and ordinal, are a compatibility layer above it. A clean
  interface for new programs sits beside that layer, not inside it.
- **Measurement first.** The known start state comes before games.
- **Documentation is a product,** as it is in Project Emotion ("What gets written down",
  below).
- **Left out for good:** MagicGate's cryptography, the DVD player, PlayStation 1 games.
- **Never written:** a console's own settings, and a memory card unless a program asks.
- **Memory cards on a console are authenticated by Sony's own modules,** which are in the
  console's ROM and stay there. A module of Tabula's own that relays the card's challenge to
  the drive's controller, with no keys, is a recorded option and nothing more.

## SIF and the first IOP (agreed 2026-12-12)

[sif-and-iop.md](sif-and-iop.md): one core of Tabula's own with Sony's libraries registered
by name from the start, built in three stages, the wire between the processors specified
by watching it in the emulator, and a port for the IOP's printing.

## Numbers a console can't be asked for (agreed 2026-12-07)

Some of what the kernel writes can't be read back from a console: the GS's registers for a
display mode are the first. Such a number is worked out from a standard or from public
documentation, and checked on a console as far as a program can see. Only what that leaves
open is taken from watching what Sony's kernel leaves in the hardware, in an emulator; each
such number is marked *watched* where it's written and where it's documented, with the
experiment that watched it kept. [ee-kernel/display.md](../ee-kernel/display.md) is the first
table of them.

## The rule for compatibility

**A game must not be able to tell, unless it asks.** It sorts every improvement:

- **Invisible, so free:** the start state, a crash screen where Sony's kernel hangs, the
  monitor, a program's exit returning somewhere sensible, loading from any device, a quick
  boot.
- **Behind the old interfaces:** a disc served from a file, memory cards as files, other
  controllers shown as a DualShock 2. A game sees `cdrom0:`, `mc0:` and the pad as ever.
  What answers faster than the real thing is visible, so the default keeps the real pace.
- **Only when asked:** time-slicing, guard pages, bigger tables, a network interface. Games
  rely on threads of one priority not pre-empting each other, and some read through null
  pointers.

What a game can see, and so what must be kept:

- **The EE's system calls,** about 130, with `SetSyscall`: SDKs patch the kernel when a
  program starts, some at fixed addresses, and that has to be absorbed.
- **How a program starts:** its address, arguments and registers, and what the loader does
  to the IOP first.
- **The IOP's core exports.** Games replace the drivers and link their own modules against
  the ROM's core.
- **The RPC services** for files, modules, the disc, the card and the pad, by their numbers.
- **Files by name in `rom0:`.**
- **Settings and the disc's boot file.**
- **Time, roughly.** How long a call takes and which thread runs next, closely enough that
  no race in a game goes the other way.

## The start state (agreed in aim; the table is [start-state.md](../start-state.md)'s)

Before each program, every unit is reset to values in a table kept here: the GIF, both
VIFs, the DMA controller and its channels, the timers, the interrupt masks, COP0's Cause,
the GS's privileged registers and the SPU2. A test program prints them. The table is the
same on a console and in an emulator.

Sony's kernel resets some of these and not others: VIF0's ROW and COL, the GIF's tag
registers and Cause's upper bits are left from the program before, and each loader leaves
its own marks. Project Emotion's probes have to work around that today.

## The image, and its two wrappers (agreed)

- **The image** is a ROM in the format Sony's uses: reset code first, a directory of names
  and sizes, then the files. Games ask for ROM files by name, so the format is part of the
  interface.
- **For an emulator,** the image is the BIOS file, run from the reset vector. Nothing else
  is there, so this form has to be whole.
- **For a console,** a program on the memory card carries the image. Started as homebrew
  is, it replaces the EE's kernel, which is a copy in RAM, restarts the IOP with Tabula's
  modules, and hands over to Tabula's loader. It lasts until the reset button. Nothing is
  flashed.

On a console, whatever Tabula hasn't got can fall back to Sony's ROM, so it can grow there a
module at a time with games running throughout. In an emulator it has to stand alone.

One build gives both: `tabula.bin`, the 4 MB image, and `TABULA.ELF`, the program for the
card with the image inside it.

**An emulator needs nothing of Sony's, and has no fallback.** That includes memory cards. A
card is authenticated in a conversation between two chips, the card's and the drive
controller's, and a BIOS only carries their messages. On a console both chips are real and
the card insists, which is why Sony's modules stay in use there. In an emulator both are
emulated: Project Emotion's controller answers every authentication command with success,
with no cryptography, and its card acknowledges. Tabula's own card module can read and write
such a card directly.

So the two forms aren't equally whole at each milestone. A card works on a console from the
start, through Sony's modules, and in an emulator once Tabula has a card module. The probes
don't use one.

## In C (agreed)

C with a little assembly, built with the PS2 toolchain and none of PS2SDK's libraries in the
kernel. Rust was weighed: the IOP's processor has a target and the EE's 128-bit registers and
calling convention are poorly served.

## The specification is a set of probes (agreed)

Small programs that ask Sony's kernel what a call does in each case, recorded from a console
and kept, as Project Emotion keeps its hardware suites. Tabula is held to the record. The
record only observes, so nothing of Sony's comes with it, and it would serve anyone writing a
kernel for an emulator.

## What gets written down (agreed)

Project Emotion's first product is its documentation of the hardware, and its emulator is
what does what the documentation says. Tabula is the same, a layer up:

- **Sony's BIOS, as measured.** How the ROM is laid out, what each system call and each
  export does and in which cases, what a program finds when it starts, what's left from the
  program before. A page for each family, each with what was asked of a console and a list
  of what's still open, as Project Emotion's hardware pages have.
- **Tabula's own behaviour.** Where it does what Sony's does, the same page says so. Where
  it differs on purpose, the page says what, why, and why a game can't tell.
- **Findings as they happen,** in `docs/discoveries.md`: what was expected, what a console
  said, and what it took to see.

What a console's kernel does when asked is a fact, and so is how its ROM is arranged. Its
code is not ours to describe line by line, and no page will.

## Goals

### Lockstep

With the same start state on a console and in an emulator, and ps2mcp on both, a program
can be run to the same point on each and its memory and registers compared. A console
becomes the judge of whole programs, and "where does the emulator first differ" a tool.
Interrupts arrive when they like, so it holds for the stretches between them.

Nothing is scheduled for it. ps2mcp and the start state are what it needs, and their
design mustn't rule it out.

## Later

### A general replacement on hardware

Tabula's IOP on a console, and games there over the whole of it. Not set, and only if it's
wanted. What was designed and built toward it before 2026-12-15 is shelved, not removed,
and is where this would start: [console-iop.md](console-iop.md)'s stages,
[iop-handover.md](iop-handover.md)'s module and core, which run in the emulator, and
[monitor.md](monitor.md). Their tests go on passing until Naomi says to take them out. On
a console the card's authentication stays with Sony's modules whatever comes.

### Enhancements

Not set. Each would be a switch that's off unless asked for, so that the image stays what
was watched.

### A file to start after a reboot

The kernel can start the machine again from its ROM ([ee-kernel/reboot.md](../ee-kernel/reboot.md)).
A note that names a file for Tabula's own start to load after it, so that a hang ends in a
loader and not in the first program, is written up as a possible plan and put off
(2026-12-13) until Tabula is nearer complete: [ee-kernel/recovery.md](../ee-kernel/recovery.md).

### A console that tests itself

The image could carry the hardware suites and run them with no computer attached, so that
someone with another model could send back what theirs does. Everything measured so far is
one SCPH-30001's.

Not needed until someone with another console wants to help, and where its results would be
written is a question of its own.

## Milestones (as agreed again, 2026-12-15)

| | What | Done when | State |
|---|---|---|---|
| 0 | The census: what games and probes ask of a BIOS | the extent is written down | Done |
| 1 | The EE's kernel, the loader and the least of an IOP, in the emulator | Project Emotion's hardware suites give the same with no ROM of Sony's | Done |
| 2 | The kernel on a console, for probing | probes run under it on the console and match the record, with ps2mcp brought back after each | Done, but for what [console.md](console.md) still lists as open |
| 3 | The IOP's core in the emulator | every module test passes, and a first game boots with nothing of Sony's | Done: the module tests pass and all ten games start ([milestone-3.md](milestone-3.md)) |
| 4 | **Games in the emulator** | the census's ten games run as they do under Sony's BIOS, held to it by their steps, their modules' lines and their pictures | **The main work now.** All ten start and run so, as far as each was taken: minutes at most, none played through |
| 5 | The documentation complete for what 0 to 4 touched | every interface used has its page and its record | Goes on beside 4 |

A general replacement on hardware and enhancements are under "Later", above, with no
milestone.

As first set, 2026-12-06, milestone 2 had a monitor of Tabula's own in it, 4 had games on a
console, and 5 was "the improvements behind the old interfaces". The paragraphs below are
of that time and say what was done when.

**Milestone 0's census is made** (2026-12-07): [census.md](../census.md), written by
`scripts/census` from counts Project Emotion's emulator makes. Its three measurements are in
[discoveries.md](../discoveries.md): the ROM's speed and a program taking the kernel's exception
vector, both on a console, and the IOP's restart, seen in the emulator and not yet watched
on a console. Milestone 0 is done but for that.

**Milestone 1's proof is made** (2026-12-12): Project Emotion's hardware suites give under
Tabula's image, with no ROM of Sony's, what they give under Sony's BIOS 1.60, 260 of 299 as
the console and the same ones ([sif-and-iop.md](sif-and-iop.md) has the table and what it
took). The kernel gives seventeen probes the answers a console's kernel gave them
([ee-kernel/kernel.md](../ee-kernel/kernel.md), `make test`), and the three stages of the IOP's
side are built, LoadExecPS2 the last. The image is the emulator's form alone: its reset
takes memory and the caches as fit to use, which an emulator's are. Milestone 2 is next:
[console.md](console.md) is its design, agreed 2026-12-12.

The specification has its first pages (2026-12-07):
[semaphores](../ee-kernel/semaphores.md), [threads](../ee-kernel/threads.md),
[interrupt handlers](../ee-kernel/interrupts.md), [SetSyscall](../ee-kernel/setsyscall.md) and
[what a started program finds](../ee-kernel/start.md), 285 answers from a console, kept in `tests/results` and
run again by `scripts/probe`. The 34 system calls the probes make come first
([census.md](../census.md)), a family at a time.

**Milestones 0 to 2 are agreed.** They are a BIOS for measurement, useful if nothing follows,
and the emulator comes before the console because a try there takes seconds and can't hang
anything. For them the core stays as small as the probes need: the modern part isn't
designed before something runs.

**Milestones 3 to 5 are a sketch,** to be looked at again after 2, with the census in hand.
The IOP's threads and modules must be right before anything boots, and how much that is
isn't known yet. **Milestone 3 has been looked at** (2026-12-13):
[milestone-3.md](milestone-3.md) has what the ten games bring, a first game, steps, and the
decisions made. It's agreed, the same day. Its largest finding is that nine games of the
ten restart the IOP with new copies of most of the core's modules from their own discs, so
"games' modules linked against it" holds for one game, ttt, and for the rest the core is
what's under theirs.

## Open


- **A game's restart of the IOP, watched on a console.** In the emulator it's software: a
  module of the ROM's jumps to the ROM's `IOPBOOT`, at a fixed address, and never to the
  reset's ([discoveries.md](../discoveries.md)). So Tabula's own modules can take the request
  and bring Tabula's back. The console's ROM has the same file in the same place, but its
  restart hasn't been watched.
- **How much of the EE's kernel has to change hands at once.** A program can take the common
  exception vector on a console and give it back ([discoveries.md](../discoveries.md)), so the
  kernel in memory is replaceable. The whole of it, with its other vectors, its data and its
  hold on SIF, is milestone 2's to work out.
- **Where the monitor lives.** Settled, 2026-12-15: it's ps2mcp, and where its parts live
  is ps2mcp's question. As first asked: on the IOP it would outlast an EE program that crashes or
  takes the exception vectors, if the IOP can stop the EE, which isn't known. Asking a
  console could hang it.
- **`rom0:` on a console:** left to Sony's ROM, since 2026-12-15, with Sony's IOP.
- **The clean interface's shape.** Put off until the core exists; room is kept for it.
- **Other models.** Later consoles run the IOP's code on another processor. Yours first,
  with nothing assumed that rules them out.

## Measured so far

- **The kernel is a small part of what games run.** Counted in Project Emotion's emulator on
  2026-12-06, over eight scenes of seven games: under 6% of the EE's instructions in seven
  scenes, most of it `FlushCache` (632 instructions, 1,700 times a second in two games) and
  one game's 10,200 interrupts a second at about 270 each. The eighth, at 37%, is a thread
  that spins on a semaphore. So faster system calls are worth little, and the effort belongs
  in the IOP's memory, file access and what games can't see.
- **What the probes ask is small, and what games ask isn't** ([census.md](../census.md),
  2026-12-07, ten games and 83 probe programs under BIOS 1.60). The probes make 34 of the EE's
  system calls, and games 73. On the IOP no probe brings more than a small module of its
  own, which calls 7 libraries, and fifteen of the ROM's modules are seen at work for them:
  the threads, the timers, DMA, the vertical blank, files and the ROM's, standard output, the
  loader, SIF's RPC and its files, and for some the card, the pad's port and the disc. A
  module is seen when it calls another, so one that only answers, as the interrupt manager
  does, is at work too and isn't in that count. A game brings 20 to 38 modules of its own, which
  between them call 480 exports of the ROM's libraries and of each other's. Milestone 1 is
  the first list, and milestone 3 the second.
- **Programs put handlers of their own under 15 system call numbers** with `SetSyscall`, the
  same ones in nearly every game and every probe: 8, 84 to 91, 131, 252 to 255 and 300. They
  come from the SDK's start-up code, so the kernel has to take them from the first program.
- **Games ask the ROM for few files by name.** Every open of a file in `rom0:` that all ten
  games show is one the BIOS's own programs make on the way to a game; the only other is
  `rom0:SECRMAN`, in nine, and the probes' are `rom0:SIO2MAN`, `MCMAN` and `MCSERV`. The
  census counts from the reset and can't yet tell the browser's opens from a game's, which
  is worth separating before milestone 3.
- **A program can take the kernel's exception vector and give it back** (a console,
  2026-12-07): the vectors are in memory, nothing protects them, and the console stayed whole.
- **The ROM is read at about 4.4 MB a second by either processor** (a console, 2026-12-07):
  copying the image is cheap, running from it uncached isn't possible, and only code that
  runs rarely could stay there. That matters to the emulator's form alone.
- **On BIOS 1.10, `LoadExecPS2` can't load from a memory card:** the loader restarts the IOP
  first, to a list with no card modules (ps2mcp, 2026-12-04).
- **A program that returns from `main` under ps2link loses the console** until its button is
  pressed (Project Emotion, 2026-12-04).
