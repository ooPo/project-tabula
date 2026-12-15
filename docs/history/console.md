# The console's form: milestone 2

**Finished, 2026-12-14.** The current page is [../console.md](../console.md). Kept as it stood: the design, and every try on the console in order.

**A design, written 2026-12-12 and agreed by Naomi the same day,** its six decisions as listed. Nothing here is built yet. It says what
milestone 2 is, what's already known that bears on it, a way to do it in steps that each
show something, what every step risks on the console, and the decisions that are Naomi's.

Milestone 2, from [design.md](design.md): *the same on a console, with Sony's IOP kept; the
start state and the monitor. It proves that suites recorded under Tabula match the record.*

## Where it starts from

- **The kernel answers what a console's kernel answered,** probe for probe: seventeen
  probes, with their records from the SCPH-30001 (`make test`). But every one of those
  answers was given in Project Emotion's emulator. Tabula has run on no console.
- **A program can take the common exception vector on the console and give it back**
  (*measured,* [discoveries.md](../discoveries.md)): the vectors are in memory, Status has BEV
  clear, nothing protects them, and a cache line is renewed with the cache's own
  instructions.
- **The kernel's TLB is the console's own,** entry for entry (*measured,* `probes/tlb.c`),
  so the map doesn't change when the kernel does.
- **Programs' libraries write into the kernel's memory** at 0x80074000 to 0x80076FFF and
  run what they wrote (*found,* discoveries.md). Tabula's kernel ends at 0x8003FF40 and
  keeps clear of them.
- **`FlushCache(1)` stopped the console** (*measured,* [ee-kernel/start.md](../ee-kernel/start.md)).
  Tabula's does nothing for 1.
- **ps2mcp's loader comes back by its entry.** Its protocol is answered by its module on
  the IOP, over TCP. Its part on the EE sits at 0x01A00000 and starts again from its first
  instruction whenever a program ends, by ExecPS2 on its own entry, finding the IOP as it
  left it (ps2mcp's `console/ee/loader.c`). So what the EE runs can change under it, as long
  as the IOP isn't restarted and something starts the loader again.

## The plan in one paragraph

`TABULA.ELF` is an ordinary program that ps2mcp runs from the host. It carries Tabula's
kernel. With interrupts off and in kernel mode it quiets the EE's hardware, copies the
kernel over Sony's where that lies in memory, renews the caches, and enters it. Tabula's
kernel starts as it does at the reset, but for three things: memory and the caches are
already fit to use, because Sony's boot made them so; the IOP isn't touched; and its first
program isn't `OSDSYS` but ps2mcp's loader, which is still in memory, started at its entry
as ExecPS2 would start it. The loader finds its module on the IOP, and the console answers
ps2mcp again, now with Tabula's kernel under every program it's given. It lasts until the
console's button.

## What changes hands, and how

All of the EE's kernel at once, with nothing running between:

| | Sony's, as the program finds it | After |
|---|---|---|
| The five vectors, 0x80000000 to 0x80000200 | Sony's | Tabula's stub at each |
| The kernel's code and data | Sony's, under 0x80080000 | Tabula's, 0x80001000 to 0x8003FF40 |
| The TLB | The 48 entries measured | Written again, the same |
| Status, and the interrupt and DMA controllers' masks | As the loader's program left them | As Tabula's kernel sets them at its start |
| The timers, the VIFs, the channels' directions | As left | As `ee/hardware.c` sets them |
| The link to the IOP | Sony's kernel's count of transfers, and 32 numbers kept for programs | Read first with SifGetReg and given to Tabula's kernel; the channels left as they are |
| The IOP, its modules, the network | Sony's kernel, Sony's modules, ps2mcp's | Untouched |

The order in the program: interrupts off; wait for both of the link's channels to be idle;
read what's to be carried over; copy the kernel; write back the data cache and empty the
instruction cache, by the cache's instructions and not by FlushCache, which is a call
through the vector being replaced; jump to the kernel's start.

Three things the kernel needs that it hasn't got:

1. **A start that isn't the reset's.** It's told where its files are (EELOAD is the only
   one it reads on a console, 2 KB, which fits after the kernel) and what to start first:
   an address, a `gp` and one argument, in place of `rom0:OSDSYS`.
