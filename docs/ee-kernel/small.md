# Nine small calls that answer

Calls that Sony's kernel has and no game of the census makes, taken together because each
is a few lines: iDeleteSema, GetCop0 and its form for a handler, iFlushCache, MachineType,
PSMode, GetGsHParam, SetGsHParam and GetGsDxDyOffset. The names are PS2SDK's.

**State, 2026-12-31:** measured on an SCPH-70011 under ps2mcp 2.0.0, all but four
answers, and built: Tabula's kernel gives the answers on record. The four are iFlushCache
given 1 and 3, which stay the emulator's: given 1 the call doesn't come back on a console
([start.md](start.md)).

**Held by:** `make test` (`scripts/probe small --tabula`), against the 124 answers in
`tests/results/small.txt`.

**The console gave 107 of its 120 as the emulator had.** The thirteen others are set
aside in `tests/results/loaders.txt` with the emulator's answer, which is Tabula's, and
none is explained yet:

- **MachineType answered 0x8000,** where the emulator has 0. Under ps2mcp in the emulator
  it has answered 0x8000 too, in some runs and not others, so it's something the kernel
  holds and not the machine.
- **GetGsHParam returned -8 and gave -1, -8, 24 and -8,** where the emulator returns 0
  and gives -25, 0, 0 and 0. SetGsHParam changed none of them on either.
- **The Cause register read 0x30030020** where the emulator's reads 0x70000020, by
  GetCop0 and by its handler's form: bits 30, 17 and 16, which are the machine's.

**Watched, not measured,** 2026-12-30: `probes/small.c` under BIOS 2.00 in Project
Emotion's emulator. It isn't for a console as it stands. The forms for a handler were
asked as a thread makes a call and from a handler for the vertical blank.

## What was watched

- **iDeleteSema, 0x49,** answers as DeleteSema does ([semaphores.md](semaphores.md)): the
  semaphore's number, and -1 for one deleted already and for 1000. A thread waiting for it
  gets -1 from its wait, and runs when the caller gives way or the handler ends.
- **GetCop0, 0x63, and iGetCop0, 0x67, answer with one of the processor's own registers,**
  the same as the program reads itself, for each of the 22 the processor has but
  Status. Cause says a system call, and EPC is in the program.
- **Status isn't the program's.** A thread reads 0x70030C11 of its own, GetCop0 answers
  0x70030C00, with user mode and interrupts taken out, and iGetCop0 answers 0x70030C13
  from a thread and 0x70030C12 from a handler: the caller's with the exception's bit in.
  That's the kernel's state while it answers each form.
- **Of a register the processor hasn't got, GetCop0 answers with whatever a register
  held:** 7, 17 to 22, 26, 27 and 31 gave the number of letters the probe had last
  printed. **A number past 31 isn't checked:** 32 gave 38 and then 0, 33 gave -1, and 64
  stopped Sony's kernel. None of that is in the record.
- **iFlushCache, 0x68,** returns 2 for 0, 1, 2 and 3 in the emulator. On a console it
  comes back for 0 and 2 and not for 1 ([start.md](start.md)); 3 hasn't been asked there.
- **MachineType, 0x7E, answers 0.**
- **PSMode, 0x7D, answers nothing:** `$v0` comes back as the caller had it
  (`probes/calls.c`, which fills it first). Status is the same after.
- **GetGsHParam, 0x4C,** writes -25, 0, 0 and 0 where its four arguments point, and
  returns 0. **SetGsHParam, 0x4E, changed nothing that could be seen:** GetGsHParam's
  four numbers were the same after it, given four addresses or four numbers, and after a
  change of display; and a display set after it was given the same registers as one set
  without. What it returns is whatever a register held.
- **GetGsDxDyOffset, 0x80,** takes a display's number and four addresses. For a display
  Sony's has it writes -4 and 0, and for the one of 1080 lines, 0x51, -4 and -2; the
  other two are always 0. For a number that's no display all four are 0. The numbers from
  0 to 0x7F are in `experiments/2026-12-30/smallcalls`: 22 are displays. It returns -4
  for a display, and otherwise four times the number less 2.

## Four more, which count: 0x50 to 0x53

*Measured, 2026-12-31,* on an SCPH-70011 under BIOS 2.00, as watched in the emulator the
day before: `probes/counts.c`, 17 answers,
which `make test` holds Tabula's kernel to (`scripts/probe counts --tabula`).

