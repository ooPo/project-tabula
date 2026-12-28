# Threads on the IOP

Threads for modules: making, starting, waiting and waking them.

**State, 2026-12-12:** the core has threads, and the twelve calls of `thbase` that the watch
makes. The watching module prints on Tabula's image what it printed under Sony's, all 41
lines but for the threads' numbers (`scripts/module-test threads`, part of `make whole`).
The link's commands are answered in the interrupt, and remote calls made on threads.

**Held by:** `make whole` (`scripts/module-test threads`).

A module's work that waits for something is a thread: Project Emotion's module that times
the link has two, one that polls a flag and one that serves remote calls. This is what
Sony's IOP was seen to do with a module's threads, and how Tabula's core is to do the same.

**Nothing here was measured on a console** ([modules.md](modules.md) says why). It's
*watched:* `tests/modules/threads/module.c`, loaded in Project Emotion's emulator under the
console's own BIOS 1.10 and under 1.60, which gave the same 36 lines, and since 2026-12-26
under 2.00, which the record is of: 41 lines with what a waiter's status says
(`tests/modules/threads/watched.txt`). The calls' names, numbers and structures are PS2SDK's
public ones (`thbase.h`).

## What was watched

**The thread a module's start runs on:**

- Its priority is 8, its stack 2,048 bytes, its attribute 0x02000000, and its state 1,
  running. A lower number is a higher priority.

**Making and starting:**

- CreateThread returns a number above 0 that isn't small or in order: three made one after
  another were 2,814 apart, downward.
- A thread made and not started is in state 16, and so is one that has ended.
- **StartThread returns 0, and a thread above the caller's priority runs at once,** before
  the call returns, with the argument given. One at the caller's priority or below doesn't.
- **A thread ends by returning from its function,** and can be started again: it ran a
  second time.
- DeleteThread of one that has ended returns 0, and again, or of a number that's no
  thread's, -407. StartThread and WakeupThread of a number that's no thread's: -407.
- A priority of 0 or of 127 is refused with -403; 126 is taken. A stack of 0 or of 256
  bytes is refused.

**Who runs:**

- **RotateThreadReadyQueue of the caller's own priority lets the next thread at that
  priority run:** the one started earlier at the same priority ran then, to its end, and
  the caller went on.
- **ChangeThreadPriority to a lower one returns 0 and lets what's now above run first:** the
  thread started below ran before the call returned. The caller's current priority read 10
  after, and the priority it began with still 8.

**What a waiting thread's status says,** *watched, 2026-12-27,* under BIOS 2.00, of a thread
that waited for each thing in turn while another read its status (ReferThreadStatus):

| It | Status | Waits for | Waits on |
|---|---|---|---|
| Sleeps | 4 | 1 | 0 |
| Is delayed | 4 | 2 | The microseconds it asked for |
| Waits for a semaphore | 4 | 3 | The semaphore's number |
| Waits for an event flag | 4 | 4 | The event flag's number |
| Waits for a message box ([boxes.md](boxes.md)) | 4 | 5 | Not asked |
| Has ended | 16 | 0 | 0 |

Tabula's core gave 16 and 8 for a semaphore's and an event flag's waiter, and never what it
waits on, until this was watched.

**Sleeping:**

- SleepThread returns 0 when the thread is woken. WakeupThread returns 0, and **a thread
  above the caller that's woken runs at once.**
- **A wakeup for a thread that isn't asleep is kept:** two in a row returned 0 and 0, and
  the thread's next SleepThread returned at once.
- DelayThread(10000) returned 0 after between 9 and 12 ms by GetSystemTime, taking the
  clock's low word as counting 36,864,000 a second. Other threads ran meanwhile, and the
  module's start returned and its loading was answered while the thread waited.
- ExitThread ends the thread: what came after it didn't run.

## The design

One scheduler in the core, of the core's own, with Sony's calls as a layer over it
([sif-and-iop.md](../history/sif-and-iop.md), kind B): `iop/thread.c`, the exception's way in,
`iop/start.S`, and the link, `iop/sif.c`.

- **A thread is a stack and a place in it.** Every exception keeps all of the processor's
  registers on the stack of whatever was running, and the handler answers which stack to
  come back to. A thread that gives way does it by a system call, so there's one way in
  and out, and a thread stopped by an interrupt is no different from one that stopped
  itself.
- **Who runs is the first ready thread of the best priority,** in the order they became
  ready, as watched. The core's own waiting loop is the thread under all of them.
- **The link's commands are answered in the interrupt,** as a module's command handlers
  expect, and a remote call is passed to the thread that serves it: the core's own for
  files, memory and loading, or a module's that has registered a server.
- **The core's own servers have one thread,** at priority 8, the priority Sony's was seen
  to start a module at. It was the core's loop at first, under every thread: a module's
  thread that only polls, at the least priority a module may have, then kept a program's
  calls from ever being answered.
- **A module's start runs on a thread of its own,** at priority 8 with 2,048 bytes of
  stack as watched, and its loading is answered when that thread has ended.
- **Time** is the 32-bit timer the core keeps, for DelayThread and GetSystemTime.

**Its own way, and what's short:**

- A thread's number is a count of the threads made, with its place in the table under it,
  so later ones are above earlier ones. Sony's weren't in order.
- **A delay ends when the core next looks:** at any interrupt, or when nothing else is
  running. The timer raises no interrupt of its own yet, so a thread that runs without
  stopping keeps a better one's delay from ending on time.
- The least stack taken is 512 bytes, and less answers -404. What Sony's least is, and its
  answer, weren't watched: only that 256 was refused.
- StartThread of a thread that's running or waiting answers -414, by PS2SDK's name for it.
  Not watched.
- There are 64 threads at most.

## Open

- **Memory pools** (`thfpool`, `thvpool`): the core has the two libraries with no
  functions, so that a module that names them loads. One game of the census, Tekken 5,
  calls them, in the thread manager its own image brings; nothing was watched of them.
- Suspending; a thread's ending while a semaphore's or an event flag's waiters wait on
  it; what the refused stack sizes answer, and the
  least that's taken.
- What interrupts a module may make its own (`intrman`'s other calls), and what state an
  interrupt handler of a module's runs in.
