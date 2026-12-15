# The IOP's hand-over: a design

**Set aside, 2026-12-15, before any console try.** It was written so that a debugger could outlast Sony's IOP on a console. It doesn't give
that under a game: most games restart the IOP with an image that brings its own loader,
and the core steps aside for it. And on a console Tabula is now the EE's kernel alone
([../design.md](../design.md)). It still gives probes an IOP that starts the same every time, and it's all
kept, built and tested, for when that's wanted.

**State, 2026-12-15:** the hand-over runs in the emulator: under Sony's BIOS the module
puts the core in place, the core restarts from the image it carries, and every module
test passes on it ("Built so far", below). Nothing has gone near the console. As first
written, 2026-12-14: a design, nothing built. It's step 3 of [monitor.md](monitor.md)
and stage C of [console-iop.md](console-iop.md): how Tabula's IOP core gets into a
console's memory in place of Sony's, with ps2mcp answering again afterwards. Every step
but the last is emulator-only. The decisions at the end are Naomi's.

## Where it starts from

- **The EE's hand-over works on the console** ([console.md](console.md)): `PLAIN.ELF`
  puts Tabula's kernel in place with Sony's IOP kept, and the kernel's watch brings
  ps2mcp's loader back, or the whole console, without the button.
- **ps2mcp's six IOP modules load on Tabula's core in the emulator** as they do under
  Sony's, up to ps2mcp's "listening" ([monitor.md](monitor.md)). There's no network
  adapter in Project Emotion, so nothing past that has run anywhere.
- **The core has only ever started from the reset's address,** where in the emulator
  Tabula's image is the ROM. On a console that address is Sony's ROM, and so is `rom0:`.
- **Decided:** PS2SDK's modules as they are, their code never taken; and a built image
  may carry the monitor's modules the way ps2mcp carries them (monitor.md, decisions 1
  and 3).

## The idea in one paragraph

The EE's hand-over had to carry the link's state across, because the IOP on the other end
was to notice nothing. The IOP's needn't: **to the EE, the hand-over is made to look like
a restart of the IOP,** which every program on the EE already knows how to live through.
A module run on Sony's IOP puts Tabula's core and its files in memory and enters the core.
The core starts as after a reset, with a fresh link, and then asks ps2mcp's loader on the
EE to start again cold, by the bit of the link's flags ps2mcp itself uses for that. The
loader's cold start does what it does today on Sony's IOP: asks the IOP to restart, waits
for it, and loads its six modules from its own file. ps2mcp answers again, now with
Tabula's core under its modules. **ps2mcp isn't changed.**

That's the way in while the console is reached through ps2mcp. **The way Tabula is likely
to be used on a console is a second one: a single ELF, started as any program is, with no
ps2mcp there** (Naomi, 2026-12-15; a disc of Tabula's isn't likely). It has its own
section below. Both use the same module and the same changes to the core.

## What's put in memory, and where

One module, `IOPOVER.IRX` for now, run by ps2mcp as any `.irx` is. It carries one image in
the ROM's form (`tools/mkrom`): the core, and Tabula's files.

| | Under Sony's, as the module finds it | After |
|---|---|---|
| 0x80000080, the exception vector | Sony's | The core's |
| 0x80001000 to 0x8001F000 | Sony's kernel modules | The core |
| The top of the IOP's 2 MB | Whatever Sony's memory manager lent there | The carried image, kept for good, with a note of where it is |
| Everything between | Sony's modules, ps2mcp's six, this module | The core's to lend, as after a reset |
| Interrupt masks, DMA channels, timers | As Sony's and ps2mcp's modules left them | As the core sets them at its start |
| The link | Up, with Sony's SIFCMD | Fresh, as after a reset |
| The network adapter | Running, under PS2SDK's driver | As that driver left it: what a restart leaves today |
| The EE | ps2mcp's loader waiting, over Tabula's kernel | Untouched until the core asks the loader to start again |