2. **The link's state given to it,** in place of the fresh state it assumes after a reset.
3. **Pending interrupts put down** before it lets any through: on a console things have
   happened before it arrives.

Nothing else of the emulator's form changes, and the image for an emulator stays as it is.

## With Sony's IOP kept

- **`rom0:` is Sony's ROM,** because Sony's IOP is what answers a program's file calls.
  That settles the open question in design.md for this milestone: nothing is served from
  Tabula's image.
- **The card is Sony's modules' affair,** as agreed. Tabula's EE kernel never sees it.
- **Tabula's IOP core doesn't run on the console in this milestone.** Its drivers are the
  emulator's form's until milestone 3.
- **LoadExecPS2 on the console would restart Sony's IOP,** through Tabula's EELOAD, which
  sends what Sony's sends. That takes ps2mcp's module with it, as it does under Sony's
  kernel today. It isn't part of this milestone's proof and no probe makes the call.

## The monitor

design.md has the monitor in this milestone, speaking ps2mcp's protocol. **Proposed: for
milestone 2 the monitor is ps2mcp's own loader and module, as they are.** They already
read and write memory, run and stop programs, catch crashes and take the screen, and
they'd do it over Tabula's kernel as over Sony's, through the system calls the loader
makes. Those calls become a test of the kernel in themselves. A monitor of Tabula's own, in
the image, is needed when Tabula has to stand without ps2mcp: milestone 3 or later.

What the loader asks of a kernel hasn't been listed. It's to be counted in the emulator
before anything goes near the console: `scripts/census` over ps2mcp's loader.

## The start state

**Written since, 2026-12-13: [start-state.md](../start-state.md).** As designed here: agreed in aim in design.md, its table unwritten. It comes after the hand-over works,
because it's where Tabula's kernel begins to differ from Sony's on purpose, and the proof
below wants the kernel as like Sony's as it can be first. Then: a probe reads every register
a program can, under Sony's kernel after a cold start and under each loader; the table is
written from that; Tabula's kernel sets it before each program; the same probe shows
nothing left over from the program before.

## Steps, and what each risks

Each step in the emulator first. The emulator has no caches and no real bus, so it shows
mistakes of logic and none of timing or of the caches.

| | Step | Where | Shows | Risk on the console |
|---|---|---|---|---|
| 1 | The loader's calls counted; any the kernel hasn't got, written and probed | Emulator | What the loader needs | None |
| 2 | `TABULA.ELF` under Sony's BIOS 1.10, taking over and starting a probe packed into it | Emulator | The hand-over's logic | None |
| 3 | The same on the console, with a probe that prints through Sony's IOP | Console | Tabula's kernel runs on hardware | **A hang, ended by the button.** Nothing is written anywhere that lasts |
| 4 | The first program is ps2mcp's loader | Console | The console answers ps2mcp over Tabula's kernel | A hang, as above |
| 5 | `scripts/probe <name> --console` for the seventeen | Console | **The proof:** the records match under Tabula's kernel | A probe that hangs under Tabula and didn't under Sony's |
| 6 | The start state's table, and its probe | Both | Programs start clean | Small |

Step 3 can't tell anyone why it failed: a console that hangs shows a black screen or the
last picture. So step 3's program fills the screen with a colour at each stage it passes: the
GS's background colour, with both of its pictures turned off in PMODE. Those are two of the
GS's registers and neither is one of its sync registers, so the television's signal isn't
touched. Step 2 is run until the emulator shows every colour in order.

Every try from step 3 on is a hang risk and is asked for before it's run.

## Built so far

- **Step 1, the loader's calls** (2026-12-12). ps2mcp's loader holds 56 system call numbers
  in its file, its libraries' included. Run under BIOS 1.10 in the emulator to where it waits
  for a program, it makes 36 of them, and Tabula's kernel has every one. Of the 56 the kernel
  hasn't got four: Exit, RotateThreadReadyQueue, the handlers' form of ReleaseWaitThread and
  GetOsdConfigParam2, none in the loader's own source, all in what's linked with it; and a
  fifth, 130, that nothing has named. The emulator has no network adapter, so the loader's
  paths for a program given, stopped or crashed weren't run there.
