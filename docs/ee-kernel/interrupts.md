# The EE kernel's interrupt handlers

What Sony's kernel does with the handlers a program adds for an interrupt, asked with the
start of the vertical blank.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe intc --tabula`, `scripts/probe handlergp --tabula`,
`scripts/probe sbus --tabula`), against the console's answers in `tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/intc.c`, whose
23 answers are the record in `tests/results/intc.txt`. Project Emotion's emulator running
BIOS 1.60 gives the same 21, and the other two are the loader's: whether the interrupt was
already enabled, and how many handlers were there before. `scripts/probe intc` runs it again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers.

The calls, by number: AddIntcHandler 0x10 (the interrupt, the function, where it goes),
RemoveIntcHandler 0x11 (the interrupt, the handler's number), EnableIntc 0x14, DisableIntc
0x15. The names are PS2SDK's.

## What was found

**What the calls return.**

- AddIntcHandler returns a number for the handler. Two added in a row are one apart, and
  one added after a remove gets a new number, not the removed one's.
- **EnableIntc and DisableIntc return 1 when they changed something and 0 when they
  didn't:** enabling what's enabled is 0, disabling what's disabled is 0.
- **RemoveIntcHandler returns how many handlers the interrupt has left.** Removing a
  handler twice, or one never added, returns -1.

**How a handler is called.**

- With the interrupt's number in `$a0`: 2 for the start of the vertical blank.
- On a stack of the kernel's, not the interrupted thread's.
- Of Status's low bits and EIE (0x1001F) it sees 0x10010: the user-mode bits as the
  interrupted program had them, EXL clear, IE clear, EIE set.

**The order of handlers.** One added with 0 for where it goes is called before those there
already; one added with -1 is called after them.

**A handler that returns -1 stops the ones after it** for that interrupt: the later handler
missed exactly the one call. Returning 0 lets them run.

**Disabled, no handler is called;** enabled again, they are.

**A thread woken from a handler runs when the handler is done.** A thread waiting on a
semaphore that a handler's iSignalSema signalled on its third call found three calls made
when it woke, not four.

## The DMA channels' handlers

*Measured, 2026-12-07,* the same way, by `probes/dmac.c` with channel 9, which copies from
memory to the scratchpad: 27 answers in `tests/results/dmac.txt`, and the emulator gives all
27. The calls: AddDmacHandler 0x12, RemoveDmacHandler 0x13, EnableDmac 0x16, DisableDmac
0x17.

**They answer as the interrupts' calls do** in everything asked of both: what add, remove,
enable and disable return, the order of handlers added with 0 and with -1, a return of -1
stopping the handlers after it, and the Status bits a handler sees. What's the channels'
own:

- A handler is called once for a transfer's end, with the channel's number in `$a0`.
- **The kernel clears the channel's bit in D_STAT before the handler runs:** the handler
  read it as 0, and it was 0 afterwards.
- **A transfer that ends while its channel is disabled isn't lost.** The copy is made, no
  handler is called, and the channel's bit stays set in D_STAT. When the channel is
  enabled, the handler is called then, once, and the bit is cleared.

## What `$gp` a handler runs with

**Measured, 2026-12-14,** on the SCPH-30001 under ps2mcp 1.2.2, by `probes/handlergp.c`:
`tests/results/handlergp.txt`. The emulator under the console's own BIOS 1.10 had given
the same four answers first.

**A handler runs with the `$gp` the program had when it added it.** Added while `$gp` held
a marker, the handler found that marker each time: while the program ran with its own
`$gp`, while it ran with a second marker there, and while it waited on a semaphore with no
thread of its own running. So the kernel keeps `$gp` with the handler. Tabula's does
(`ee/interrupt.c`), for a DMA channel's handlers too, which weren't asked. Before, a
handler found whatever the interrupted thread had: the census's first game, whose handler
reads its data through `$gp`, took an address error the first time its interrupt came
while it waited.

## What comes back across an interrupt

*Measured,* 2026-12-31, on an SCPH-70011 under ps2mcp 2.0.0, by `probes/intrregs.c`
(`tests/results/intrregs.txt`, 64 answers, each as BIOS 2.00 had given it in the emulator
the day before): with a handler that changes everything a
compiler's function may, the interrupted program gets back every general register in
both halves, HI, LO, their second halves and the shift amount, and none of the FPU's 32
registers. A handler that also changed $s0 to $s7 and `fp` stopped Sony's kernel, so the
probe leaves that out. Tabula gives the same 64 answers. Given the handler that changes
$s0 to $s7 and `fp`, it stops too, saying so: it keeps them once an interrupt for the
thread's sake, and its own C between handlers counts on each handler giving them back. How long an interrupt takes is in
[speed.md](speed.md#what-was-watched).

## What Tabula does

All of the above, in `ee/interrupt.c`: `scripts/probe intc` and `scripts/probe dmac --tabula` asks Tabula's kernel the
same questions, and it gives the console's answers but for the numbers that depend on what
ran before. [kernel.md](kernel.md) has how the kernel is built and what in it was chosen
without a console's answer.

## The forms made with interrupts off

*Measured, 2026-12-31,* on an SCPH-70011 under ps2mcp 2.0.0: `probes/iforms.c`,
48 answers in `tests/results/iforms.txt`, each as BIOS 2.00 had given it in the emulator, held by `make test`. A program's library makes
these from a handler, by the negative of the call's number: iEnableIntc -0x1A,
iDisableIntc -0x1B, iEnableDmac -0x1C, iDisableDmac -0x1D.

- **They answer as the plain calls do,** made by a thread or from a handler for the
  vertical blank: 1 when they changed something and 0 when they didn't.
- **What a handler turned off and on is on afterwards:** enabling it again answered 0.
- iReferThreadStatus, iWakeupThread and iCancelWakeupThread are on [threads.md](threads.md).

**An interrupt that comes with no handler stops Sony's kernel.** The probe first enabled
the vertical blank's end with none added, and BIOS 2.00 printed `# INTC(3) Handler does
not exist.` and went no further ([../discoveries.md](../discoveries.md)). What Tabula
does then wasn't asked.

## Eight calls more: one handler on and off, the processor's timer, and its lines

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator, never measured: `probes/timer.c`,
29 answers, which `make test` holds Tabula's kernel to (`scripts/probe timer --tabula`).
It isn't for a console: it ends with the kernel's interrupts gone.

- **EnableIntcHandler, 0x5C, DisableIntcHandler, 0x5D, EnableDmacHandler, 0x5E, and
  DisableDmacHandler, 0x5F, turn one handler on or off,** by the number AddIntcHandler or
  AddDmacHandler returned for it. A handler that's off isn't called and the others of
  its interrupt are. The interrupt's own mask isn't touched.
- **The numbers are one set for both kinds, and either pair of calls works on either:**
  DisableDmacHandler given an interrupt's handler turned that off, and DisableIntcHandler
  a channel's.
- Each returns the number it was given, whatever it was: 1000 came back as 1000.
- A handler removed while off and added again is on.
- **SetCPUTimer, 0x6D, puts a time in the processor's Compare register,** and 0 leaves it
  as it was. **The interrupt that would come of it is never allowed:** Status has its bit
  off before and after, and the function given to SetCPUTimerHandler, 0x6C, wasn't called
  when the time passed.
- **SetPgifHandler, 0x72,** changed nothing that was looked at.
- **SetVInterruptHandler, 0x0F, gives the kernel a function for one of the processor's
  eight interrupt lines, in place of its own.** Line 2 is every interrupt's and line 3
  the DMA channels': with a function there, the handlers a program added are called no
  more, and the function is, entered as [an exception handler of the program's
  is](vhandlers.md), to return with `eret`. Functions for lines 0 and 7 were never
  called and changed nothing.
- **Nothing brings the kernel's own back.** Given 0 for line 2, the machine stopped at
  the next interrupt (`experiments/2026-12-30/vinterrupt`).
- What SetCPUTimer, SetCPUTimerHandler, SetPgifHandler and SetVInterruptHandler return is
  whatever a register held, and isn't in the record.

Tabula's kernel does the same (`ee/interrupt.c`, `ee/exception.S`). A handler has a mark
for off. SetCPUTimer writes Compare. The two that take a function for the timer and for
PGIF keep it nowhere, since nothing would call it. And interrupts go by a table of the
lines only once a program has set one, so their way in is no longer before that.

## Open

- The eight calls above on a console: watched only. Whether a console's kernel ever
  allows the timer's interrupt, and what SetPgifHandler's function is called for.
- SetVInterruptHandler's function given 0: Sony's stops and Tabula's goes back to its own.

- An interrupt enabled with no handler, on Tabula.
- A handler's other return values, and what the kernel does to the interrupt's cause bit
  around the handlers.
- AddIntcHandler2's fourth argument.
- Handlers for the other interrupts, the timers first.
- Whether an interrupt that comes while it's disabled is kept as a DMA channel's end is.
- What's between a handler's return and the woken thread: whether a thread of higher
  priority made ready this way runs before the interrupted one goes on.

## Handlers for the link's own causes: calls 10 and 11

**Measured, 2026-12-14,** on the SCPH-30001 under ps2mcp 1.2.2, by `probes/sbus.c`:
`tests/results/sbus.txt`, ten answers. The emulator under the console's own BIOS 1.10 had
given the same ten first. PS2SDK's public header names the two AddSbusIntcHandler and
RemoveSbusIntcHandler. One census game, Gran Turismo 4, removes cause 0's sixteen times and
adds none, which is why they're here. A handler added stays across ExecPS2, watched under
BIOS 2.00 in the emulator ([exec.md](exec.md)).

- **Removing answers the cause,** whether it had a handler or not: 0, 1 and 2 for causes 0,
  1 and 2 with none added, and the same a second time.
- **Adding answers the cause,** and -1 for a cause that has a handler. After removing it
  can be added again.

Tabula keeps the handler and never calls it: nothing in it raises a cause. Causes past 31
weren't asked; here adding one answers -1.