The order in the module: check that it doesn't itself lie where the core or the image
goes, and say so and return if it does; interrupts off; every interrupt masked and every
DMA channel stopped, the link's two after they're idle; copy the image to the top; copy
the core down; jump to the core's start with the note left for it.

## What the core needs that it hasn't got

1. **A start that's told it was handed over.** The note says where the carried image is,
   that the reset's address isn't the core's, and which flag asks the EE's first program
   to start again. At the end of its list the core raises that flag once, after a
   hand-over only. It's the one bit of ps2mcp's protocol the core is told, as the EE's
   kernel is told its bits for the watch.
2. **A restart that never goes to the reset's address.** Today the core's restart and
   REBOOT's file jump to 0xBFC00000, which copies the core in afresh. Handed over, a small
   routine that lies in the carried image does the copying, from the image's own copy of
   the core.
3. **Files from two places, by name.** `rom0:` looks in the carried image first and then
   in the ROM at its address, which on a console is Sony's. That answers design.md's open
   question for this stage: Tabula's for what Tabula has, Sony's for the rest.
4. **Memory that ends under the carried image,** so nothing lent overlaps it.
5. **What ps2mcp's loader asks at a cold start,** which the core hasn't all of. It loads
   its modules from memory in place of a file: the core's heap service lends the memory,
   and its loading service has only the two calls that load from a file. The call that
   loads from memory is to be watched under Sony's BIOS first, as everything is. The
   loader's whole cold start hasn't run on the core, so there may be more. It also patches
   Sony's loading module in memory to allow that second call (PS2SDK's `sbv` patches);
   what those do when they find no module of Sony's to patch isn't known and is the first
   thing the rehearsal shows.

**Item 5, done 2026-12-15.** The loading service's call 6 is written, watched first
(`tests/modules/frombuffer`, 15 lines, the same under BIOS 1.10 and 1.60): Sony's names
such a module "LBbyEE", gives it a number only if it starts, and answers -201 for memory
that isn't a module. PS2SDK's patch finds nothing of Sony's to patch on the core, says -1
and writes nothing, and the core's call 6 needs none. With that, ps2mcp's own loader,
unchanged, cold-starts on Tabula's image in the emulator as it does under BIOS 1.10
there: the restart, the six modules from its memory, the adapter's driver finding no
adapter, and ps2mcp's "listening on port 19779". Nothing else was missing.

## The card

**The first hand-over doesn't touch the card at all.** ps2mcp's loader goes to the card
in two cases only: for `IPCONFIG.DAT` when it doesn't know the console's addresses, which
after its first start it does, and when it's asked to run a program from a card. Then it
asks for `rom0:SIO2MAN` and `rom0:MCMAN`, which the core answers with its own, and the
core's card server reads a card without authenticating it, which only an emulated card
allows. For a console the image is built so that the core's card server answers that
there's no card and sends a card nothing, as `NO_SECRMAN` already leaves the security
library out.

Loading Sony's own three card modules from Sony's ROM onto Tabula's core, so that a card
works on a console as the rule has it (Sony's modules authenticate, Tabula writes no
cryptography), comes after and is its own piece of work.

## Getting the console back

A core that doesn't come up is silent: ps2mcp is on the IOP. But the EE is still running
Tabula's kernel, and the kernel can already send the console back to Sony's ROM, where the
memory card's launcher starts ps2mcp again 23 seconds later with nobody there
([ee-kernel/reboot.md](../ee-kernel/reboot.md)).

**Proposed: a time limit in the kernel's watch.** A program arms it before the hand-over
is asked for. If nothing disarms it within a minute, the kernel reboots the console. The
host disarms it, by running a small program, once ps2mcp has answered over the new core.
So a try that fails on the IOP costs a minute and not the button. It can't help if the
core's failure takes the EE with it, or if the adapter is left in a state Sony's start
can't bring back, and a first try should still have Naomi at the console.

**A success that's really Sony's.** If a restart reaches Sony's ROM by mistake, ps2mcp
comes back just the same. After every hand-over the host reads the IOP's memory through
ps2mcp and compares it with the core's own bytes.