- **Step 2, the hand-over** (2026-12-12): `console/`, a program of 2 KB and the files it
  carries, and the kernel's start for being handed a console (`ee/handover.h`,
  `ee/main.c`). It makes itself a system call to get into kernel mode, which needs nothing
  of PS2SDK's. `scripts/probe <name> --handover` runs it with a probe inside under the
  console's BIOS 1.10 in the emulator: Tabula's kernel takes the EE, Sony's IOP goes on,
  and the probe prints through it. All nineteen probes get the console's answers, each with
  the count it has on Tabula's own image (`make handover`).
- **Step 4's rehearsal** (2026-12-12): with ps2mcp's loader inside as the first program,
  started cold, it restarts Sony's IOP, loads its modules and says it's listening, over
  Tabula's kernel, in the emulator. Started warm, by its entry with its module already
  there, is the console's case: that was rehearsed later, as far as the loader opening its module,
  with a copy of the loader's file whose mark for a warm start was set.

- **For the console's own caches** (2026-12-12): the kernel renews them after writing its
  vectors, the code it shares and a program of the ROM's, which an emulator never needed,
  and the renewing (`ee/cache.S`) runs from KSEG1, so it isn't fetched through the cache it
  empties. The console's FlushCache goes the same way. On the console since try 1.
- **The console's builds** (2026-12-12): `build/console/coloured-<probe>.elf`, step 3's,
  shows a colour at each stage: blue in kernel mode, teal with the first program in
  memory, green with the kernel in place, yellow with its vectors in, black as the first
  program starts, and red if the hand-over stops. From there the kernel shows how far the
  program gets (`ee/console.c`): grey at its first system call, then blue, yellow, orange,
  green and magenta as it sets a handler for the vertical blank, lets it through, and the
  handler is called, returns and has returned sixty times. A stop of the kernel's blinks:
  white for a system call it hasn't got, cyan for a TLB exception, yellow for an address or
  bus error, red for any other. `build/TABULA.ELF`, step 4's, starts ps2mcp's loader at
  its entry and `gp`, read from ps2mcp's build (`tools/elfsym`), with its one argument.
  A probe carried so isn't given back to ps2mcp when it ends: the loader's part on the EE
  is gone with Sony's kernel, so step 3 ends with the console's button every time.

- **The trace** (2026-12-13), in the coloured builds only. The colours said how far a
  program got and not why it stopped, and with the EE's side stopped ps2mcp can't read the
  EE's memory. Its module on the IOP still answers, and the IOP can read the EE's word of
  the link, which nothing uses once a program's library has started. So the kernel keeps a
  log, of each system call with its first argument, what the link's calls answered, each
  transfer to the IOP with its first words, and each DMA interrupt, and its own thread,
  which runs when no other can, plays the log out through that word, a marker and then a
  word, each held long enough to read, with the link's and the interrupts' registers after.
  Every system call goes the long way in these builds, to be logged.

## On the console

Tries of `build/TABULA.ELF` on the SCPH-30001, 2026-12-12 and 13, each asked for, and
most ended with the console's button.

- **Tries 1 to 3** showed by colour alone that Tabula's kernel runs on the console: it wrote
  the TLB and the vectors, started ps2mcp's loader, took its system calls and took
  interrupts. The loader stopped before it set its handler for the vertical blank, and the
  kernel hadn't stopped. From the host: the module answered, reads of the EE's memory timed
  out, and the flag that asks the EE for something was never cleared.
- **Try 4** left the last system call in the EE's word of the link: the 97th, a WaitSema.
- **Try 5** played the whole log out, 129 words. The loader had sent two packets to the IOP,
  both had left channel 6, and it waited for the answer to the second, a bind. Read on the
  IOP while it still stood: the IOP's buffer for commands held the last quadword of the
  first packet four times over, where the second packet's four should have been, and the
  IOP's channel had gone on to take the second packet's first words for a tag.
