# Tabula's EE kernel, as built

How the kernel in `ee/` is put together, and what in it was chosen without a console having
been asked. What each family of calls does is on that family's page, from a console's
answers; this page is the rest.

**State, 2026-12-07:** the nine probes with a record (semaphores, threads three times, interrupt
handlers, DMA handlers, SetSyscall, what a started program finds) get from Tabula's kernel
every answer Sony's kernel gave (the SCPH-30001's, and for ExecPS2 BIOS 1.60's in the
emulator), but the numbers that depend on what ran before
the probe. `make test` runs them. It's the emulator's form of the image only, and it runs
one program, the one packed into the image.

## How it runs a program

1. The reset (`rom/`) copies the kernel from the ROM to 0x80001000 and starts it.
2. The kernel maps memory for user mode, puts a jump to itself at each of the processor's
   vectors, and fills its table of system calls.
3. It finds `PROGRAM` in the ROM's directory, an ELF file, loads its parts where they say,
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

## Chosen, not asked

Each of these is something a console wasn't asked, where the kernel had to do something:

- **What user mode can reach.** All 32 MB at its own address, the registers at 0x10000000,
  0x11000000 and 0x12000000 uncached, the scratchpad at 0x70000000. Sony's kernel keeps the
  bottom of memory from programs; this doesn't yet.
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

LoadExecPS2, the SIF calls, SetGsCrt and the rest of the display's calls, the
alarms, RotateThreadReadyQueue and ReleaseWaitThread, the TLB's calls, and everything a
console needs that an emulator doesn't: the caches, the memory controller, and the IOP.
