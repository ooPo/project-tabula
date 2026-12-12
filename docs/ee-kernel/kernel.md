# Tabula's EE kernel, as built

How the kernel in `ee/` is put together, and what in it was chosen without a console having
been asked. What each family of calls does is on that family's page, from a console's
answers; this page is the rest.

**State, 2026-12-12:** the sixteen probes in `make test` (semaphores, threads three times, interrupt
handlers, DMA handlers, SetSyscall, what a started program finds, ExecPS2, the TLB, alarms,
the display's four, and [the SIF calls](sif.md) as far as they go with nothing sent) get from Tabula's kernel
every answer the SCPH-30001's kernel gave, but the numbers that depend on what ran before
the probe. `make test` runs them. It's the emulator's form of the image only, and it runs
one program, the one packed into the image.

## How it runs a program

1. The reset (`rom/`) copies the kernel from the ROM to 0x80001000 and starts it.
2. The kernel writes the TLB, puts a jump to itself at each of the processor's vectors, and
   fills its table of system calls.
3. It finds `OSDSYS` in the ROM's directory, the name a console's ROM has for the program
   its kernel starts, an ELF file, loads its parts where they say,
   and starts it as thread 1, in user mode. Thread 0 is the kernel's own, which runs when
   nothing else can.

ExecPS2 starts another program that's already in memory ([exec.md](exec.md)). There's no
LoadExecPS2 yet, no IOP, and so no files: a probe built for it prints
by the EE's serial port (`build/probes/serial`), and leaves out PS2SDK's file and clock
set-up, which would wait for ever on an IOP that never answers.

## The way in and out

Every exception comes to one place (`ee/exception.S`). All of a thread's registers are kept
in the thread, 128 bits each with HI, LO, the shift amount and the FPU's, every time: so
changing which thread runs is changing which thread's registers are given back, and there's
no second, shorter path to keep right. It costs time on every system call, which hasn't
been measured and will be when something is slow.

An exception that comes while the kernel is answering another keeps its registers on the
stack instead. That happens two ways, both a console showed: a function a program gave with
SetSyscall makes a system call of its own, or an interrupt handler does.

A system call's number picks a function from a table of 512. For a positive number the
function runs in kernel mode with EXL clear and interrupts off; for the negative form
Status is left as the exception made it. Both are what a console's kernel showed
([setsyscall.md](setsyscall.md)).

An interrupt handler is called in user mode with interrupts off, on the kernel's stack by
its user address, and returns into the kernel through system call -5, which is where the
census found Sony's kernel returning from its own ([census.md](../census.md)). The thread
to run is chosen again when the handlers are done.

A call the kernel hasn't got, and an exception it has no answer to, are said on the serial
port with the address, and the kernel stops.

## What a program's addresses reach

The TLB is the console's own, entry for entry: `probes/tlb.c` read all 48 from the
SCPH-30001's kernel (`tests/results/tlb.txt`), and Tabula's kernel writes the same
(`ee/main.c` has the map). A program has memory from 0x00080000 to 32 MB, the same again
uncached at 0x20080000 and write-combined from 0x30100000, the registers, the ROMs and the
scratchpad. **Nothing is mapped under 0x00080000,** where the kernel is.

BIOS 1.60 in the emulator has the same map but for the GS's entry, which 1.10 has as two
4 KB pages and 1.60 as two of 64 KB.

`scripts/probe tlb --tabula` gets every answer but the one that's the loader's. It first
differed in two more, which were the emulator's: it read a scratchpad entry back as
uncached, as the EE's manual says, where the console reads it back as cached.
`probes/tlbwrite.c` asked the console what an entry keeps of its cache field (48 answers,
`tests/results/tlbwrite.txt`), and Project Emotion's emulator now does the same. That probe
asks the processor and not the kernel, so it isn't in `make test`.

## Where the kernel keeps clear

**A program's library copies code of its own into the kernel's memory,** and the kernel
has to leave room. PS2SDK's start-up code, with nothing asked of it, copies to 0x80075000
(functions for the TLB) and, when the kernel shows no alarms, to 0x80076000 and to
0x00082000; for the first two models' kernels it copies to 0x80074000. It reaches the
copies with SetSyscall and with two calls it gives the kernel itself, 0x5A and 0x5B. This
came to light when the kernel was moved over 0x00082000 and stopped.

So Tabula's kernel lies from 0x80001000 and ends well short of 0x80074000. What user mode
has to reach of it is in a small place of its own from 0x00084000: the two pieces of code a
handler and a thread's function return to, and under 0x00090000 the stack handlers run on.

**The alarms' patch is one Tabula turns away.** It's written for the insides of Sony's
kernel, and PS2SDK leaves it out when timer 3's compare interrupt is on, which is how a
kernel says it has alarms of its own. Tabula sets that bit and has them
([alarms.md](alarms.md)).

## Chosen, not asked

Each of these is something a console wasn't asked, where the kernel had to do something:

- **Handler numbers** are given round from the last one given.
- **A handler added with another handler's number** goes before that one.
- **Which calls let another thread take over:** those that make a thread ready, end one,
  make one wait or change a priority. A console showed that not every call does
  ([threads.md](threads.md)), and not which.

Asked since, and now as a console answered (`probes/thread3.c`): Status in a thread, where
a thread's stack pointer starts and its function returns to, how thread numbers are given
again, and the calls on threads in odd states. Five of the first choices were wrong.
- **The DMA controller is switched on** at the start and nothing else of it is touched.
  On the console under ps2mcp's loader D_CTRL read 1, the same, with D_PCR, D_SQWC, D_RBSR
  and D_RBOR all 0 (read 2026-12-07); that's a loader's leavings, not the kernel's start.

## Not there yet

- **Speed.** The kernel's calls take several times what Sony's do. *Watched,* 2026-12-12,
  in Project Emotion's emulator, the least of 16 tries in the EE's Count
  (`experiments/2026-12-12/calltime`):

  | | Sony's 1.60 | Tabula's |
  |---|---|---|
  | GetThreadId | 78 | 279 |
  | SignalSema and PollSema | 402 | 2,396 |
  | CreateSema and DeleteSema | 435 | 2,521 |
  | SifGetReg | 131 | 294 |
  | FlushCache(0) | 527 | 665 |

  Every call keeps and puts back the whole of the processor's registers, and the
  semaphores' and threads' calls look through their tables. Nothing had asked how long a
  call takes until a remote call was timed: Project Emotion's suite of the link's round
  trips has one take 18,330 cycles on a console, 19,024 under Sony's BIOS in the emulator
  and 56,024 under Tabula's, and the IOP's part of that is about 7,000.

LoadExecPS2, the SIF calls, SetGsCrt and the rest of the display's calls,
RotateThreadReadyQueue and ReleaseWaitThread, the TLB's calls, and everything a
console needs that an emulator doesn't: the caches, the memory controller, and the IOP.
