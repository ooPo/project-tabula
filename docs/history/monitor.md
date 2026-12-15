# A monitor that doesn't need Sony's IOP: a design

**Shelved, 2026-12-15:** Tabula has no monitor of its own: ps2mcp is the monitor, and staying through a game is its work ([../design.md](../design.md)). What's here is kept as it was,
for a general replacement on hardware, if that's ever wanted.

**A design, written 2026-12-14. Nothing here is built and none of it is agreed.** It's
the first step of [console-iop.md](console-iop.md)'s stage C: before Tabula's core can
take a console's IOP, there has to be a way to see what it does there, and today's way
lives on Sony's IOP. This says what the monitor is now, what it would take to keep it
without Sony's IOP, the ways that could go, and the decisions, which are Naomi's.

## What there is now

**The monitor is ps2mcp, as it is** ([console.md](console.md)). Its loader is the EE's
first program and its module answers the network from the IOP: memory read and written,
programs run and stopped, crashes caught, the screen taken. Tabula's kernel knows one
thing of its protocol, the watch (`ee/watch.c`): three bits of the link's flags that the
module sets, by which the kernel brings the loader back or restarts the machine when a
program can't be asked to.

**All of it that reaches the network is on the IOP.** The adapter is on the IOP's side,
and between it and the wire's protocol are six modules, loaded by the loader on top of
Sony's:

| Module | Whose | What it is |
|---|---|---|
| `ps2dev9` | PS2SDK's | the expansion bay's driver |
| `netman` | PS2SDK's | the network manager |
| `smap` | PS2SDK's | the adapter's driver |
| `ps2ip-nm` | PS2SDK's | lwIP, the TCP/IP stack |
| `ioptrap` | PS2SDK's | catches the IOP's exceptions |
| `ps2mcp` | ps2mcp's own | the protocol |

So "a monitor without Sony's IOP" is, at its least, those six on Tabula's core.

## What the six ask of a core

*Counted, 2026-12-14, from the modules' import tables against the core's export tables as
built.* 207 functions of 15 libraries, the six's own exports among them. **Of those,
Tabula's core has all but 36,** counting a function once for each module that asks for it:

| Library | Asked | Not written | Which |
|---|---|---|---|
| `sysclib` | 36 | 10 different functions, some asked by several modules | 4, 5, 7, 8, 13, 17, 32, 35, 36, 38 by number |
| `thmsgbx` | 6 | all 6 | the whole library: message boxes, which no census game's start needed |
| `thbase` | 35 | 4 | 9, 10, 19, 40 |
| `sifcmd` | 11 | 4 | 15, 16, 24, 25 |
| `loadcore` | 11 | 4 | 3, 4, 5, 7 |
| `cdvdman` | 1 | 1 | 29, the drive's S command by number, for the console's model |
| `modload` | 1 | 1 | 7 |
| `excepman` | 2 | 2 | 5, 6: found when the trap module was loaded, 2026-12-14, and not in the count of 36 |
| the rest | 104 | none | intrman, ioman, sifman, stdio, sysmem, thevent, thsemap, timrman, dmacman, and the six's own |

That's a list of the size of a game's, and smaller than the first game's was. Each would
be watched under Sony's BIOS first, as every library has been.

**What the count can't say** is whether the functions that are written do what the
adapter's driver and lwIP need: interrupts from the expansion bay, a DMA channel no game
uses, many threads at once with timeouts. That shows only when they run.

**Written since** (each watched first, the same under BIOS 1.10 and 1.60):

- `sysclib`'s ten, 2026-12-14 (`tests/modules/clib`, 72 lines).
- `thbase`'s four and all of `thmsgbx`'s six, 2026-12-14 (`tests/modules/boxes`, 63
  lines): a thread ended or let go of its wait from outside, the clock as seconds, and
  message boxes.

- `loadcore`'s list of libraries and its release of one, `modload`'s LoadStartModule and
  `cdvdman`'s command by number, 2026-12-14 (`tests/modules/lists`, 26 lines). The
  core's libraries are now kept as Sony's shows its own: ps2mcp's module looks through
  the list for a library and puts a function of its own in another's place. The two
  cache flushes the count had as unwritten were written, as nothing, which is what the
  core's caches need.

- `sifcmd`'s four, the IOP as the one that calls a server on the EE, and a server or a
  queue of its own taken away, 2026-12-14 (`tests/modules/client`, 21 lines). What
  Sony's returns from taking a queue away, when the queue was there, was neither the
  queue nor nothing and wasn't identified; the core returns a queue.

- `excepman`'s two, 2026-12-14 (`tests/modules/traps`, 33 lines,
  [iop/excepman.md](../iop/excepman.md)). The count of 36 had missed them: it took a library
  that was there by name alone as having its functions. The trap module registers its
  handlers with these, and the core's vector now enters a module's handler as Sony's does.

All 38 are written.

## The six modules on the core, in the emulator

