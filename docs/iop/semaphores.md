# Semaphores and alarms

Semaphores and alarms for a module's threads.

**State, 2026-12-13:** the core has thsemap's six calls and thbase's alarms, as Sony's were
watched to behave. `scripts/module-test sema`, part of `make whole`, gets Sony's 26 lines
from Tabula's image.

**Held by:** `make whole` (`scripts/module-test sema`).

**Watched, not measured:** `tests/modules/sema/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's public ones (`thsemap.h`,
`thbase.h`).

## Semaphores: what was watched

- **CreateSema** answers a number above 0. Attributes that aren't known are refused. **A
  count above its most is taken:** made with 5 of 3, it answered a number.
- **PollSema** takes one and answers 0, and -419 when there's none. **WaitSema** with some
  answers 0.
- **SignalSema** answers 0, and -420 at its most.
- **Two waiters,** the one of lower priority first: each signal let one on, **in the order
  they asked.**
- **iSignalSema** from an alarm answers 0 and the waiter goes on.
- **A number that isn't a semaphore's** answers -408. **Deleted under a waiter,** the
  waiter goes on with -425.

## Alarms: what was watched

- **USec2SysClock** of 2000 is 73,728: the clock counts 36,864,000 a second.
- **SetAlarm** answers 0, and **-104 for the same function and word again** while the
  first waits. The function is called once, with the word, between 1.9 and 3 thousandths
  of a second after for one set at 2.
- **What the function answers is the time to its next call,** and 0 ends it: answering its
  own time it rang 4 to 6 times in 11 thousandths.
- **CancelAlarm** answers 0 for one that's waiting, and -105 for one that rang and ended,
  or with another word.

## What Tabula does

`iop/thread.c`. A waiting thread keeps when it asked, and a signal goes to the one that
asked first. Alarms are kept with their times; the core's timer, which counts the IOP's
clock all the way round, raises its line (16) at a target kept at the soonest alarm's
time, and the handler calls every alarm whose time has come.

**Not as Sony's, or not known:** which timer Sony's uses for alarms wasn't watched, so a
module that takes line 16 for itself would find it taken here. Whether Sony's tells two
alarms apart by the function alone or by the word too was watched only as far as the
cancel with another word. The semaphore's option and the waiters' order by priority
(attribute 1) aren't done: waiters go in the order they asked either way.
