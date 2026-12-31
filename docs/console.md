# Tabula's kernel on a console

Tabula's kernel put in the place of Sony's on a console, with the console's own IOP kept:
how it gets there, what was measured there, and how the console comes back.

**State, 2026-12-29:** done, on two consoles. On an SCPH-30001 with BIOS 1.10, since
2026-12-14, and on an SCPH-70011 with BIOS 2.00, Tabula's kernel takes the EE from Sony's,
ps2mcp answers again over it, and seventeen probes give there the answers the console's
own kernel gave. The kernel's way in for a system call and its choosing of the thread to
run were written again on 2026-12-28 and 29 ([ee-kernel/speed.md](ee-kernel/speed.md)),
and that kernel was on the SCPH-70011 the day it was done, [below](#the-kernel-as-written-again-2026-12-29). ps2mcp can bring its loader back after a program that started
itself again, and can send the console back to its own BIOS, without the console's button.
Sony's IOP is kept throughout. The design this was built from, with every try on the
console in order, is [history/console.md](history/console.md).

**Held by:** `make handover`, in the emulator. On the console nothing runs by itself: each
try is asked for, and its answers are kept in `tests/results/`.

It's for probing: a program started under Tabula's kernel finds the hardware in the state
of [start-state.md](start-state.md), whatever ran before.

## On an SCPH-70011, under BIOS 2.00

**2026-12-26,** with ps2mcp 2.0.0 started from its
memory card: `PLAIN.ELF`, built against that loader and unchanged otherwise, took the EE
from Sony's 2.00 kernel, ps2mcp answered again over it, `sema` gave 70 of 70, ps2mcp's
`reset` brought the loader back still under Tabula's kernel, and its `reboot` brought the
console's own kernel back with ps2mcp answering 11 seconds later. The button wasn't
needed. Rehearsed first in the emulator under 2.00, through ps2mcp over its network, with
another program run after each step.

The other sixteen probes of the table below followed the same day, in one hand-over, each
with another program run after it and `exec` last: every one gave the count it gave on the
SCPH-30001 but `vsync`, 5 of 6, and `sif`, 22 of 25, and what those two didn't match is
as-started values the record lists as the loader's (the GS's CSR above its low bits, and
three of the SIF's registers as the IOP of 2.00 leaves them). So Tabula's kernel answers
on a console of BIOS 2.00 as Sony's 1.10 kernel answered on its own. What Sony's 2.00
kernel answered there was asked next.

**Sony's 2.00 kernel, asked on the SCPH-70011 the same day.** Seventeen records are now
that console's, under ps2mcp 2.0.0: `sema`, the three of threads, `start`, `intc`, `dmac`,
`tlb`, `vsync`, `display`, `vparam`, `modes`, `sif`, `sysregs`, `handlergp`, `sbus` and
`setsyscall`. Every answer that changed is one the records list as the loader's, and
`make test` passes against them: at what these probes ask, 2.00's kernel is 1.10's.

**Six more, 2026-12-26,** each rehearsed in the emulator through ps2mcp with a program run
after it: `entry`, `file`, `gspage`, `hardware`, `sifdma` and `tlbwrite`. `file` and
`tlbwrite` gave the SCPH-30001's answers, every one; `sifdma` and `gspage` differ in two
numbers as started and a time; `entry` and `hardware`, which say as much of the loader as
of the kernel, differ in 21 and 18 lines.

### The kernel as written again, 2026-12-29

With the three ways in for a system call and the lines of threads
([ee-kernel/speed.md](ee-kernel/speed.md)), on the SCPH-70011 under ps2mcp 2.0.0:
`PLAIN.ELF` took the EE from Sony's 2.00 kernel and ps2mcp answered again over it. The
same seventeen probes followed in one hand-over, each with another program run after it
and `exec` last. Every one finished, and every answer was the record's or one the record
lists as the loader's: `sema` 70 of 70, `thread` 58 of 59, `thread2` 35 of 35, `thread3`
36 of 36, `start` 16 of 19, `intc` 23 of 23, `dmac` 27 of 27, `tlb` 197 of 197, `vsync` 6
of 6, `display` 25 of 29, `vparam` 36 of 39, `modes` 44 of 44, `sif` 23 of 25, `sysregs`
91 of 91, `alarm` 22 of 26, `setsyscall` 22 of 22 and `exec` 28 of 28. ps2mcp's `reset`
then brought the loader back still under Tabula's kernel, and its `reboot` the console's
own kernel, with ps2mcp answering 12 seconds later. The button wasn't needed. The whole
of it was rehearsed first in the emulator under 2.00, through ps2mcp over its network,
and gave the same counts but `vsync`'s, 5 of 6 there.

### With the watch and the trace gone, 2026-12-31

The kernel after milestone 6 ([plan.md](plan.md#after-the-first-six)), on the SCPH-70011
under ps2mcp 2.0.0: `PLAIN.ELF` took the EE from Sony's 2.00 kernel and ps2mcp answered
again over it. Sixteen probes followed in one hand-over, each with a program that exits
run after it, which came back to the loader with its code each time. Every one finished,
with the counts of 2026-12-29 or better: `sema` 70 of 70, `thread` 58 of 59, `thread2`
35 of 35, `thread3` 36 of 36, `start` 17 of 19, `intc` 23 of 23, `dmac` 27 of 27, `tlb`
197 of 197, `vsync` 6 of 6, `display` 25 of 29, `vparam` 37 of 39, `modes` 44 of 44,
`sif` 23 of 25, `sysregs` 91 of 91, `alarm` 22 of 26 and `setsyscall` 22 of 22; what
differs is as-started values the records list as the loader's. ps2mcp's `reset` brought
the loader back still under Tabula's kernel in 6 s, and its `reboot` the console's own
kernel with ps2mcp answering 13 s later. The button wasn't needed. Rehearsed first in the
emulator the same way, which gave the same counts but `vsync`'s 5 of 6, `start`'s 16 and
`vparam`'s 36. `exec` wasn't asked: with the kernel's watch gone, nothing on the EE
answers for a program that has started itself again (below).

**`iforms` followed the same day,** in a hand-over of its own, rehearsed the same way:
48 of 48 under Tabula's kernel on the SCPH-70011, a program run after it. Those are the
handler's forms the shortest way answers. Its record is still the watched one: Sony's
kernel on a console hasn't been asked.

**The picture was tinted purple through that first run,** as Naomi saw it on the
console's component cable. The hand-over carried nothing of the video output's number
([ee-kernel/display.md](ee-kernel/display.md#setgsvparam-and-getgsvparam)): a console's
start has it at 1, Tabula's kernel started with 0, and so its SetGsCrt sent a component
cable red, green and blue. `vparam` had said so both days, 132 as started where Sony's
kernel has 133, in a line counted as the loader's. The hand-over now asks Sony's kernel
with GetGsVParam and gives the number on, and `vparam` on the console answered 133 as
started, 37 of 39. **The tint is gone:** Naomi saw the picture the same evening, the
console handed over again and left under Tabula's kernel.

**The console's settings weren't carried either,** which `start` had said in the same
way: GetOsdConfigParam's word was 0 under Tabula's kernel where the console's own has
0xE201401B, its language and screen among it. The hand-over now asks for the word and,
as a program's start does when the word says the console is a later one, for the four
bytes of GetOsdConfigParam2, and gives both on. On the SCPH-70011 the same evening a
program that asks as PS2SDK's start asks got the same from both kernels, the word and
the bytes 02 70 02 01, and `start` answered 17 of 19; the kernel stayed three minutes
with nothing run before the console's own was brought back. The first try at it stopped
the hand-over's program in the emulator's rehearsal and never went to the console: the
settings' calls keep fewer registers than the two asked before them.

Of the lines still set aside there, two of `sif`'s numbers differ from the record as
started, 0x10000 for 0x14000 and 0x70000 for 0x72000, and those are the record's
leftovers and not the kernel's: the two bits are ps2mcp's own, one its rescue raises and
one its game mode, and the console's own kernel read 0x10000 and 0x70000 the same
evening, as Tabula's had. They're the link's registers, which the hand-over doesn't
touch. The rest are addresses, a thread's number, a timer's count and what a call leaves
in a register.

Three weren't that console's then; `alarm` is since 2026-12-31:

- **`alarm`** gave two answers there that aren't the SCPH-30001's: with two alarms set,
  one call where there were two, and the other's argument first. The emulator under 2.00
  gives the SCPH-30001's. Looked into the same day and not explained
  ([ee-kernel/alarms.md](ee-kernel/alarms.md)). On 2026-12-31 it was traced to the
  probe's own pair, whose second alarm the library never rings there, and the record was
  made the SCPH-70011's with those three answers set aside as the library's.
- **`exec` cost the console's button,** as this page says below that it does under Sony's
  kernel, and its answers were lost with it. In the emulator ps2mcp's module got the
  console back by writing over the EE's exception vectors; on the console the EE never
  reached them. So that way back isn't one for a program that has started itself again,
  and the emulator takes an exception there that a console doesn't.
- **`execkeep`** wasn't asked: it starts itself again too.

## How it gets there

`build/PLAIN.ELF` is an ordinary program that ps2mcp runs from the host. Nothing is
written to the memory card and nothing is flashed, and it lasts until the console is
started again.

1. It carries Tabula's kernel. While Sony's kernel still answers it asks for what has to
   be carried over: the link's numbers, the video output's, and the console's settings. Then, with interrupts off
   and in kernel mode, it waits for both channels of the link to the IOP to be idle.
2. It copies Tabula's kernel over Sony's, which is a copy in memory, renews the caches by
   the cache's own instructions, and enters it.
3. Tabula's kernel starts as it does at a reset, but for three things: memory and the
   caches are already fit to use, the IOP isn't touched, and its first program is ps2mcp's
   loader, still in memory, started at its entry.
4. The loader finds its module on the IOP as it left it, and ps2mcp answers again, with
   Tabula's kernel under every program it's given.

| | Before | After |
|---|---|---|
| The five exception vectors | Sony's | Tabula's |
| The kernel's code and data | Sony's, under 0x80080000 | Tabula's, 0x80001000 to 0x8003FF40 |
| The TLB | 48 entries, measured | Written again, the same |
| The interrupt and DMA masks, the timers, the VIFs | As the last program left them | As Tabula's kernel sets them |
| The IOP, its modules, the network, `rom0:`, the card | Sony's, and ps2mcp's | Untouched |

A program's library writes into the kernel's memory at 0x80074000 to 0x80076FFF and runs
what it wrote, on a console as in the emulator; Tabula's kernel keeps clear of it.

## The builds

| File | What it is |
|---|---|
| `build/PLAIN.ELF` | The kernel as it is everywhere else. The one to use |
| `build/console/tabula-<probe>.elf` | For the emulator: the hand-over with a probe as the first program (`scripts/probe <name> --handover`, `make handover`) |

**A kernel that stops says so on the screen,** since the serial port shows nothing there:
handed a console, it puts both of the GS's pictures off and blinks the background against
black. White is a system call the kernel hasn't got, cyan an exception of the TLB's,
yellow an address or a bus error, red any other stop; the hand-over's own program shows a
steady red if it can't go on. Until 2026-12-31 there were two builds more, with a colour
for each stage a first program passed and a trace of the kernel's calls played out
through a word the IOP could read ([history/console.md](history/console.md) has what they
found). They went with the kernel's watch: ps2mcp says what a console last did, and the
kernel handed a console is now the one that's timed and checked everywhere else.

They're built against ps2mcp's loader as it's built beside this repository, whose entry
and `gp` they hold, so the loader on the console has to be that build.

## Getting the console back

That's ps2mcp's work, and the kernel has no part in it. ps2mcp's module asks the EE to
stop a program or to start again by raising a bit of the link's flags, which a handler
the loader leaves with each program answers; a program that ends by itself lands in the
loader. A program that starts itself again with ExecPS2 loses that handler, and one that
takes the kernel's vectors never runs it: then ps2mcp's `reset` and `reboot` are made by
its module on the IOP, which starts the console again from its ROM, and Tabula's kernel
is handed it again. That's what the emulator shows; on a console the EE runs its vectors
from its instruction cache and may never reach what the module wrote, as was seen under
Sony's kernel on 2026-12-26 (above), so **a program that starts itself again isn't run
on a console under either kernel.** Nothing helps when interrupts are off for good.

Until 2026-12-31 the kernel watched those bits itself and had a reboot of its own
([history/reboot.md](history/reboot.md)). Both went once ps2mcp was seen to do as much
without them ([plan.md](plan.md#after-the-first-six)); what's lost is the loader back
under the same kernel after a program that started itself again.

## What was measured there

*Measured, 2026-12-14,* the kernel as it stood that day, without the button once:

| Probe | Answers as the console's own kernel's | | Probe | Answers |
|---|---|---|---|---|
| `sema` | 70 of 70 | | `dmac` | 27 of 27 |
| `thread` | 58 of 59 | | `tlb` | 197 of 197 |
| `thread2` | 35 of 35 | | `vsync` | 6 of 6 |
| `thread3` | 36 of 36 | | `display` | 25 of 29 |
| `setsyscall` | 22 of 22 | | `vparam` | 36 of 39 |
| `start` | 18 of 19 | | `modes` | 44 of 44 |
| `intc` | 23 of 23 | | `sif` | 24 of 25 |
| `exec` | 27 of 27 | | `sysregs` | 91 of 91 |
| `alarm` | 22 of 26 | | | |

Every answer not counted is one the record lists as the loader's and not the kernel's.

The start state was shown there too, 2026-12-13: nothing a program can write to the
hardware the table holds outlasts the program ([start-state.md](start-state.md)).

Three more probes were measured on the console under its own kernel the same day, and
their records are the console's: `handlergp`, `sbus` and `execkeep`.

## What the console showed that the emulator hadn't

Each is in [discoveries.md](discoveries.md) or the page named.

- **The form of a transfer to the IOP matters.** Tabula sent the IOP's tag and the data as
  two pieces; the console's IOP took the wrong words. Sony's kernel, watched, sends up to
  seven quadwords of the data in one run with the tag, and Tabula now does
  ([ee-kernel/sif.md](ee-kernel/sif.md)).
- **A kernel that replaces code has to empty the processor's memory of where branches
  went,** with the instruction cache. A build whose code had moved by a few instructions
  stopped until it did. Not shown to be the cause.
- **Two faults of the cache in the link's code:** the kernel's buffers for a transfer
  shared a cache line with two counters, and it copied the loader's answers through the
  cache.
- **`FlushCache(1)` stopped the console** ([ee-kernel/start.md](ee-kernel/start.md)).
  Tabula's does nothing for 1.
- **A reset of a VIF leaves three of its registers** on the console, and clears them in
  the emulator ([start-state.md](start-state.md)).
- **`alarm` run after `setsyscall` gets 16 of 26 under any kernel:** the earlier probe
  replaces ReleaseAlarm and a replaced call outlasts the program
  ([ee-kernel/exec.md](ee-kernel/exec.md)). On a console `setsyscall` is run after `alarm`.

## Running a probe there

    ../ps2mcp/.venv/bin/python scripts/probe <name> --console <address> --asked

**Every try on the console is asked for first,** with what it does and what it risks. A
kernel that stops there shows nothing, and is ended by the button.

**A probe that leaves something behind has a build for a console,**
`make build/probes/console/<name>.elf`, which leaves that out (`PROBE_CONSOLE`). Under
ps2mcp the loader has to outlast the program, and the program's memory doesn't:

| Probe | Left out for a console | Why |
|---|---|---|
| `calls` | SetCPUTimerHandler, SetCPUTimer, SetPgifHandler, SetVInterruptHandler | They give the kernel a handler that's in the program. |
| | SetVTLBRefillHandler and SetVCommonHandler to none | They take a handler of the kernel's away. |
| | SetSyscall of 0x1F0 | Past any number measured: where the table ends isn't known. |
| | _InitTLB | It's `reset`'s to ask. |
| | CpuConfig, EnableCache, DisableCache, call 0x65 and their forms | The caches are what the emulator can't show, as FlushCache given 1 was; they're `config`'s to ask. |
| | ResetEE | It turns off the interrupt line ps2mcp's part on the EE listens on ([ee-kernel/hardware.md](ee-kernel/hardware.md)): `stop` then goes unanswered. |
| `misc` | Interrupt2Iop of 14 and 15, and the flags read | Flag 14 is ps2mcp's own, and a flag set stays set. |
| `reset` | All but what ResetEE does to the vertical blank's lines | Its marks go into the DMA controller and it writes the TLB in kernel mode: either could cost the link. It puts the lines back as it found them. |
| `timer` | All but the four that turn one handler on and off | The rest ends with the kernel's own interrupt handlers replaced. |
| `config` | All but CpuConfig and its form | Turning a cache off may lose what it holds, as FlushCache given 1 does; call 0x65 has no name and sits among the cache's calls. |
| `small` | iFlushCache given 1 and 3 | Given 1 the cache's call doesn't come back on a console ([ee-kernel/start.md](ee-kernel/start.md)). |

`thread4` leaves nothing behind and goes as written: it ran there the same day, as the
tracing form and then plain, and its record is the console's. All four were rehearsed
under BIOS 2.00 and ps2mcp 2.0.0 in the emulator on 2026-12-31, a program run after
each. `reset` as written can't go under ps2mcp at all.

**`small` didn't finish on the SCPH-70011** under Sony's kernel, the same day: a minute
passed with none of its lines, ps2mcp's `stop` ended it, and a program run after it
exited as it should. It prints at its end, so the run doesn't say where it stood. It had
gone as the plain build, against the rule here that a first run is the tracing one
(`build/probes/trace`), which now also says which stretch it has reached.

**The tracing build, run twice after, placed it:** all 62 answers of its first half came,
and it stood in the stretch where a thread makes the handler's forms. Read from its memory
while it stood, 26 of that stretch's answers were in, which leaves it inside the 27th:
iFlushCache given 0. ps2mcp held it at the instruction after that call's `syscall`, with
interrupts on, and the thread that waited on the deleted semaphore hadn't run. Whether
it's the cache's call alone that doesn't come back, or what the five calls of a
semaphore's before it left, isn't known: `experiments/2026-12-31/iflush` makes the cache's
calls alone, each said first. **Run there, FlushCache given 0 came back, in 2,039
cycles, and FlushCache given 1 didn't:** nothing more came, ps2mcp found no thread of the
program running to hold, and its `stop` was answered. That's the thread's own form, so
the handler's form isn't the whole of it. **Given 0 and 2 both forms came back,** in a
second run. So `small` had stood in iFlushCache given 1, not 0: the count read from its
memory was one short, the last store to it being among what the call threw away.

**None of this was new.** The first console had stopped at FlushCache given 1 on
2026-12-07, once past ps2mcp's `stop` and needing its button
([discoveries.md](discoveries.md)); `probes/start.c` leaves it out for that reason, and
[ee-kernel/start.md](ee-kernel/start.md) said so. `small` was written later against the
emulator, where all four return, and went to the console without those lines being read.
Before a probe goes there, each call it makes is looked up in these pages first.

**`thread4`, `misc` and `calls` followed,** each as its tracing form first, and each
ran to its end with a program run after it: `misc`'s eight answers and `thread4`'s were
the emulator's but for a thread's number, and of `calls`' 90 the 25 that differ are
thread numbers, counts as started and that console's own settings and chip. Their records
are the console's for what was asked there.

**`small`'s console build then ran there to its end,** as the tracing form first: 120
answers, 107 the emulator's, and its record is the console's since
([ee-kernel/small.md](ee-kernel/small.md)).

Two of the first half's answers aren't the watched record's: MachineType answered 32768
where the emulator has 0, and GetGsHParam returned -8 and gave -1, -8, 24 and -8, before
SetGsHParam and after it alike. Neither has been looked into.

**Rehearse a probe alone, in an emulator started for it.** `calls` as written passed its
first rehearsal only because `misc` had run before it and left flag 14 set, which is how
ps2mcp's module knows the EE has answered a rescue: `stop` then seemed to work. Alone, it
left `stop` unanswered every time.

**`iforms`, `intrregs`, `reset`, `timer` and `config` went last,** the same day, the
first two as written and the others as their console builds: every answer was what BIOS
2.00 had given in the emulator, 48, 64, 6, 16 and 16 of them. `iforms`' and `intrregs`'
records are the console's; the other three stay the emulator's, with the answers the
console confirmed marked in them.

## What a console isn't asked, and why

Under ps2mcp, on Sony's kernel. Each of these stays what the emulator gave under the same
BIOS, or what the first console gave.

| Probe or part | Why not |
|---|---|
| `exec`, `execkeep` | The program starts itself again, and nothing of ps2mcp's on the EE outlasts that: `stop` and `reset` then need the EE to reach rewritten vectors, which on 2026-12-26 it didn't, and the button was needed. Under either kernel, since Tabula's watch went. `execkeep`'s record is the SCPH-30001's, from before that was known. |
| `deci2` | It makes the debugger's call, two of whose requests stopped Sony's kernel in the emulator, and leaves sockets open with handlers in its own memory. |
| `tty` | The terminal it asks is ps2mcp's own device there, put in to carry a program's lines: the answers would be the loader's. |
| `promise` | It's of Tabula's choice, what its kernel keeps across a call, and Sony's kernel has no answer of its own to it. |
| `calls`: fifteen calls | The table above. |
| `misc`: the link's flags | Flag 14 is ps2mcp's. |
| `small`: iFlushCache given 1 and 3 | Given 1 the call doesn't come back on a console. |
| `reset`: the pieces ResetEE sets again, and _InitTLB | The marks that show them go into the DMA controller, and the TLB is written in kernel mode. |
| `timer`: the processor's timer and the three handler calls | They replace handlers of the kernel's that nothing brings back. |
| `config`: the caches and call 0x65 | A cache turned off may lose what it holds. |
| A handler that changes $s0 to $s7 or `fp` | It stopped Sony's kernel in the emulator; no probe makes one. |

A clean console with a way to print that isn't the loader's, or a loader that can be put
back by itself after anything, would open most of these. Neither is planned.

## What it doesn't show

Anything of the IOP's side: Tabula's core, its module files, LoadExecPS2 or a game. Those
are held in the emulator only. Tabula's IOP on a console was designed, partly built, and
shelved on 2026-12-15 ([history/](history/README.md)).

## Open

- **`deci2` isn't for a console.** Its record is watched. It makes the debugger's call,
  two of whose requests stopped Sony's kernel in the emulator, and it leaves sockets open
  with handlers in its own memory.
- **`thread` stopped once** under the plain build, 2026-12-13, at ReferThreadStatus, and
  never since. The kernel's idle loop and the first instructions of its vectors were
  changed that day; neither is shown to have been needed.
- **What Sony's kernel has going at the hand-over** that a program can't see: a timer it
  uses, an interrupt it expects.
- **Project Emotion's hardware suites under Tabula's kernel.** They're recorded under
  ps2link, another first program; starting ps2link under Tabula's kernel hasn't been
  tried.
- **Other consoles.** Everything here is one SCPH-30001.
