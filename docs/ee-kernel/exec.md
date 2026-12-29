# ExecPS2: starting another program

What Sony's kernel does when a program asks it to start another in its place, and what
Tabula's does. ExecPS2 is system call 7: where the program starts, its `gp`, the count of
its arguments, and the arguments.

**State, 2026-12-26:** measured on a console and since watched under BIOS 2.00 (below),
and built: Tabula's kernel gives the answers on record.

**Held by:** `make test` (`scripts/probe exec --tabula`, `scripts/probe execkeep --tabula`),
against the answers in `tests/results/`.

**`exec`'s record is watched since 2026-12-26:** BIOS 2.00 in Project Emotion's emulator,
because the probe costs a console's button under Sony's kernel and so can't be asked of
the SCPH-70011. It's the SCPH-30001's 27 answers but for the Status a program starts
with, below. `execkeep`'s is still that console's, and 2.00 in the emulator gives the same.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/exec.c`, which
runs itself a second time through ExecPS2 and says what the second run was given and what
was left of the first: 27 answers in `tests/results/exec.txt`. Project Emotion's emulator
running BIOS 1.60 gives the same 26, and the other is a difference between the two BIOSes.
`scripts/probe exec` runs it again. **Since 2026-12-26 the record is BIOS 2.00's in the
emulator,** for the Status it starts a program with (below): the probe isn't for a console
under Sony's kernel ([../console.md](../console.md)).

**On a console it costs a press of the reset button.** ExecPS2 ends the loader's own threads.
The probe still prints, as the IOP's side is left alone, but afterwards ps2mcp's `reset`
brings back a loader that says it's idle and can't start a program.

## What was found

**The new program's registers are the old one's.** At its first instruction:

- `$a0` to `$a3` are what ExecPS2 was called with: where it starts, the `gp`, the count and
  the arguments' address. The count isn't in `$a0`.
- `$sp` is the caller's, as it was at the call. `$ra` is an address in the old program.
- `$gp` is the one given.
- **Status is 0x70030C11 under BIOS 1.10,** as in any thread. **Under BIOS 1.60 and 2.00
  it's 0x70020C11, EIE clear,** so interrupts are off until the program's start-up code
  turns them on. PS2SDK's start-up code runs under both. Tabula gives 2.00's since
  2026-12-26 (Naomi's decision); until then 1.10's.

**The arguments come through InitMainThread.** The start-up code's `main` got the count, 2,
and arguments that read as the ones given, at other addresses: the kernel keeps a copy and
writes it where InitMainThread's fourth argument says.

**The thread is the same one,** with its priority back at 1 from a first priority of 0 (it
had been 64), and no wakeups kept.

**Everything else of the old program's is gone.** Its other threads, one dormant and one
ready, answer as threads that don't exist. Its semaphore is gone: the number answers only
when the start-up code's own new semaphores have taken it, so the probe knows its own by
what it was made with. Its vertical-blank handler is no longer called.

**But a handler for one of the link's own causes stays.** *Watched, 2026-12-27,* under BIOS
2.00 in the emulator: the first run adds one for cause 2 with call 10
([interrupts.md](interrupts.md)), and in the second run adding one for that cause answers
-1, as it does for a cause that has a handler. It's the record's 28th answer.

Sony's kernel of BIOS 1.60 says what it does on the way, on the serial port in the emulator: it initializes the GS, the
interrupt controller, the timers, the DMA controller, VU1, VIF1, the GIF, VU0, VIF0, the
IPU, the FPU and the scratchpad, "without memory clear".

**Removing the old handler afterwards, by its old number, never came back** under BIOS
1.60. The probe doesn't do it.

LoadExecPS2, which starts a program from a file, is [loadexec.md](loadexec.md)'s. It does
clear memory, and restarts the IOP.

## What Tabula does

All of the above, in `ee/thread.c`, with BIOS 2.00's Status: `scripts/probe exec --tabula`
gets the record's 28 answers. The hardware is set to the start state
([../start-state.md](../start-state.md)), and the handlers for the link's own causes are
left as they are.

What it writes for InitMainThread is a count, sixteen addresses and 256 bytes of text,
which is what PS2SDK's start-up code reads; that it's what Sony's kernel writes rests on
PS2SDK's start-up code having been written for Sony's.

One answer led to another: with InitMainThread returning 0x2A0 under the stack's top, the
stack pointer at the probe's ExecPS2 is where it was under Sony's kernel, on the console and
in the emulator, so that's what Tabula's returns.

**A function given with SetSyscall is kept, and so is a word of the link's.** Measured,
2026-12-14, on the SCPH-30001 under ps2mcp 1.2.2: `probes/execkeep.c` gives a function for
call 125 and a mark to one of the link's numbered words, starts itself again with ExecPS2,
and its second run finds both as they were (`tests/results/execkeep.txt`). The emulator
under BIOS 1.10 had given the same four answers. LoadExecPS2 keeps
them too ([loadexec.md](loadexec.md)). Tabula's kernel does the same; the probe is one of
`make test`'s. Under Sony's kernel on a console it costs the button, as `exec` does
([console.md](../console.md)).

## Open

- What each of the hardware's initializings leaves, register by register.
- More arguments or longer ones than the kernel keeps, and how many that is.