**PS2SDK names these four for event flags, and under BIOS 2.00 they're nothing of the
kind.** Each takes no argument, writes nothing, and returns how many of something the
kernel has in use (`experiments/2026-12-30/counts`, where the four were asked after one
change of the kernel's state and another):

- **0x50: threads.** One more with a thread made, whether it's started or ended, and one
  fewer with it deleted. A program of PS2SDK's starts with 3.
- **0x51: semaphores.** It starts with 18, its library's.
- **0x52: alarms of the kernel's own** ([alarms.md](alarms.md)), which a program's
  library doesn't use: 0, with a library's alarm set too.
- **0x53: handlers,** an interrupt's and a DMA channel's alike, and one that's turned off
  is still counted. It starts with 2.

Tabula's kernel counts the same things. For the third it counts the alarms set by the
numbers of Sony's own, which Tabula answers with alarms that work
([alarms.md](alarms.md)).

## The processor's Config register: 0x61, 0x62, 0x65, 0x66 and their forms

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator: `probes/config.c`, 36 answers,
which `make test` holds Tabula's kernel to (`scripts/probe config --tabula`), and
`experiments/2026-12-30/cpuconfig`, which mapped them a pair of calls at a time.

- **CpuConfig, 0x66, and its form for a handler, 0x6A, take a number from 0 to 5,** not
  a value for the register: 0, 1 and 2 turn on bit 18, 13 and 12 of Config, and 3, 4 and
  5 turn the same three off. It returns the register as it leaves it. **6 and anything
  more stopped Sony's kernel.**
- **EnableCache, 0x61, and DisableCache, 0x62,** turn bit 16 on and off for 1, bit 17
  for 2 and both for 3: the data cache and the instruction cache. Neither says
  anything: `$v0` comes back as it went.
- **Call 0x65, with 0x69 its form, has no name and answers 0x1000** whatever it's given
  and whatever Config holds, and changed nothing that was looked at.
- **KSeg0, 0x60, is left out of Tabula on purpose.** After it Config read 0, whatever it
  was given: every bit off, the caches with the rest. That's what was watched, and it
  isn't believed enough to build: a console would have to say, and a call that may turn
  the caches off for good isn't one to ask a console lightly.

Tabula's kernel does the same as the first three. CpuConfig given 6 or more changes
nothing and stops nothing.

## Four with little to them: 0x09, 0x0C, 0x3B and 0x75

*Measured in part, 2026-12-31,* on an SCPH-70011 under ps2mcp 2.0.0: `probes/misc.c`, 17
answers, which `make test` holds Tabula's kernel to (`scripts/probe misc --tabula`). The
print, the two with no names and Interrupt2Iop's two refusals were asked there, eight
answers, all as BIOS 2.00 gave them in the emulator. The nine of the flags it sets stay
the emulator's: under ps2mcp flag 14 is the loader's.

- **The kernel's own print, 0x75, prints nothing** on this BIOS, given a line of text and
  a number for it, and says nothing: `$v0` comes back as it went.
- **Calls 0x09 and 0x3B have no names.** The first answers -1 and the second 0, with
  nothing or with four addresses, and neither wrote to them.
- **Interrupt2Iop, 0x0C, sets one of the link's sixteen flags for the IOP,** in the
  register at 0x1000F220, and leaves the link's control register at 0x1000F240 reading
  0x40100. It returns the flag's number, and -1 for 16 and for -1. A flag set twice is
  set. The EE can't clear one again.
- **ResumeIntrDispatch, 0x05, is left out as a thread's call, on purpose:** made by a
  thread, it stopped Sony's kernel. It's the kernel's own way back from a handler, made
  as -5 by code of the kernel's own: the census counted 1.76 million of those in its ten
  games and none by a program ([census.md](../census.md)). Tabula's kernel has that way
  back at the same number, taken from inside a handler before the list is looked at
  ([interrupts.md](interrupts.md)).

Tabula's kernel does the same as the first three.

## What Tabula does

The same, in `ee/syscall.c`, `ee/display.c` and `ee/sema.c`. Where Sony's answer is
whatever a register held, Tabula's is its own: a register the processor hasn't got reads
as the processor gives it, a number past 31 answers -1 and stops nothing, and SetGsHParam
returns 0.

## Open

- A console's answers: all of this is watched.
- What the four numbers of GetGsHParam are, and whether anything sets them: a console's
  settings for the picture's place may.
- Whether PSMode and MachineType answer otherwise on another console, or when a
  PlayStation disc is in.
- GetGsDxDyOffset past 0x7F.
- What the IOP does when Interrupt2Iop sets a flag: nothing was looked for.
- What KSeg0 does on a console, what call 0x65 is, and whether a cache turned on again
  on a console has to be emptied first: Tabula's doesn't empty it.
