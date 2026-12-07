# The EE kernel's threads

What Sony's kernel does with threads, asked of a console, as far as the calls the probes
themselves make and a few more to see them by.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/thread.c` and
`probes/thread2.c`, whose 59 and 35 answers are the records in `tests/results`. Project
Emotion's emulator running BIOS 1.60 gives the same answers but three of the first probe's,
which are numbers the loader leaves free. `scripts/probe thread` and `scripts/probe thread2`
run them again.

The calls, by number: CreateThread 0x20, DeleteThread 0x21, StartThread 0x22,
ExitDeleteThread 0x24, ChangeThreadPriority 0x29, GetThreadId 0x2F, ReferThreadStatus 0x30,
SleepThread 0x32, WakeupThread 0x33, CancelWakeupThread 0x35, and in the second probe
TerminateThread 0x25, SuspendThread 0x37, ResumeThread 0x39. The names are PS2SDK's, and the
probe makes each with `syscall` itself. A smaller priority runs first.

## What was found

**Numbers.**

- There are 256. With this thread and the loader's in place, 252 more were made and the
  253rd was refused with -1.
- **A thread's number isn't the lowest free,** as a semaphore's is. Of the 252 made in a
  row, the last had the number one under the first's: the numbers went up to the top and
  came round. Two made in a row are one apart, and after all 252 were deleted the next made
  had the first's number again. Going round from the last number given would do this, and
  so would a line of free numbers; which it is wasn't asked.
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

## What Tabula does

All of the above, in `ee/thread.c`: `scripts/probe thread` and `scripts/probe thread2 --tabula` asks Tabula's kernel the
same questions, and it gives the console's answers but for the numbers that depend on what
ran before. [kernel.md](kernel.md) has how the kernel is built and what in it was chosen
without a console's answer.

## Open

- How thread numbers are given out: round from the last, or a line of free ones.
- RotateThreadReadyQueue, ExitThread and the forms made with interrupts off, none of which
  the probes or these games' counts of them have needed yet.
- How many wakeups are kept at most.
- What a thread's registers hold when it first runs, past its argument, stack and `gp`, and
  what happens when its function returns.
- Priorities out of range, and a stack too small or misaligned.