- **The fault** was the form of a transfer. Tabula sent the IOP's tag by one of the channel's
  tags and the data by the next. Sony's kernel, watched in the emulator, copies up to seven
  quadwords of the data into a buffer of its own after the IOP's tag and sends them in one
  run, and what's left of a longer piece from where it is. Tabula now does the same
  ([sif.md](../ee-kernel/sif.md)). Why the console needs it is a guess: that the IOP's channel
  reads its data when the tag has come, whether the data has or not.
- **Try 6,** with that: the loader came up under Tabula's kernel. ps2mcp answers, and reads
  the EE's memory again, and what it reads at the kernel's address is Tabula's. That's step
  4.
- **The probes under it,** step 5, the same day: `sema` 70 of 70 answers as the console's
  own kernel gave them, `thread` 58 of 59, `thread2` 35 of 35, `thread3` 36 of 36,
  `setsyscall` 22 of 22, `start` 18 of 19, `exec` 27 of 27, the answers not counted being
  the loader's in the records too. `exec` ends the loader's part on the EE under any kernel
  ([exec.md](../ee-kernel/exec.md)) and should be run last; it was run seventh, and that ended
  the batch. Ten are left.
- **Try 7** stopped with the screen dark green: the kernel in place, and not yet its first
  colour, with nothing sent to the IOP and no trace. Nothing between the two depends on
  the moment: interrupts are off, as the emulator shows Sony's kernel leaves them in a system
  call (Status 0x70020C00), and the hand-over now turns them off itself too. What had
  changed since try 6 was where the kernel's code lies, by a few instructions. The guess
  acted on: the processor remembers where branches went, by address, and the new kernel
  lies at the old one's addresses, so an instruction that isn't a branch could be taken
  for one that was. The renewing of the instruction cache now empties that memory as well
  (`ee/cache.S`), which a kernel that replaces code has to do anyway. Not shown to be the
  cause.
- **Try 8,** with that, came up, and the ten probes left ran under it: `alarm` 22 of 26,
  `sysregs` 91 of 91, `intc` 23 of 23, `dmac` 27 of 27, `vsync` 6 of 6, `sif` 24 of 25,
  `tlb` 197 of 197, `display` 25 of 29, `vparam` 36 of 39, `modes` 44 of 44. With the seven
  before, that's all seventeen of `make test` on the console under Tabula's kernel, every
  answer the console's own kernel's but those the records list as the loader's. That's
  step 5, the proof, with the coloured build: every system call the long way, and the
  kernel's own thread playing the trace.
- **The plain build,** `build/PLAIN.ELF`, the kernel as it is everywhere else, came up at
  its first start, and fifteen of the seventeen gave the same counts as above (`sif` 25 of
  25, one more). Two didn't, and both pass with the coloured build on the console and with
  the plain one in the emulator. `thread` stopped answering after its first answer, at
  ReferThreadStatus, a call that goes the short way. `alarm` got 16 of 26: ReleaseAlarm,
  which goes the long way, answered 0 each time, for an alarm that had rung, for one set,
  and for -1, and released nothing. **Open.** The plain build differs from the coloured in
  two things, the short way for system calls and the kernel's own thread, and
  `build/SHORT.ELF`, coloured with the short way left on, is there to tell which.
- **`SHORT.ELF`** gave `thread` 58 of 59 and `alarm` 22 of 26: the short way isn't it. That
  left the kernel's own thread, which the coloured builds replace and which was one
  instruction, a branch to itself. It's now eight that do nothing and a branch, and each of
  the processor's vectors begins with two that do nothing, as PS2SDK's handlers do. With
  both, the plain build gave `thread` 58 of 59 and `alarm` 22 of 26, twice each. Which of
  the two it was, and how a branch to itself that takes interrupts goes wrong on the
  console and not in the emulator, **isn't known**: one failure and two passes aren't a
  measurement, and a build with one change and not the other would say.
