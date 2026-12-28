# The EE kernel's semaphores

What Sony's kernel does with semaphores, asked of a console, and what Tabula's has to do to
be taken for it.

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe sema --tabula`), against the console's answers in
`tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/sema.c`, whose 70
answers are the record in `tests/results/sema.txt`. Project Emotion's emulator running BIOS
1.60 gives the same 68 of them, and the other two are numbers the loader leaves free.
`scripts/probe sema` runs it again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers.

The calls, by number, as `$v1` has them: CreateSema 0x40, DeleteSema 0x41, SignalSema 0x42,
iSignalSema -0x43, WaitSema 0x44, PollSema 0x45, iPollSema -0x46, ReferSemaStatus 0x47,
iReferSemaStatus -0x48. The names are PS2SDK's. The probe makes each with `syscall` itself,
as PS2SDK's own functions for some calls are code of PS2SDK's.

## What was found

**Numbers.**

- A semaphore's number is the lowest free: two made in a row are one apart, 236 made in a row
  run on without a gap, and one made after a delete gets the deleted number back.
- There are 256, numbered 0 to 255. With the loader's own in place, the 237th asked for was
  refused with -1.

**What the calls return.**

- Every call that works returns the semaphore's number: Signal, iSignal, Wait, Poll, iPoll,
  Delete, Refer and iRefer alike. None returns 0.
- Every call that fails returns -1, whatever the reason: a number never given, a number
  deleted, -1, 256, 100000, a poll with nothing to take, a create with a negative count.

**The count.**

- **The maximum isn't kept to.** A semaphore made with a maximum of 1 and signalled three
  times counts 3, and each signal returns as if it worked. One made with a maximum of 0 is
  made, and counts 1 after a signal. One made with 5 of a maximum of 2 is made, and counts 5.
- A negative first count is refused.
- A poll at zero returns -1 and leaves zero. A poll or a wait with something to take takes
  one and returns the number.

**What a status holds.** `ReferSemaStatus` fills in the count, the maximum as given, the
number of threads waiting, and `attr` and `option` as they were given at the create. It
doesn't write `init_count` at all: what the caller had there stays.

**A semaphore that's gone.** Signal, Poll, Refer and a second Delete return -1. **WaitSema on
a deleted semaphore returns its number, at once, as if it had taken one.** Nothing else was
asked of that case.

**Threads that wait.**

- A waiting thread's status is 4 (waiting), its wait type 2 (a semaphore) and its wait
  number the semaphore's. The semaphore shows one waiting and a count of 0.
- **A signal runs a waiter of higher priority before it returns.** The waiter's WaitSema
  returns the semaphore's number, and the count stays 0.
- **Waiters are woken in the order they came, not by priority.** With a thread of priority
  40 waiting first and one of 32 after it, the first signal woke the 40.
- **Deleting a semaphore wakes its waiter with -1,** and a waiter of higher priority runs
  before the delete returns. The delete returns the number.

**A program's first thread starts at priority 1,** under ps2mcp on the console and as the
emulator starts one.

## What Tabula does

All of the above, in `ee/sema.c`: `scripts/probe sema --tabula` asks Tabula's kernel the
same questions, and it gives the console's answers but for the numbers that depend on what
ran before. [kernel.md](kernel.md) has how the kernel is built and what in it was chosen
without a console's answer.

## Open

- The forms made with interrupts off, from an interrupt's handler with a thread waiting:
  whether the waiter runs when the handler returns, and in what order with other threads
  made ready.
- Two waiters of the same priority, and a waiter of lower priority than the one that
  signals: when it next runs.
- What WaitSema on a deleted semaphore does to the count it finds there. A number made
  again afterwards starts clean ([threads.md](threads.md)).
- What `attr` and `option` do, if anything. They're kept and given back.
- How far a count goes past its maximum.
