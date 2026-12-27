# The IOP's start with an image's own SYSMEM and LOADCORE

How the IOP starts when a game's image brings its own first two modules, and Tabula's
starter for it.

**State, 2026-12-13: watched, and the starter built.** Nine of the census's ten games restart
the IOP with an image that has its own SYSMEM and LOADCORE, the two modules the IOP's start
runs before there's a loader, a thread or a library. This is what Sony's start hands a
module in either place. Tabula's starter (`iop/starter/starter.c`) now does the same, and the watching module finds
on Tabula what it found under Sony's, but for a shorter list: see the end. What's built
from this is [milestone-4.md](../history/milestone-4.md)'s.

**Held by:** `scripts/core-watch`, by hand, for what Sony's hands over; the starter itself
by the games that use it (`scripts/game-test`).

**Watched, not measured:** `scripts/core-watch`, in Project Emotion's emulator, under BIOS
1.10 and 1.60, which gave the same lines but for addresses, and under 2.00 since 2026-12-26
(`tests/corestart/watched-SCPH-70011.txt`), whose addresses are again its own. The module, the images and the
disc are nobody's (`tests/corestart`): the module imports nothing, keeps every register it's
started with, and says what they are and what they point at. The records,
`tests/corestart/watched-*.txt`, hold addresses, small numbers and the marks of tables and
files, and no other word of memory: memory holds Sony's code by then. **Nothing here is from
the ROM's code,** and the module is never for a console.

## What was watched

**The image's SYSMEM and LOADCORE are taken as any other piece is,** by name and at a
version no lower ([restart.md](restart.md)).

**SYSMEM's place is started first, with the size of memory.** Its first argument was
0x00200000. It was loaded at the bottom of memory: its header at 0x800, which is the
`@800` the ROM's boot list begins with, and its code from 0x830. The second argument was
0x800, a record of the module: its name's address, its version, where it starts, its `$gp`,
where its code begins, and the sizes of its code, data and cleared data.

**What SYSMEM's place answers is where the next module goes.** Answering 0x12340 had
LOADCORE's place loaded with its header at 0x12340. Answering 0 had it loaded at 0, over the
processor's vectors. Answering 1 had nothing more started. Sony's own SYSMEM answered so
that LOADCORE's header was at 0x1600, the next 256 bytes after its own end.

**LOADCORE's place is started with the address of a record of eight words:**

| Word | Held | Taken to be |
|---|---|---|
| 0 | 2 | memory's megabytes: not varied |
| 1 | 3 | the kind of start: a module finds 3 in the boot mode's word during such a restart ([restart.md](restart.md)) |
| 2 | 0 | not known |
| 3 | 0x830 | where SYSMEM's place has its code. Sony's SYSMEM has its library's table there, first thing: `sysmem`, version 1.1. It was 0x830 whatever SYSMEM's place answered |
| 4 | an address in the starter's own memory | where the image's files were copied to: the first file lay 0x20 and the image's own directory after it |
| 5 | a size | the image's size and 0x120 more. Made bigger in its data, the module moved this by twice as much, being in the image twice; made bigger only in what's cleared for it, hardly at all |
| 6 | 29 | how many addresses the list has |
| 7 | the list's address | |

**The list is the boot list, as addresses of files:** 29 addresses and then a zero, in the
order of the ROM's list of names, SYSMEM's first and LOADCORE's second. Each is where a
module's file begins: in the ROM for one of the ROM's, in memory for one the image gave,
which the starter has copied in whole. With an image of one module, one address was
memory's. So **the modules after LOADCORE aren't started by the starter:** it hands the
list on, and whoever is in LOADCORE's place loads, links and starts the other 27.

**The starter runs in the middle of memory,** from about 0x100000, with the record, the
list and the image's files just above it and its stack at the top of memory. The modules
are loaded from the bottom. Both places were started with the processor's status at 0x401,
interrupts not masked off in the interrupt controller (its mask held 0x30805), and no
thread: the starter's own stack.

**The link at that moment:** the EE's flag word had 0x10000 set and the IOP's none.

## What only a thread manager asks of the interrupt manager

Watched the same way: a module of ours in THREADMAN's place (`tests/corestart/threads.c`,
`scripts/core-watch --case THREADMAN`), where a game's own is started, with the libraries
before it there and no thread manager. It has a timer ring and waits with a mark in each
register, so that what an interrupt keeps can be read. The same under 1.10 and 1.60.

- **It's started with interrupts off:** the processor's status read 0, and CpuEnableIntr
  put them on.
- **CpuInvokeInKmode** (a function, then its arguments) called the function at once with
  those arguments and answered what it answered. The status read 0 inside.
  With interrupts on it read 0x404 inside, as after an exception, yet the function ran on
  its caller's own stack, a few words down, and not in an interrupt. **Neither of the two
  functions below is asked as it ends,** whatever they'd answer.
