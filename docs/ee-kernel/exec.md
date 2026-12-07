# ExecPS2: starting another program

What Sony's kernel does when a program asks it to start another in its place, and what
Tabula's does. ExecPS2 is system call 7: where the program starts, its `gp`, the count of
its arguments, and the arguments.

*Measured, 2026-12-07, in an emulator and not yet on a console.* `probes/exec.c` runs itself
a second time through ExecPS2 and says what the second run was given and what was left of
the first. ExecPS2 ends what the IOP's printing stands on, so the probe prints by the EE's
serial port, which a console as sold doesn't show. Its 28 answers in `tests/results/exec.txt`
are from Sony's kernel of BIOS 1.60 run in Project Emotion's emulator, and the record's
first line says so. `scripts/probe exec` runs it again.

## What was found

**The new program's registers are the old one's.** At its first instruction:

- `$a0` to `$a3` are what ExecPS2 was called with: where it starts, the `gp`, the count and
  the arguments' address. The count isn't in `$a0`.
- `$sp` is the caller's, as it was at the call. `$ra` is an address in the old program.
- `$gp` is the one given.
- **Status is 0x70020C11: EIE is clear,** so interrupts are off until the program's
  start-up code turns them on.

**The arguments come through InitMainThread.** The start-up code's `main` got the count, 2,
and arguments that read as the ones given, at other addresses: the kernel keeps a copy and
writes it where InitMainThread's fourth argument says.

**The thread is the same one,** with its priority back at 1 from a first priority of 0 (it
had been 64), and no wakeups kept.

**Everything else of the old program's is gone.** Its other threads, one dormant and one
ready, answer as threads that don't exist. Its semaphore's number no longer answers, and
the next semaphore made gets that number. Its vertical-blank handler is no longer called.

Sony's kernel says what it does on the way, on the serial port: it initializes the GS, the
interrupt controller, the timers, the DMA controller, VU1, VIF1, the GIF, VU0, VIF0, the
IPU, the FPU and the scratchpad, "without memory clear".

**Removing the old handler afterwards, by its old number, never came back** under BIOS
1.60. The probe doesn't do it.

## What Tabula does

All of the above but the hardware's initializing, in `ee/thread.c`: `scripts/probe exec
--tabula` gets the 27 answers that don't depend on what ran before. Of the hardware it puts
back the interrupt and DMA controllers' masks and nothing else yet.

What it writes for InitMainThread is a count, sixteen addresses and 256 bytes of text,
which is what PS2SDK's start-up code reads; that it's what Sony's kernel writes rests on
PS2SDK's start-up code having been written for Sony's.

The 28th answer led to another: with InitMainThread returning 0x2A0 under the stack's top,
the stack pointer at the probe's ExecPS2 is where it was under Sony's kernel, so that's
what Tabula's returns.

## Open

- **A console's answers.** The probe needs a way to say them that a console shows, and
  ExecPS2 ends a loader's threads, so it's run with a hand near the reset button.
- What each of the hardware's initializings leaves, register by register.
- What becomes of functions given with SetSyscall.
- More arguments or longer ones than the kernel keeps, and how many that is.
- LoadExecPS2, which reads the program from a file and so waits for the IOP.