- **The proof on the plain build,** the same start: the other fifteen ran after those, `exec`
  last, with the counts of the coloured build but for `sif`, 25 of 25. So all seventeen of
  `make test` give the console's own kernel's answers under Tabula's kernel as it stands,
  with nothing of the diagnostics in the way.
- **The start state on the console** ([start-state.md](../start-state.md)) found one more fault
  of the link's, of the cache: the kernel's buffers for a transfer shared a line of the
  cache with two of its counters, and the line's writing back put an old transfer's first
  quadwords over a new one's ([discoveries.md](../discoveries.md)).

## Getting the console back without its button

Two dozen presses of the button went into the tries above, and most weren't hangs of the
kernel's. Three kinds: the kernel stopped; a probe that starts itself again (`exec`,
`leftover`) ended ps2mcp's part on the EE, as ExecPS2 does under any kernel; and after any
run under Tabula's kernel the only way to Sony's was the button. Agreed 2026-12-13, for the
second and third:

- **The watch** (`ee/watch.c`). ps2mcp's module asks the EE to stop a program or start
  again by setting a bit of the link's flags, which a handler the loader leaves with each
  program answers sixty times a second. Handed a console by `TABULA.ELF`, `PLAIN.ELF` or
  `SHORT.ELF`, the kernel is told those two bits, and looks at them about twice a second
  from its own timer's interrupt: bits set at two looks running are ones nobody answered,
  and it starts the first program, the loader, again at its entry, in place of whatever
  ran. It's the first piece of the kernel's own monitor ([design.md](design.md)) and the
  only part of ps2mcp's protocol the kernel knows; ps2mcp isn't changed. What a program can
  see of it: timer 3's interrupt stays let through, as it is under Sony's kernel, and the
  timer's compare moves. In the emulator, with the kernel told to act as if it had seen
  the bits, a probe that slept and one that had started itself again were both replaced
  by the first program. It can't help when interrupts are off for good.
- **The way back** (`build/BACK.ELF`, `console/back.c`). Run as any program, it asks the IOP
  to start again with the words Sony's loader was watched to send, waits for it, gets
  into kernel mode as `TABULA.ELF` does and jumps to the reset vector, with Status as a
  reset leaves it. In the emulator, from under Sony's kernel and from under Tabula's handed
  the EE, the ROM's kernel starts again, the IOP starts again, and OSDSYS is loaded. With
  the IOP left as it was, the ROM's start waited on it for ever. **What a console's ROM
  does from there, and whether ps2mcp comes back by itself, isn't known.**

The watch's first two tries on the console, 2026-12-13, showed nothing of the watch. With
`PLAIN.ELF` the `exec` and `sema` probes brought no lines; with `TABULA.ELF` ps2mcp said
the EE wasn't answering while the trace had the kernel answering each request. Two causes,
neither the watch's: the kernel copied the loader's answers through the cache
([discoveries.md](../discoveries.md)), which the build's new layout brought out, and a script
of the tries opened a second connection to a module that serves one. The trace now has
the watch's looks that find a bit set (0xEE) and its restarts (0xEEEE). One fault of the
watch's own, read from ps2mcp's module: its "start again" means the loader started cold,
with the IOP, and the kernel can only start it warm, so `stop` is what the watch can
answer and `reset` isn't. ps2mcp's loader was changed that day to look at the flag itself
when it starts, and start cold if it's set, which lets the watch answer both; the
hand-over files are built against that loader. 
`BACK.ELF` ran on the console that day, under Sony's kernel: the ROM started again and the
console came up as after its button, into the launcher on the memory card that ps2mcp is
started from. So the way back works from Sony's kernel, with ps2mcp to be started by hand
after it.

**Both ran on the console later that day**, with ps2mcp 1.2.1 on it and `PLAIN.ELF` handed
the EE:

- `exec` gave 27 of 27 answers and `sema` 70 of 70, by `scripts/probe` one after the other,
  where the tries before the copy was read from memory had brought no lines.
- `exec` run and then `stop`: answered in 0.7 s, with Tabula's kernel still there after.
  The program had left no resident, so it was the watch that brought the loader back.