- **With neither function given,** an interrupt runs its handler and goes back. The handler
  runs on the interrupts' own stack, with the status at 0x404.
- **SetShouldPreemptCb's function is asked as each interrupt ends,** after the handlers,
  still in the interrupt. Its first argument is the address of what was kept, which is on
  the stack of what was interrupted. Answering 0, the interrupted code goes on.
- **Answering other than 0, SetNewCtxCb's function is asked next,** with that address.
  **What it answers is the address of what to resume:** answering a copy with one register's
  word and the place changed, the wait resumed at the other place with the other value.
- **What's kept is 38 words:** a word that says which registers are in it, then registers
  1 to 31 in their order at words 1 to 31, two more at 32 and 33 taken to be the
  multiplier's, the status as the interrupt found it at 34 (0x404), and the place to go
  back to at 35. The first word read 0xFFFFFFFE when the second function was asked, a bit
  for each of the 31. The second function's second argument read 0xFF00FFFE, the same
  without registers 16 to 23, the ones a called function keeps: taken to be what's kept
  when no switch is asked, not looked at further.
- **Word 36 is the interrupts' switch,** and it's put back as what's kept is gone on with.
  What an interrupt kept has a 1 there. Word 37 of what a system call kept read the
  status; of what an interrupt kept it read something else each time, taken to be nothing.

- **A system call instruction is how a switch is asked for with no interrupt.** What
  register 2 holds says what's asked (`--define NUMBER=n`):

  | Register 2 | What happened |
  |---|---|
  | 0 | nothing: it came back as it was |
  | 4, 0x10 | came back with the status, 0x404 |
  | 8 | came back as it was |
  | 0x20 | **the second function was asked,** with the address of what was kept, and what it answered was resumed |
  | 0x0C, and every other multiple of 4 tried up to 0x30, 0x40, 0x80, 0x100, and 1, 2, 3 | the IOP didn't go on: 0x0C is taken to be the call in kernel mode, which had no function to call here |

  For 0x20 what's kept is 0x98 bytes below the caller's stack, as an interrupt's is, with
  the first word 0xF0FF000C: registers 2 and 3, 16 to 23 and 28 to 31, the ones a called
  function must keep, and its two answers. The place to go back to is the instruction
  after. The first function isn't asked.

  **The caller's first three arguments are kept as words 2, 3 and 36:** the two answer
  registers and the interrupts' switch. So a thread that asks for a switch says there what
  its call answers when it's gone on with, and whether interrupts are on then. Asked with
  interrupts on and a third argument of 0, it came back with them off (CpuSuspendIntr
  answered -102); asked with them suspended and a 1, it came back with them on. The second
  function's second argument read the caller's second.
- **Once the interrupt manager has started no line is let through:** in the next module's
  place the mask read 0, where SYSMEM's place had found 0x30805, with the status at 0 and
  the switch off (`--case EARLY`). Late in the list (`--case LATE`, in SECRMAN's place)
  the mask read 0x1080D, each bit a line some module had let through by then.

**Games' modules call nothing of `excepman` or `ssbusc`** in the census: those two are the
ROM's own modules' business.

## Not known

- What LOADCORE does with words 2, 4 and 5, and with what its place answers. Words 4 and 5
  are taken to be the memory to keep until the list's files are loaded.
- How LOADCORE finds SYSMEM's library: word 3 points at its table in Sony's, and that's all
  that was seen.
- What the starter does when a file isn't a module's.
- Anything on a console.

## What Tabula does

When a restart's image has LOADCORE, at a version no lower than the core's own piece, the
core copies **the starter** to 0x00100000 and jumps to it, and nothing of
the core runs after: the first module is loaded where the core lay. The starter copies the
image to 0x00101D20, makes the list at 0x00101920 and the record at 0x00101900, loads
SYSMEM's file, the image's or else the ROM's own ([pieces.md](pieces.md)), with its record
at 0x800 and starts it with the size of memory, loads
LOADCORE's where that answers, and starts it with the record's address. Both are started
with the status at 0x401 and the interrupt controller's switch off, as watched.

`scripts/core-watch --case BOTH` on Tabula's image gives what Sony's gave, but for:

- **The list has only what there's a file for:** the image's modules, and Tabula's ROM's
  for any of the boot list's names it has a module file under. It has thirteen
  ([pieces.md](pieces.md)), and none for SIFINIT, so a list here is one shorter than
  Sony's.
- The registers the starter's caller left: the interrupt mask, and the second DMA
  controller's word.
- **An image with LOADCORE and no SYSMEM** is started over the ROM's SYSMEM file: two of
  the census's games bring such an image. Under Sony's that's what the boot list does by
  itself, a name at a time. An image with SYSMEM and no LOADCORE is still refused by the
  core, with a line; no game's is like that.

The census's second game's own SYSMEM and LOADCORE start this way, and its LOADCORE runs.
