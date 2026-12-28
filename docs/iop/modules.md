# Loading a module on the IOP

A module is a program for the IOP in a file: a driver, or the IOP's half of a probe. A
program on the EE asks for one to be loaded by name, and the IOP puts it in memory wherever
there's room, makes it right for where it was put, joins it to the libraries it calls, and
runs its start. This is stage 2 of [sif-and-iop.md](../history/sif-and-iop.md), begun with the
smallest of Project Emotion's modules: the one that times the IOP, which calls four
libraries and has no threads.

**State, 2026-12-13:** watched in the emulator, and built: the core loads modules and joins
them to its libraries.

**Held by:** `make whole` (`scripts/module-test calls`).

**Nothing here was measured on a console.** A console's IOP can be asked only through a
module, and loading one there waits for Naomi's say ([design.md](../design.md)). What's here
is *watched:* a module of our own, `tests/modules/calls/module.c`, loaded in Project Emotion's
emulator under the console's own BIOS 1.10 and under 1.60, printing what it's given and what
the calls return. Both gave the same lines; since 2026-12-26 the record is BIOS 2.00's,
99 lines kept in `tests/modules/calls/watched.txt`, with one thing more asked: **a
module's arguments outlast the start of another module that its own start loads.** Sony's
has them at the top of memory, a place for each start. Tabula had one place for all, so a
module that loaded another read the other's arguments after; it lends a block for each
start now (`iop/module.c`). The
formats are the public ones, from PS2SDK's headers and what its tools write.

## The file

An ELF of the IOP's own type, 0xFF80, as PS2SDK's `iopfixup` makes it:

- Its first program header, of type 0x70000080, is **about the module:** where its start is,
  its `gp`, and the sizes of its code, its data and what it wants zeroed, then a version and
  a name.
- Its second is **what loads,** as if at address 0.
- Its sections of relocations say **what to put right** once it's somewhere else. A module
  built by PS2SDK has three kinds: a whole address (2), a jump's 26 bits (4), and an
  address in two halves (5 and 6), where a high half goes with the low half that next
  follows it. It may also have entries of kind 0, which the ELF format has for nothing to
  be done: two of ps2mcp 2.0.0's small modules do, and the core refused them until
  2026-12-27.
- For each library it calls it has **an import table:** 0x41E00000, a zero, the version it
  wants, the library's name in eight bytes, then two instructions for each function, a
  return and one that does nothing but hold the function's number, and two zero words.

## What was watched

- **The module's start is called as a function,** `start(argc, argv)`, with its own `gp`,
  in kernel mode with interrupts on: Status read 0x401.
- **`argv[0]` is the file's name as asked for,** and the arguments follow, one for each text
  in the block the program sent: "one", "two" and "x" in ten bytes made `argc` 4.
- **Loading answers a number for the module and what its start returned.** Sony's numbers
  count the modules loaded since the IOP started, 25 and 26 for the first two a program
  brings on these BIOS versions.
- **A start that returns 1 isn't kept:** the second load of the same file went to the same
  address as the first.
- **A file that isn't there answers -203, and one that isn't a module -201.**
- **On the wire,** the program binds to server 0x80000006 and makes call 0 with 512 bytes:
  the arguments' size, a word that was 0, the name in 252 bytes and the arguments in 252.
  The answer is 8 bytes, the number and the start's return.
- `printf` returns how many characters it made. `sprintf` does too, and formats as C's does
  for `%d %u %x %X %s %c`, a width, `-` and `0`.
- **CpuSuspendIntr returns 0 and gives 1 as the state when interrupts were on,** and -102
  with a state of 0 when they were off already. CpuResumeIntr returns 0. Neither changes
  Status: what they turn is the IOP's register that lets interrupts through at all,
  0x1F801078, which a read stops and tells.
- **AllocHardTimer gives a timer by what it's to count, its width and its prescale,** and
  -150 when none is left. A timer's number is 0x2FE00000 and its registers' address over 4.
  Asked in this order: the IOP's clock at 32 bits gave the timer at 0x1F801490, then
  0x1F801480, then -150; the IOP's clock at 16 bits gave 0x1F801120, then 0x1F801100; a
  line of the picture at 16 bits gave 0x1F801110, and then -150. The pixel clock at 16
  bits, asked after those, got -150. So did a source of 0 and a width of 8. The timer at
  0x1F8014A0 was never given.
- Timers lent to a module that wasn't kept **stayed lent:** the second load got -150 for
  every one.
- GetTimerCounter of a number that isn't a timer's returns 0.

## What Tabula does

`iop/module.c` loads and `iop/exports.S` and `iop/library.c` are the libraries.

