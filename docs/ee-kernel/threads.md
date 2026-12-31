# The EE kernel's threads

What Sony's kernel does with threads, asked of a console, as far as the calls the probes
themselves make and a few more to see them by.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe thread --tabula`, and the same for `thread2`,
`thread3` and `thread4`), against the console's answers in `tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/thread.c` and
`probes/thread2.c`, whose 59 and 35 answers are the records in `tests/results`. Project
Emotion's emulator running BIOS 1.60 gives the same answers but three of the first probe's,
which are numbers the loader leaves free. `scripts/probe thread` and `scripts/probe thread2`
run them again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers but for the first thread's number, 7 there and 17 on the first console.

The calls, by number: CreateThread 0x20, DeleteThread 0x21, StartThread 0x22,
ExitDeleteThread 0x24, ChangeThreadPriority 0x29, GetThreadId 0x2F, ReferThreadStatus 0x30,
SleepThread 0x32, WakeupThread 0x33, CancelWakeupThread 0x35, and in the second probe
TerminateThread 0x25, SuspendThread 0x37, ResumeThread 0x39. The names are PS2SDK's, and the
probe makes each with `syscall` itself. A smaller priority runs first.

## What was found

**Numbers.**

- There are 256. With this thread and the loader's in place, 252 more were made and the
  253rd was refused with -1.
- **A thread's number isn't the lowest free,** as a semaphore's is: **free numbers wait in
  a line.** A deleted thread's number joins the end and a new thread takes the front. With
  every number used, the fifth thread made and then the third were deleted, and the next
  two made got the fifth's number and then the third's; deleted the other way round, they
  came back the other way round (`probes/thread3.c`). So of 252 made in a row, the last had
  the number one under the first's.
- A program's first thread was number 17 under ps2mcp and is 1 as the emulator starts one.

**What the calls return.**

- CreateThread, StartThread, DeleteThread, SleepThread and WakeupThread return the thread's
  number when they work.
- **ChangeThreadPriority returns the priority the thread had before.**
- **ReferThreadStatus returns the thread's status:** 1 for the thread that asks, 16 for one
  made and not started. Asked of number 0, it answers for the thread that asks.
- **Asked of a thread that's been deleted or has ended, ReferThreadStatus returns 0 and
  writes a status of 0.** Only a number past the last, 1000, got -1.
- CancelWakeupThread returns the number of wakeups it took back.
- Everything else that fails returns -1: starting a deleted thread, starting one already
  started, any call on 1000, starting -1, and a thread deleting itself with DeleteThread.

**A thread before it's started** has status 16 (dormant), the function, stack, stack size,
`gp` and priority it was made with, no wait type and no wakeups. **Its `attr` and `option`
read back as 0,** whatever was given: a semaphore keeps its own, a thread doesn't.

**When threads run.** Each of these happens before the call that caused it returns:

- A started thread of higher priority runs at once, with StartThread's second argument as
  its own first.
- A started thread of lower priority doesn't run, and shows status 2 (ready). Raised above
  the thread that raises it, it runs at once.
- A thread that lowers itself under a ready thread gives way at once.

**Sleeping and waking.**

- SleepThread sleeps until another thread's WakeupThread, and then returns the sleeper's
  number.
- **A wakeup for a thread that's awake is kept.** Its wakeup count goes to 1, and its next
  SleepThread returns at once and takes the count back to 0.
- CancelWakeupThread takes kept wakeups back to 0 and returns how many there were.
- More than one is kept: three wakeups counted 3, a sleep took one, and the cancel returned 2.

**Threads of the same priority** run in the order they were made ready. A thread started at
the running thread's own priority waits. **A thread that sets its own priority to what it
already is gives its turn to the next of that priority,** before the call returns.

**Suspending.**

- SuspendThread on a ready thread returns its number and its status becomes 8; it doesn't
  run however low the others go. ResumeThread returns the number, the status is 2 again,
  and it runs when its turn comes.
- Suspending a suspended thread returns -1, and so does resuming one that isn't suspended,
  or a thread resuming itself.
- A waiting thread that's suspended has status 12. **Signalled then, it takes the signal
  and stays suspended:** its status becomes 8 and the semaphore's count stays 0. Resumed,
  it runs at once if it's above the thread that resumes it.

**Terminating.**

- TerminateThread on a ready thread returns its number and leaves it as it was before it
  was started, status 16. It doesn't run. Started again, it runs from its function's start
  with the new argument.
- A waiting thread that's terminated leaves its semaphore's line: the semaphore shows none
  waiting.
- Terminating a thread already dormant returns -1, and so does a thread terminating itself.
- A terminated thread can be deleted.

**A thread that ends** with ExitDeleteThread is gone: its number answers as a deleted one's.

## What the third probe added

`probes/thread3.c`, 36 answers in `tests/results/thread3.txt`, asked what Tabula's kernel
had first had to choose for itself. The emulator under BIOS 1.60 gives all 36.

**What a thread starts with.**

- Status is 0x70030C11, in a started thread and in the program's first.
- `$a0` is StartThread's argument and `$gp` what the thread was made with.
- **`$sp` is 32 bytes under the top of its stack.**
- **`$ra` is what the program's start-up code gave InitMainThread as its last argument,**
  which under PS2SDK is its ExitThread: that's where a thread's function returns to.

**Calls on threads in other states.**

- WakeupThread and SuspendThread on a thread not yet started return -1.
- ChangeThreadPriority on one returns -1 and changes nothing.
- DeleteThread on a ready thread returns -1, and the thread runs when its turn comes.
- **A thread that wakes itself gets -1,** and no wakeup is kept.
- **A thread that suspends itself is told it worked and goes on running.**

**The forms made with interrupts off, from a thread.** iSignalSema and iWakeupThread return
the number, and **the thread above that they made ready doesn't run:** not when the call
returns, and not after the next call that changes nothing (GetThreadId). It ran at the
next call that could change which thread runs (ChangeThreadPriority).

**iReferThreadStatus** (-0x31) answers as ReferThreadStatus does, made by a thread or
from an interrupt handler (*watched, 2026-12-28,* `probes/iforms.c` under BIOS 2.00 in
the emulator; [interrupts.md](interrupts.md) has the probe). From a handler, the thread
that waits on a semaphore reads as 4, waiting; **asked of 0 it answers 1, running;** a thread made and not started is 16, and a deleted one answers 0.

**iWakeupThread** (-0x34) **of a thread that isn't asleep counts the wake-up,** made by a
thread or from a handler (*watched, 2026-12-29,* the same probe): of a thread started and
suspended it returned the thread's number twice, and the thread's status then told of two
wake-ups kept. **iCancelWakeupThread** (-0x36) returned the 2 and left none: asked again
it returned 0. Of a thread not started, of a deleted one and of thread 1000,
iWakeupThread returned -1. **The handler's form is the one a handler may make:** the
probe first made CancelWakeupThread, 0x35, from its handler, and BIOS 2.00 stopped
([../discoveries.md](../discoveries.md)).

**A semaphore deleted with two waiters** wakes both, and they run in order of priority
before the thread that deleted it goes on. A semaphore made afterwards under the same
number starts with a count of 0 and none waiting.

**A thread whose function returns** goes where the start-up code said (above), and under
PS2SDK that leaves it dormant, to be deleted or started again (`probes/tlb.c`, which asks
this too).

## What the fourth probe added: ten calls more

*Measured, 2026-12-31,* on an SCPH-70011 under ps2mcp 2.0.0: `probes/thread4.c`, 116
answers, all but four of them what BIOS 2.00 gives in the emulator and those four a
thread's number (below). These are the ten calls on threads that
Tabula's kernel hadn't got ([calls.md](calls.md)). Each form for a handler was asked as
a thread makes a call and from a handler for the vertical blank, and answered the same
both ways.

- **RotateThreadReadyQueue, 0x2B, and its form for a handler, 0x2C,** return the priority
  given, whether a thread has it or not, and -1 for 128. The first thread in line of that
  priority goes behind the others of it: two ready at 75 ran second then first. **Given
  its own priority, the thread gives its turn away:** another ready at 64 ran before the
  call came back.
- **ReleaseWaitThread, 0x2D, and its form, 0x2E, end a sleep or a wait for a semaphore.**
  The thread's SleepThread or WaitSema answers -1, and the semaphore has a waiter fewer.
  One above the caller runs at once. **A thread that isn't waiting gets its number back
  and nothing else:** ready, suspended, not started, or the caller itself, each was left
  as it was. 0 and 1000 answer -1. A thread asleep and suspended is left suspended, and
  runs with -1 from its sleep once it's resumed.
- **DisableDispatchThread, 0x27, and EnableDispatchThread, 0x28, do nothing, and answer
  the number of the thread that asks.** It read as 1 while only a program's first thread
  had asked with no loader; the console under ps2mcp, where that thread's number was 60
  and more, showed it, and a second thread asking gets its own (116 answers since).
  With them made, a thread above, woken between the two, ran at once.
- **The handler's forms of four calls answer as the calls do.** iSuspendThread, 0x38:
  the thread's number, and -1 for one suspended already, not started, or 1000.
  iResumeThread, 0x3A: its number, and -1 for one that isn't suspended.
  iChangeThreadPriority, 0x2A: the priority there was, and -1 for a thread not started,
  for 1000, and for a priority of 128, which leaves the thread's as it was.
  iTerminateThread, 0x26: its number, with the thread left as one not started, and -1
  for one that wasn't started.
- **ChangeThreadPriority to 128 answers -1** and changes nothing, asked beside them.
- **From a thread, a handler's form lets nothing take over:** two threads above the
  caller, released, ran only when it gave way. From a handler they ran as it ended.

## What Tabula does

All of the above, in `ee/thread.c`: `scripts/probe thread`, `thread2` and `thread3`, each with `--tabula`, asks Tabula's kernel the
same questions, and it gives the console's answers but for the numbers that depend on what
ran before. [kernel.md](kernel.md) has how the kernel is built and what in it was chosen
without a console's answer.

## Open

- The fourth probe's ten calls on a console: watched only.
- A handler's form of a call on the thread it interrupted: suspending it, ending it,
  turning its priority's line.
- A priority below 0, and what ChangeThreadPriority makes of 0.
- How many wakeups are kept at most.
- Which calls are the ones after which another thread may take over. Tabula's kernel has
  it as those that make a thread ready, end one, make one wait or change a priority.
- A stack too small or misaligned.
