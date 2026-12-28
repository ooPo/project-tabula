# Message boxes, and a thread stopped from outside

Message boxes for a module's threads, and what happens to a thread whose wait is ended,
or which is ended itself, by another.

**State, 2026-12-28:** the core has `thmsgbx`'s five calls and `thbase`'s
ReleaseWaitThread, TerminateThread, ExitDeleteThread and SysClock2USec, as Sony's were
watched to behave. `scripts/module-test boxes`, part of `make whole`, gets Sony's 63
lines from Tabula's image. Six of the census's ten games call `thmsgbx`, each in
its own thread manager, which its image brings; Tabula's is for a program that brings none.

**Held by:** `make whole` (`scripts/module-test boxes`).

**Watched, not measured:** `tests/modules/boxes/module.c` in Project Emotion's emulator,
under BIOS 2.00. Names and numbers are PS2SDK's public ones (`thmsgbx.h`, `thbase.h`).

## Message boxes: what was watched

A message is the sender's own memory, which begins with a word for the box's use and a
byte of priority. A box keeps messages by their addresses and copies nothing.

- **CreateMbx** answers a number above 0, another for a second box. An attribute it
  hasn't got, 0x100, answers -401.
- **SendMbx** answers 0. **PollMbx** answers 0 and gives the messages in the order they
  were sent, and -424 for an empty box, leaving what it was to fill as it was.
  **ReceiveMbx** with a message there answers 0 with it.
- **A box that sorts its messages,** attribute 4, gives the lowest priority number first,
  and those of the same number in the order sent: sent 5, 1 and 5, they came second,
  first and third.
- **A number that isn't a box's** answers -410 to all four. DeleteMbx answers 0, and -410
  the second time.
- **A thread waiting on a box** reads as waiting, state 4, with wait kind 5
  ([threads.md](threads.md)). **Two waiters each get one message, in the order they
  asked,** whatever their priorities. **In a box that ranks its waiters,** attribute 1,
  the thread of better priority gets the first.
- **iSendMbx from an alarm** answers 0 and the waiter goes on with the message.
- **Deleted under a waiter,** DeleteMbx answers 0 and the waiter's ReceiveMbx answers -425.

## A wait ended from outside: what was watched

- **ReleaseWaitThread** answers 0, and the waiter's call answers -418: a box's waiter, a
  semaphore's, a sleeper and one in DelayThread alike.
- Asked of a thread that isn't waiting it answers -416, of the asker itself -406, and of
  a number that isn't a thread's -407.
- **iReleaseWaitThread from an alarm** answers 0, for a box's waiter and for a sleeper.

## A thread ended from outside: what was watched

- **TerminateThread** answers 0 and the thread reads as dormant, as it was before it was
  started. A second time it answers -413; of the asker itself -406; of no thread -407.
- **The thread can be started again,** and runs from its beginning: a box's waiter that
  was ended and started again waited once more and was sent a message.
- **A semaphore's waiter can be ended,** and the semaphore deleted afterwards answers 0.
- **ExitDeleteThread returns -1 and the thread goes on:** the ROM's `thbase` hasn't got
  it. The thread then ends as any does, reads as dormant, and can be deleted. **The next
  thread made doesn't have its number.**
- **Not asked:** TerminateThread of a thread that's ready and hasn't run. Under BIOS 1.10
  it answered 0, the thread read as dormant, and after the module's start had returned
  the IOP answered nothing more ([../discoveries.md](../discoveries.md)).

## The clock as seconds: what was watched

**SysClock2USec** turns a count of the IOP's clock, in two words, into seconds and
microseconds, at 36,864,000 a second: 36,864 is a thousandth of a second, 37 is one
microsecond and 1 is none. The two words are one number: 154 and 305,419,896 gave
17,950 s and 585,489 µs, and 65,535 with the low word at its most gave 7,635,497 s, as
plain division does. **That's as far as it was asked:** with all 64 bits set Sony's gave
seconds that no plain division does, which the test notes and doesn't keep.

## What Tabula does

`iop/thread.c`. A box is one of 32, with its attribute and its first message; a message
is linked through its own first word, in the order sent or by priority. A thread that
waits on a box keeps the box's number, and a message sent with a waiter there goes to
it without being queued. ReleaseWaitThread and TerminateThread take a thread out of
whatever it waits on.

**Not as Sony's, or not known:** how many boxes Sony's can make wasn't asked. The
option word given when a box is made is kept by neither as far as was watched.

## Open

- ReferMbxStatus, which no game of the census calls.
- TerminateThread of a thread that's ready and hasn't run, under BIOS 2.00.
- Whether a box that both sorts its messages and ranks its waiters does both.
