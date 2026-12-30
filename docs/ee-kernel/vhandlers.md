# A program's own exception handlers

SetVTLBRefillHandler (0x0D) and SetVCommonHandler (0x0E) give the kernel a function of the
program's to send one cause of exception to, in place of the kernel's own.

**State, 2026-12-12:** built, from a measurement of Project Emotion's and what was watched.

**Held by:** nothing in this tree. Project Emotion's cause probe, run on Tabula's image by
hand, gives the console's 44 answers.

**Nothing here was measured by a probe of Tabula's.** Two things stand for it:

- *Measured, by Project Emotion:* its `cause_probe` sets a handler for every cause but
  interrupts and system calls, raises each, and prints the Cause and Status the handler
  found. The console's 44 answers are kept there (`ee-cause`), and Tabula's image gives all
  44 (`PS2EMU_BIOS=<image> scripts/fpu-probe --set cause --offline` in Project Emotion).
- *Watched,* in the emulator under the console's own BIOS 1.10 and under 1.60, by
  `experiments/2026-12-12/vhandler/watch.c`, which sets handlers and raises nothing: what
  the two calls return. Both kernels gave the same.

## What was found

- **A handler is entered as the processor left things:** in kernel mode with the exception
  level set, Cause, Status and EPC the exception's, and every register the program's but
  `$k0`. It returns with `eret` itself. (Project Emotion's probe depends on exactly this.)
- *Watched:* **each call returns the function given,** not the one that was there.
- *Watched:* SetVTLBRefillHandler takes causes 1 to 3 and returns 0 for any other: 4, 10,
  13 to 16, 31, 32 and -1 were tried. SetVCommonHandler takes 4, 10 and 13 and returns 0 for
  1 to 3, 14 to 16, 31, 32 and -1.

## What Tabula does

One table of 32 handlers, each the kernel's own to begin with, and every exception goes
first through a few instructions that use `$k0` and `$k1` to jump to its cause's
(`ee/exception.S`). The refill call sets causes 1 to 3, and the common call 4 to 13 but 8.

## Open

- Causes 5 to 7, 9, 11 and 12 on the common call are taken to be as 4, 10 and 13: the
  watch didn't try them, and Project Emotion's probe has them working.
- Whether Sony's kernel lets a program set the handler for interrupts (0) or system calls
  (8) with these calls: not tried, and Tabula refuses.
- `$k1`: Tabula's way in uses it, and whether Sony's leaves it alone isn't known.
- Whether a TLB exception that comes by the common vector, an entry that's there and not
  valid, goes to the refill call's handler under Sony's kernel. Under Tabula's it does.
- What ExecPS2 does with handlers a program set. Tabula leaves them.
- SetVInterruptHandler (0x0F) is on [the interrupts' page](interrupts.md): watched and built, 2026-12-30.