- `exec` run and then `reset`: ps2mcp was back in 7 s, started cold with the IOP, still
  under Tabula's kernel, and `sema` then gave its 70 answers.
- `BACK.ELF` from under Tabula's kernel: the console came up in the launcher on the
  memory card, as it had from Sony's, and ps2mcp was started from there by hand.

**The way back is now the kernel's own**, a reboot ([ee-kernel/reboot.md](../ee-kernel/reboot.md)):
the steps of `BACK.ELF` in the kernel, asked for by a call or, through the watch, by a
third bit of the link's flags that ps2mcp sets for its `reboot`. It ran on the console that day, with ps2mcp
1.2.2: `PLAIN.ELF` handed the EE, `exec` run so that no resident of ps2mcp's was left, and
ps2mcp's `reboot` asked. The kernel's watch took the bit, the console's ROM started, and
23 seconds later ps2mcp answered again under the console's own kernel, started by the
memory card's launcher with nobody at the console. `BACK.ELF`, which had shown the steps
work, is gone: `git show 31a8bdf:console/back.c` has it.

So a probe that starts itself again no longer costs the console's button, and neither does
going back to Sony's kernel. A kernel that stops with interrupts off still does.

## The session of 2026-12-14

The kernel had last run on the console early on 2026-12-13, and had since gained the start
of a disc's program from the reset, Deci2Call, a handler's `$gp` and system calls 10 and
11, its code moving with each. Each try was asked for as it came. **All seventeen probes
of a console's record give the console's own kernel's answers under the kernel as it
stood, and the button wasn't needed once.** ps2mcp 1.2.2 was on the console.

| Try | What it did | What came |
|---|---|---|
| 1 | `PLAIN.ELF` handed the EE by ps2mcp | ps2mcp answered again, and the kernel's address read as Tabula's |
| 2 | `sema` | 70 of 70 |
| 3 | fifteen, one after the other | `thread` 58 of 59, `thread2` 35 of 35, `thread3` 36 of 36, `setsyscall` 22 of 22, `start` 18 of 19, `intc` 23 of 23, `dmac` 27 of 27, `tlb` 197 of 197, `vsync` 6 of 6, `display` 25 of 29, `vparam` 36 of 39, `modes` 44 of 44, `sif` 24 of 25, `sysregs` 91 of 91, and `alarm` 16 of 26 |
| 4 | `exec`, then ps2mcp's `reset` | 27 of 27, and the loader back by the watch, still under Tabula's kernel |
| 5 | ps2mcp's `reboot` | the console's own kernel, and ps2mcp answering 21 s later |
| 6 | `PLAIN.ELF` again, `alarm` alone, `reboot` | `alarm` 22 of 26, and back in 21 s |

Every answer not counted is one the records list as the loader's.

**`alarm` after `setsyscall` gets 16 of 26, under any kernel that keeps what SetSyscall is
given.** The `setsyscall` probe replaces calls 253 and 254 and doesn't put them back, 254
is ReleaseAlarm, and a given function outlasts the program that gave it
([ee-kernel/exec.md](../ee-kernel/exec.md)). So in try 3 ReleaseAlarm was whatever lay where
the earlier probe's function had been, and answered 0. Alone on a kernel just handed the
EE, try 6, `alarm` gives its 22. **This is very likely what the plain build's `alarm`
showed on 2026-12-13 too,** above: the same count, and the same ReleaseAlarm that answered
0 and released nothing. That was put down to the kernel's idle loop or its vectors with
nothing to show which, and neither change is shown to have been needed by it. That day's
`thread`, which stopped at ReferThreadStatus, isn't explained by this: `thread` comes
before `setsyscall` in the list. **On a console, `setsyscall` is run after `alarm`,** or
last but for `exec`.

One thing of ps2mcp's met on the way: its `reboot`, asked as the first request of a
connection, is refused on the host before anything is sent, because what the console can
do isn't known until a first request has been answered. A `status` first is enough.