*2026-12-14.* A program loaded the six from `host:` in the order ps2mcp's loader starts
them, on Tabula's core and under BIOS 1.10. Each said and returned the same on both:

| Module | Under 1.10 | On Tabula's core |
|---|---|---|
| `ps2dev9` | "unknown dev9 hardware", stays | the same |
| `netman` | stays | the same |
| `smap` | -200: `ps2dev9` left no library, there being no adapter | the same |
| `ps2ip-nm` | stays | the same |
| `ioptrap` | "ioptrap starts", stays | the same |
| `ps2mcp` | "listening on port 19779", stays | the same |

That's as far as the emulator takes them: Project Emotion has no network adapter, so the
adapter's driver never starts and nothing can connect. Going further needs either an
adapter there (decision 2) or the console.

## What can't be tried in the emulator

**Project Emotion has no network adapter.** The six can be loaded on the core there and
would get as far as the driver looking for its hardware. Everything past that, which is
everything a monitor does, would be tried for the first time on the console, where a
failure is silence. That's the main risk of this whole stage, and it shapes the choices
below.

## Where it could live

### 1. ps2mcp's modules, on Tabula's core

The six as they are, with the 36 functions written. The stack stays PS2SDK's lwIP and the
protocol stays ps2mcp's.

- **For:** nothing new to design, the protocol and the host side unchanged, and the work
  is the kind this project has done ten times: a module's imports, watched and written.
- **Against:** it can't be tried before the console without an adapter in the emulator,
  and it puts PS2SDK's modules on Tabula's IOP. They'd be loaded modules, as a game's
  are, and not part of the core, but the rule about PS2SDK was written for the kernel and
  the core and this is near it: Naomi's to say.
- **A game's restart:** today the module is lost at every restart, with Sony's IOP. On
  Tabula's core the six could be in the image's own list and come back by themselves
  after each restart. That holds for a game that keeps the ROM's core, one of the ten.
  The nine that bring their own LOADCORE load their own list and wouldn't load ours;
  whether one of the few names they do take from the ROM could bring the monitor in
  with it isn't known.

### 2. A monitor of Tabula's own on the IOP

Our own driver for the adapter and our own small stack under the same protocol.

- **For:** nothing of anyone else's, and it could be made part of the core, so that it's
  there under any game's modules.
- **Against:** ps2mcp's protocol is over TCP, and a TCP of our own is a project in
  itself, with the same blindness in the emulator. It would only be worth it after 1 has
  shown what the adapter needs.

### 3. An adapter in the emulator first

Not a place for the monitor but what would let 1 or 2 be tried before the console: the
expansion bay and the adapter in Project Emotion, enough for the driver to come up and
frames to pass to the host.

- **For:** every later step becomes a rehearsal and not a blind try. It would also let
  ps2mcp itself run in the emulator under Sony's BIOS, which would test ps2mcp, and
  give the console's own probes a second place to run.
- **Against:** it's emulator work of some size for hardware no game of the census uses,
  and the emulator's rule is that its hardware is held to a console: the adapter's
  registers would want probes of their own.

## What stays on the EE

Nothing changes there. The loader stays the first program, the watch stays the kernel's,
and what the loader does for the protocol on the EE, running programs, reading the EE's
memory, taking the screen, already runs on Tabula's kernel.

## What's proposed

1. **Write the 36 functions,** watched first, and load the six on the core in the
   emulator as far as they go. *Done, 2026-12-14: 38 as it turned out, and the six load
   as under Sony's (above, "Written since").* It's needed by every way above but a
   monitor of our own,
   it's emulator-only, and message boxes and the rest are things games past the census
   will ask for anyway.
2. **Then decide on the adapter in the emulator,** with what step 1 showed of how far the
   six get without one.
3. **The IOP's hand-over** is a design of its own after that: how a module on Sony's IOP
   puts the core in its place with the link kept, which nothing here settles. *Written,
   2026-12-14: [iop-handover.md](iop-handover.md).*

No step here goes near the console.

## Decisions that are Naomi's

1. ~~**PS2SDK's network modules on Tabula's IOP,** as loaded modules and not as part of the
   core: within the rule or not.~~ **Decided, 2026-12-14:** PS2SDK's modules as they are
   is fine, and none of their code is taken into Tabula. So the first way is open, and
   the 36 functions are written as every other has been, from watching Sony's BIOS.
2. **An adapter in Project Emotion:** wanted, and if so before or after the 36 functions.
3. ~~**Whether ps2mcp's modules may be carried in Tabula's image** for a console, so that a
   restart brings them back.~~ **Decided, 2026-12-14:** yes, the way ps2mcp carries them.
   Nothing of PS2SDK's is in the repository: the build takes the five modules as built
   from the toolchain's image (`$PS2SDK/iop/irx/`) and ps2mcp's own from its build, and
   they're in the built image only. An image without them stays the default. How the
   image's list starts them, and what ps2mcp's module is told at a start (its loader
   gives it the network's settings today), belongs to the hand-over's design.
4. **The order above,** or another.
