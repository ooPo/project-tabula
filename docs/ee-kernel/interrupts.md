# The EE kernel's interrupt handlers

What Sony's kernel does with the handlers a program adds for an interrupt, asked with the
start of the vertical blank. Nothing is built for these yet.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/intc.c`, whose
23 answers are the record in `tests/results/intc.txt`. Project Emotion's emulator running
BIOS 1.60 gives the same 21, and the other two are the loader's: whether the interrupt was
already enabled, and how many handlers were there before. `scripts/probe intc` runs it again.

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

## What Tabula does

Nothing yet.

## Open

- A handler's other return values, and what the kernel does to the interrupt's cause bit
  around the handlers.
- AddIntcHandler2's fourth argument, and what `$gp` a handler runs with.
- Handlers for the other interrupts, the timers first, and the DMA channels' handlers
  (AddDmacHandler and its kin), which every program here uses.
- What's between a handler's return and the woken thread: whether a thread of higher
  priority made ready this way runs before the interrupted one goes on.