**What it didn't show:** anything of the IOP's side, the module files, LoadExecPS2 or a
game. Sony's IOP is kept, and no probe calls LoadExecPS2 on a console.

**Two of the probes whose records were the emulator's were then run on the console,**
under its own kernel, each asked for (`scripts/probe <name> --console <address> --asked`):

- **`handlergp` gave the emulator's four answers,** and its record is now the console's:
  a handler runs with the `$gp` the program had when it added it. Measured.
- **`execkeep` gave the emulator's four answers too, and cost the button, twice.** A
  function given with SetSyscall and a marked word of the link's both outlast ExecPS2 on
  the console: measured, and its record is the console's. But a probe that starts itself
  again with ExecPS2 ends ps2mcp's part on the EE under any kernel, as the section above
  says of `exec`, and under Sony's kernel there's no watch to bring the loader back: the
  IOP's side answers, and `reset` and `reboot` do nothing. That was known, and forgotten
  when the run was asked for. The first run was put down to the number the probe gave its
  function to, 0x70, which ps2mcp's loader has in its file; the probe was moved to 125,
  run again, and the EE was gone the same way. So 0x70 isn't shown to have mattered.
  **Under Sony's kernel, `exec`, `execkeep` and any probe that starts itself again cost
  the console's button, every time.**

- **`sbus` gave the emulator's ten answers,** and its record is now the console's: what
  adding and removing a handler for one of the link's interrupt causes answers, calls 10
  and 11. ps2mcp went on answering after it, and its `reboot` under the console's own
  kernel took 21 s.

**One probe still isn't for a console,** and would be a decision: `deci2` has a record
watched in the emulator and never measured. It makes Deci2Call, the debugger's, two of
whose requests stopped Sony's kernel in the emulator and are left out of it, and it
leaves sockets open with handlers in its own memory.

`scripts/probe <name> --console <address>` has to be run by ps2mcp's own Python
(`../ps2mcp/.venv/bin/python`), which has what its server imports.

## What the proof is, and isn't

*Suites recorded under Tabula match the record.* Tabula's own seventeen probes are that
directly: their records are this console's, under ps2mcp. Project Emotion's hardware suites
are recorded under ps2link, which is a different first program: starting ps2link from the
card under Tabula's kernel is possible in the same way and is a step after 5, not before.

What a pass won't show: the IOP's core, the drivers, LoadExecPS2, or anything of milestone
3's. They stay proven in the emulator only.

## Decisions, agreed 2026-12-12

1. **How it gets there:** run from the host by ps2mcp, nothing written to the card.
   Putting `TABULA.ELF` on the card comes later and is Naomi's to do.
2. **The monitor for this milestone is ps2mcp's, unchanged,** and Tabula's own waits.
3. **The IOP isn't restarted at the hand-over,** and the link's state is carried across.
4. **`rom0:` on the console is Sony's ROM** while Sony's IOP is kept.
5. **The start state comes after the proof,** not before.
6. **Each console try is approved when it's asked for,** with what it does said first.

## Open

- **Whether ps2mcp needs anything.** The program has to know the loader's entry and `gp`.
  They're fixed by ps2mcp's build today, 0x01A00000 for the first, and could be read from
  its ELF file on the host when `TABULA.ELF` is built. If ps2mcp would rather say them, that's
  a change there.
- **What Sony's kernel has going at the moment of the hand-over** that a program can't
  see: a timer it uses, an interrupt it expects. Step 2 shows what Tabula's kernel finds
  unexpected, in the emulator's terms only.
- **Whether the link's count of transfers matters to Sony's IOP,** or only to the EE's
  callers. If it doesn't, less is carried over.
- **The EE's serial port,** where Tabula's kernel says why it stops. A console as sold shows
  nothing of it, so on the console a stop is silent. A colour for a stop, as in step 3,
  would be kept in the console's form for good.
- **Where the monitor lives in the end,** from design.md: on the IOP it would outlast an EE
  program that takes the vectors, if the IOP can stop the EE, which isn't known, and asking
  could hang the console.
- **Other consoles.** Everything here is one SCPH-30001 with BIOS 1.10.