- **Loading:** the file is read whole through the core's own `ioman` imports, so that
  `host:` is Project Emotion's and `rom0:` the image's. Memory for what loads is lent from
  the core's heap, by the larger of what the second program header says and what the first
  says of the module's parts. The relocations are applied, the import tables found by
  their first word and each return made a jump to the library's function, and the start
  called. The module's memory is taken back if the start's return has either of its low
  two bits set.
- **The libraries are export tables of Sony's form,** 0x41C00000, a word for the loader,
  the version, the name, and the functions by number: `stdio`, `sysclib`, `intrman`,
  `timrman`, `ioman`, `thbase`, `sifcmd`, `sio2man` and `cdvdman`. The names, versions and numbers are PS2SDK's public ones. What's
  written is what the modules so far call: `printf`; `sprintf`, `memcmp`, `memcpy` and
  `memset`; CpuSuspendIntr and CpuResumeIntr; AllocHardTimer, SetTimerMode and
  GetTimerCounter; and `ioman`'s open, close, read, write and lseek. A function that
  isn't written is named when a module that wants it is loaded, and stops the core if
  it's called.
- **The timers are lent in the order watched:** each has what it can count, its width and
  the most it divides by, and the first free one that fits is given. The last 32-bit timer
  isn't lent.

**Its own way:** modules are numbered from 1, and a module is at a kseg0 address,
0x80020000 and up, where Sony's are at 0x00040000 and up as kuseg has them. The start runs
on a thread made for it, at priority 8 with 2,048 bytes of stack as Sony's was watched to
have ([threads.md](threads.md)), and the core waits for that thread to end before it
answers. A module that wants a library the core hasn't isn't
loaded, and the answer is -200.

## LOADCORE's list of libraries: what was watched

`tests/modules/lists/module.c`, under BIOS 2.00, 26 lines (`scripts/module-test lists`).
The list's layout is PS2SDK's public one (`loadcore.h`): a library's table of exports
begins with a word that joins it to the one registered before it, and a word that heads
the tables of the modules that call it.

- **The list has the core's libraries,** `loadcore`, `stdio` and `sysclib` among them,
  the last registered first: `loadcore` is at its end.
- **A library's callers are listed:** `stdio`'s has this module's own table for it,
  whose first word is as the module was built.
- **RegisterLibraryEntries returns 0** and the list has the library first, as the
  module's table itself: its first word now joins it to the one before, it has no
  callers, and its flags are 0. Registered again it's -1.
- **QueryLibraryEntryTable finds it** and answers its functions.
- **ReleaseLibraryEntries returns 0,** the list has it no more, and its first word is as
  built again. Released again it's -1. It can be registered after.

## A module that loads another, and one from memory: what was watched

- **LoadStartModule** (`modload`) answers the new module's number and writes what its
  start returned. The module gets its arguments. One that stays gets the next number.
  A file that isn't there is -203, with the answer left; one that isn't a module -201.
  With nowhere given for the answer it loads all the same.
- **A program can have a module loaded from its own memory,** by the loading service's
  call 6, as PS2SDK's SifExecModuleBuffer asks (`tests/modules/frombuffer`, 15 lines;
  ps2mcp's loader loads its modules so). Sony's refuses the call until PS2SDK's patch
  has been made to its module; Tabula needs none. **The module's first argument, its
  name, is of six letters,** which the core has as `LBbyEE`. A module that leaves still
  takes a number: the next was one after. Memory that isn't a module is -201. The
  answer's second word is then as the call before left it.
- **The drive asked by a command's number** (`cdvdman`'s sceCdApplySCmd), from the same
  test: command 3 answered 1 with four bytes and left the rest, and 0x17 answered 1.

## How it's held

`scripts/module-test calls`, `lists` and `frombuffer`, part of `make whole`: the
watching module on Tabula's image, its lines against the record, but for addresses and the modules' numbers. And Project
Emotion's IOP timing suite, 124 tests that a console answered, gives under Tabula's image
what it gives under Sony's.

## Open

- The rest of `sifcmd` that [sifcmd.md](sifcmd.md) lists, and of `loadcore` and
  `modload`: [census.md](../census.md) has what games' modules call of them.
- What Sony's names a module loaded from memory, past its six letters' first two.
- What a timer's widths and prescales really are on Sony's: only what the watch asked is
  known. Whether a module's timers come back when it goes: on Sony's they didn't.
- The kinds of relocation Sony's own modules have, which PS2SDK's don't.
- The instruction cache after a module is written to memory: nothing is done, as the
  emulator's form takes the caches as fit to use ([design.md](../design.md)).
- `%ld` and the like are taken as `%d`; 64-bit numbers aren't printed.
- A console's own answers, when a module may be loaded there.
