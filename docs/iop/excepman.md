# The exception manager: excepman

A module's handlers for the processor's exceptions: how Sony's enters and orders them, and
Tabula's.

**State, 2026-12-15:** written, in the core (`iop/excepman.c`, and the first steps of the
vector in `iop/start.S`), and as a module file for a game's own LOADCORE to load, from
the same source ([pieces.md](pieces.md)). Sony's 33 lines come from that one too, inside
Sony's BIOS, with Tabula's interrupt manager, with Sony's, and with every piece. `scripts/module-test traps`, part of `make whole`, gets Sony's 33
lines from Tabula's image. No game of the census calls it. PS2SDK's trap module does, which
ps2mcp's module catches a module's fault with ([monitor.md](../history/monitor.md)).

**Held by:** `make whole` (`scripts/module-test traps`). As a module file inside Sony's
BIOS: `make sony`.

**Watched, not measured:** `tests/modules/traps/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10, and the same under 1.60. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's
public ones (`excepman.h`), and so is the handler's record.

## What was watched

A handler is a record of two words and then its code. The manager writes the first word;
the second is the handler's own and was left alone.

- **Where a handler is entered.** At its code, with every register as it was when the
  processor took the exception but two: register 1 and register 26. What they held is kept
  in low memory, with the exception's own three registers:

  | At | What |
  |---|---|
  | `0x400` | register 1 |
  | `0x404` | where it trapped |
  | `0x408` | Status |
  | `0x40C` | the cause |
  | `0x410` | register 26 |

  Register 26 holds the handler's own code's address. The stack is the stack of what was
  running. Interrupts are off, as the processor leaves them.
- **How a handler ends.** One that takes the exception goes back itself. One that doesn't
  jumps to what its record's first word holds, which is the next handler's code, not its
  record.
- **Order.** Each of the sixteen exceptions has its own handlers. A priority is its two
  low bits: 4 is 0, and -1 is 3. A lower number is entered first, and of two with the same
  number the one registered later. RegisterExceptionHandler, which is given no priority,
  uses 2.
- **A handler for any exception** (RegisterDefaultExceptionHandler) comes after every
  exception's own, the one registered last first. Its word holds what the last of an
  exception's own held before it.
- **The system's own** handlers for interrupts and system calls are among the rest at
  priority 2. A module's handler of system calls at 0, 1 or 2 is entered at each one a
  waiting thread makes, and can pass it on; one at 3 is never entered, and wasn't for a
  system call of the module's own either.
- **Refusals.** An exception under 0 or over 15: -50. Releasing a handler that isn't
  there, or with another exception's number: -51. Registering one that's there: -52.

## What the core does

The vector keeps the five words and jumps to the first handler of the exception, as above.
The core's own code is the last of every exception's handlers, and for interrupts and
system calls it sits at priority 2 as Sony's does. It takes register 1 back from `0x400`
and goes on as before: interrupts and its own system calls are served, and anything else
stops the IOP with a line.

The core keeps 32 handlers, and writes every record's word again when one comes or goes.

## Not watched

- What Sony's own last handler does with an exception nothing took.
- A handler of interrupts registered by a module. A look at one that passed each on ran
  for a while and then the IOP stopped answering; why wasn't found, and nothing here needs
  it. The core treats interrupts as it does system calls.
- GetExHandlersTable, call 3, which stays unwritten.
