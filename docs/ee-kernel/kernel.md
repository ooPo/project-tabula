# Tabula's EE kernel, as built

How the kernel in `ee/` is put together, and what in it was chosen without a console having
been asked. What each family of calls does is on that family's page, from a console's
answers; this page is the rest.

**State, 2026-12-07:** the seven probes with a record (semaphores, threads twice, interrupt
handlers, DMA handlers, SetSyscall, what a started program finds) get from Tabula's kernel
every answer the SCPH-30001's kernel gave, but the numbers that depend on what ran before
the probe. `make test` runs them. It's the emulator's form of the image only, and it runs
one program, the one packed into the image.

## How it runs a program

1. The reset (`rom/`) copies the kernel from the ROM to 0x80001000 and starts it.
2. The kernel maps memory for user mode, puts a jump to itself at each of the processor's
   vectors, and fills its table of system calls.
3. It finds `PROGRAM` in the ROM's directory, an ELF file, loads its parts where they say,
   and starts it as thread 1, in user mode. Thread 0 is the kernel's own, which runs when
   nothing else can.

There's no ExecPS2 or LoadExecPS2 yet, no IOP, and so no files: a probe built for it prints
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
- **Status in a thread:** 0x70030C11 once running: the three coprocessors, EDI and EIE, the
  interrupt controller's and the DMA controller's lines, user mode, interrupts on. The
  probes saw its low bits and EIE; the rest is what the calls need.
- **Where a thread's stack pointer starts:** 16 bytes under its stack's top, and the same
  for what InitMainThread returns.
- **Where a thread's function returns to:** a system call that ends the thread as ExitThread
  does.
- **Thread and handler numbers** are given round from the last one given. A console's
  answers fit that and a line of free numbers both.
- **Calls a console wasn't asked about** that the probes needed a refusal or an answer
  from: DeleteThread on a thread that isn't dormant is refused, a thread suspending itself
  is refused, WakeupThread on a dormant thread is refused, a handler added with another
  handler's number goes before that one.
- **The DMA controller is switched on** at the start and nothing else of it is touched.

## Not there yet

ExecPS2 and LoadExecPS2, the SIF calls, SetGsCrt and the rest of the display's calls, the
alarms, RotateThreadReadyQueue and ReleaseWaitThread, the TLB's calls, and everything a
console needs that an emulator doesn't: the caches, the memory controller, and the IOP.