## The rehearsal, in the emulator

Under Sony's BIOS 1.10 the emulator is a console in every respect but the adapter: the
reset's address and `rom0:` are Sony's, and the IOP is Sony's until the module runs.

1. **`scripts/iop-handover-test`:** a program loads `IOPOVER.IRX` from `host:` under Sony's
   BIOS, the core comes up, and the module tests run on it from `host:` as they do on
   Tabula's image. The IOP's counterpart of `make handover`.
2. **A restart from there,** asked as ps2mcp's loader asks it and as a game does, with
   and without an image: the core comes back as itself and Sony's ROM never runs.
3. **Both processors:** the same with Tabula's kernel handed the EE first.
4. **ps2mcp's own loader,** unchanged, started in the emulator over the handed-over
   core: its cold start should get as far as the adapter's driver finding no adapter,
   which is where it gets under Sony's BIOS there.
5. **A game** from a disc over the handed-over core and kernel: the ten of the census,
   as stage B's rehearsal ran them over Sony's IOP.
6. **The time limit:** a core made to stop on purpose, and the kernel's reboot after it.

## Why not the ROM's own way of taking an image

Sony's UDNL takes an image of modules from any device the running IOP has, when it's
loaded as a module ([console-iop.md](console-iop.md), the third watch; the design's first
reasoning had this wrong, from a watch of the link's restart command only). That's a
second road onto a console's IOP, and it's stage A's: Tabula's module files in the places
of Sony's, under Sony's start. This design is still needed for the core itself, which
isn't a set of modules under the ROM's names, and for answering a game's restart with
Tabula's code and not the ROM's. Whether the core could be built as such modules, so that
UDNL brings in all of it, hasn't been looked at.

## Built so far

*2026-12-15, emulator only.*

- **The module,** `console/iopover/`, built by `make build/console/IOPOVER.IRX` (silent,
  and the core raises ps2mcp's flag) and `build/console/iopover-emulator.irx` (the core
  prints to the emulator's port, no flag). It carries `build/console/carried.bin`, the
  core and the pieces' files, 105 KB. It refuses, and says why, if it lies where the core
  or the image goes or if the IOP takes commands somewhere the core can't.
- **The core's changes** (`iop/handed.h` has the note): files looked for in the carried
  image and then the ROM; what it lends ends under the image; a restart copies the core
  in afresh by a few instructions put outside it; the flag raised once; nothing written
  to the emulator's console port unless the note says there is one.
- **`make iophandover`:** each of the 22 module tests, under BIOS 1.10, with a loader
  that first has Sony's IOP load the module, waits for the core to say it has started,
  restarts it as ps2mcp's loader does and waits again. All 22 give the lines watched
  under Sony's: rehearsal steps 1 and 2, for a restart with no image.

- **`scripts/restart-test --handover`:** the five restarts with an image from a disc, as a
  game asks them, on a core handed the IOP: all 90 lines as watched under Sony's. The rest
  of rehearsal step 2.
- **`scripts/iop-handover-test`:** the whole way through ps2mcp, rehearsal steps 3 and 4.
  Under BIOS 1.10, Tabula's kernel is handed the EE with its watch on; the module is
  loaded on Sony's IOP; the core comes up and raises ps2mcp's "start again" flag; the
  watch, finding it unanswered, starts the first program again; and ps2mcp's own loader,
  unchanged, makes its cold start on the core, which restarts from the carried image, takes
  the six modules and ends with ps2mcp's "listening on port 19779". A small program
  (`tests/iophandover/first.c`) stands in for the host that would ask ps2mcp to run the
  module, and hands on to the loader when it's started again.

- **The way back.** The core's own restart brings the core up again, so the kernel's
  reboot ([reboot.md](../ee-kernel/reboot.md)) first sends a command of Tabula's own,
  0x8000001E, and the core then lets the restart that follows go to the reset's address:
  the console's ROM. An IOP of Sony's was watched to pass the number over
  (`tests/modules/sifcmd`). `scripts/reboot-test`'s "both" holds it, and fails without it.

**Found on the way:**

- **Where commands arrive.** The EE goes on sending commands to the old IOP's address
  until its library asks the link again, and that address, 0x00019600 under BIOS 1.10
  and 1.60, is inside the core. The core's own buffer is now there
  ([discoveries.md](../discoveries.md)). An IOP of another version may take them elsewhere;
  the module passes that on if it's in what the core lends, and refuses otherwise.
- **The first start can't speak to the EE.** The core doesn't know where the EE takes
  commands until the EE tells it, which a program does after a restart. So the hand-over
  is always followed by a restart the EE asks for, as the design has it, and nothing
  should be asked of the core between the two.
- **One printf's characters go out together now,** with no other thread's among them: the
  handed-over core showed two lines mixed that the image's timing had kept apart.

**Seen while writing it, for a console, and not settled:**

- **The instruction cache.** The emulator has none on the IOP; a console has. The module
  copies the core over code that may be in the cache, so before it enters the core it
  runs through 16 KB of instructions that do nothing, which leaves a cache of 4 KB,
  mapped directly, holding only those. That the IOP's cache is so is taken from what's
  commonly said of it and isn't measured here. And the core's own two cache calls do
  nothing, which is right in the emulator and wrong on a console whenever a module is
  loaded where another's code was: a core for a console needs a real one. A probe on the
  console could measure both; it would be asked for on its own.
- **Other prints to the emulator's port.** The pieces' files and the starter have their
  own, which a game's start reaches. They'd have to be silenced for a console before a
  game is tried; the way through ps2mcp doesn't reach them.
- **The starter and REBOOT's piece take the ROM's address for Tabula's,** as the core did.
  They matter for a game that brings its own loader, not for the way through ps2mcp.

## The second way in: a launched ELF

One ELF, `TABULA.ELF`'s successor, started from wherever a console's programs are started:
a launcher on a memory card, say. It carries the kernel, the hand-over's module with the
core and Tabula's files, and the first program. Nothing of ps2mcp's has to be on the
console. Its aim is a game from the disc with Tabula under it on both processors.

**The order is the IOP first, then the EE.** The EE's hand-over ends the program that
makes it, so whatever needs Sony's kernel and Sony's IOP's services has to come before.

1. **Under Sony's kernel still,** the program reads what it needs from where it was
   started (the network's addresses, if the monitor is carried), and loads the hand-over's
   module onto Sony's IOP from its own memory.
2. **The module puts the core in place,** exactly as in the first way. The note says
   there's no flag to raise: nobody on the EE is to be asked to start again.
3. **The program waits for the core to say the IOP is up,** as a program waits after any
   restart, with a limit. If the limit passes it shows a colour and goes to the ROM's
   reset, as the kernel's reboot does, so a core that doesn't come up brings the
   console's own start back and not a dead screen.
4. **Then the EE's hand-over,** as `PLAIN.ELF` makes it, with two differences: the link
   is fresh, so nothing of its state is carried and the kernel starts it as after a
   reset; and the first program is the one carried, not ps2mcp's loader. For a game that's
   Tabula's OSDSYS, which starts the disc's program, as the stage B rehearsal's
   `tabula-disc.elf` has it today over Sony's IOP.
5. **The game's own restart of the IOP** is then answered by the core, which reads the
   game's image from the disc with its own drive driver and comes back from the carried
   image.

**What it changes against the first way:**

| | Through ps2mcp | A launched ELF |
|---|---|---|
| Who runs the module | ps2mcp, as an `.irx` from the host | The ELF, from its own memory |
| The EE's kernel when the core starts | Tabula's, handed over before | Sony's, replaced right after |
| What the core does when it's up | Raises ps2mcp's "start again" flag | Nothing more |
| Who brings a monitor | ps2mcp's loader, from its own file | The carried image's list, if it has one |
| A try that fails | The kernel's time limit reboots the console | The ELF's own limit, before the EE changes hands; after that, the button |
| What's seen | ps2mcp answering | The game's picture, or a colour |

**The monitor is optional here, and is where decision 3 of monitor.md is used.** An image
built with the monitor's modules has them at the end of the core's list, started at every
start of the core, a game's restart included. ps2mcp's module takes the console's three
addresses as its first arguments, which the note can carry from what the ELF read; the two
after them are its loader's and it reads them only if they're there. What the module can
do with no loader of ps2mcp's on the EE, and what the kernel would have to answer in the
loader's place, isn't known and is part of what follows the hand-over, not of it.

**What it needs that the first way doesn't:**

- **A way to load a module from the ELF's memory onto Sony's IOP.** ps2mcp's loader does
  it with a call Sony's loading module refuses until PS2SDK's patch has been applied to
  it. The ELF is an ordinary program, not the kernel or the core, so it may use PS2SDK as
  the hand-over's programs do today; or the module can be a file beside the ELF, loaded by
  name. To be chosen when it's built.
- **Sony's card modules for a game.** A game's own card manager needs a `secrman`
  library, which a console's image leaves out. So for most games the card's piece of work
  ("The card", above) comes before this way is of use, not after.
- **The core's drive, pad and sound on a console,** none of which the first way touches:
  ps2mcp's modules use the link, threads, timers and the adapter only.

**Its rehearsal** is the emulator started with the ELF under Sony's BIOS and a game's
disc in the drive: rehearsal step 5 above without ps2mcp's loader in it. The ten games
of the census are the measure, as they were for stage B.

**Which first.** The first way is the one to build first: it reaches a console that can
still say what went wrong, and it tries the module and the core's changes with the least
else new. The second adds the drive, the pads and the card to what a console has to get
right, with only a picture to show for it.

## What the emulator can't show

- **The adapter.** Its driver and the network's modules have never run on Tabula's core
  against hardware. What the core gives them, interrupts, timers, threads, memory, the
  link, has been held to Sony's by tests, and the emulator's hardware under those is held
  to a console's by Project Emotion's probes; the modules' use of it on a console is new.
- **The IOP's hardware as Sony's leaves it on a console at the moment of the hand-over.**
  The emulator's state there is the emulator's.
- **Timing.** The core's drivers have met only the emulator's.

An adapter in Project Emotion (monitor.md, decision 2) would take away the first, the
largest. Without it, the first console try is the first time the monitor runs on the
core, with the time limit behind it.

## What comes after, not designed here

- **A game's restart.** A game that restarts the IOP has no ps2mcp loader on the EE to
  put the six modules back. That's where the image's own list starts them, by decision 3,
  and where ps2mcp's module has to be told the console's addresses some other way than
  by its loader's arguments. That last is a matter for ps2mcp, which is Naomi's tool.
- **The card on a console,** above.
- **What a monitor does under a game:** console output, crash reports, memory, stopping
  and continuing. The launched ELF's section says where its modules come from; what the
  kernel answers on the EE in ps2mcp's loader's place isn't designed.

## The order proposed

1. What the loader's cold start asks that the core hasn't, watched and written (item 5).
2. The core's four changes and `IOPOVER.IRX`, with rehearsal steps 1 to 3.
3. ps2mcp's loader and the games over it, rehearsal steps 4 and 5.
4. The time limit, rehearsal step 6.
5. One console try, asked for on its own with what it does and what it risks.
6. The launched ELF, in the emulator: the ten games over it. Its console try waits on
   the card's piece of work and is asked for on its own.

## Decisions that are Naomi's

1. **The hand-over as a restart,** with the core raising ps2mcp's "start again" flag,
   so that ps2mcp stays unchanged; or a change to ps2mcp instead.
2. **The card left alone** on the first hand-over, the console's image answering "no
   card".
3. **A time limit in the kernel's watch** that reboots the console when nothing disarms
   it.
4. **An adapter in Project Emotion first,** or the first console try made without one
   (monitor.md's decision 2, with this in hand).
5. **The order above,** or another: in particular the first way before the launched
   ELF, though the ELF is where it's going.
