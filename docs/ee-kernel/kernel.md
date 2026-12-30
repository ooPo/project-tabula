# Tabula's EE kernel, as built

How the kernel in `ee/` is put together, and what in it was chosen without a console having
been asked. What each family of calls does is on that family's page, from a console's
answers; this page is the rest.

**State, 2026-12-30:** the 25 probes in `make test` get from Tabula's kernel every answer
on record, but the numbers that depend on what ran before the probe. Nineteen of the
records are a console's own kernel's, most of them the SCPH-70011's since 2026-12-26;
four are watched in the emulator (`deci2`, `exec`, `iforms` and `calls`) and two are of choices
of Tabula's own (`alarmsign`, and `promise`: [way-in.md](way-in.md)). The kernel runs from the
reset in an emulator, where it starts the image's `OSDSYS` and then a disc's program
([../osdsys.md](../osdsys.md)), and on a console in place of Sony's
([../console.md](../console.md)).

**Held by:** `make test`.

## How it runs a program

1. The reset (`rom/`) copies the kernel from the ROM to 0x80001000 and starts it.
2. The kernel writes the TLB, puts a jump to itself at each of the processor's vectors, and
   fills its table of system calls.
3. It finds `OSDSYS` in the ROM's directory, the name a console's ROM has for the program
   its kernel starts, an ELF file, loads its parts where they say,
   and starts it as thread 1, in user mode. Thread 0 is the kernel's own, which runs when
   nothing else can.

A reboot starts the whole machine again from its ROM ([reboot.md](reboot.md)), a call of
Tabula's own. ExecPS2 starts another program that's already in memory ([exec.md](exec.md)), and
LoadExecPS2 one from a file, through the image's `EELOAD` and the IOP
([loadexec.md](loadexec.md)). `make test`'s probes are built to print by the EE's serial
port (`build/probes/serial`), and leave out PS2SDK's file and clock set-up, so that they ask
the kernel alone; `make whole` runs them as they're built for a console.

## The way in and out

Every exception comes to one place (`ee/exception.S`). A thread's registers are kept in
the thread, 128 bits each with HI, LO, the shift amount and the FPU's: so changing which
thread runs is changing which thread's registers are given back. That's the long way,
which an interrupt takes and any call whose row says so ([way-in.md](way-in.md)). It was the only way until a remote
call was timed, 2026-12-12; most system calls now take one of two shorter ways that keep
less, and [speed.md](speed.md) has those, why each is right, and the times beside
Sony's.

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

- **An interrupt's way in and out is the long one still,** and a change of thread takes
  about 6% longer than Sony's: [speed.md](speed.md#open).
- **51 of the calls Sony's 2.00 has aren't written:** [calls.md](calls.md) has every
  number, and the aim.
- **The forms for a handler of four calls on threads:** iSuspendThread, iResumeThread,
  iTerminateThread and iChangeThreadPriority. None of the census's games makes one, and
  no probe has asked Sony's what they answer.
- What a console does with a write to file 2 when no file has that number.

SetGsCrt and the rest of the display's calls,
RotateThreadReadyQueue and ReleaseWaitThread, the TLB's calls, and everything a
console needs that an emulator doesn't: the caches, the memory controller, and the IOP.
