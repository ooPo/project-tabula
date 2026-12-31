# How long the kernel's calls take

Nothing asked this until a remote call was timed. Project Emotion's suite of the link's
round trips has one take 18,330 of the EE's cycles on a console; under Tabula's image it
took 56,024, and the IOP's part of that was about 7,000. The rest was the EE kernel.

**State, 2026-12-30:** the calls were made quicker than they were, and every one of the 27
timed now takes less than Sony's or the same. The last four, a change of thread among
them, were longer by up to 6% until that day.

**The rule,** Naomi's, 2026-12-27: **a call may take less time than Sony's, unless it's a
great deal less, and shouldn't take more.** A program that leans on a call's time leans on
its being no slower; one quicker by a little is what any revision of a kernel might be.

**Held by:** nothing: the times are taken by hand (`experiments/2026-12-12/calltime`).

## What was watched

*Watched,* 2026-12-12, in Project Emotion's emulator: the least of 16 tries of each, in the
EE's Count (`experiments/2026-12-12/calltime`).

| | Sony's 1.60 | Tabula's, before | Tabula's, after |
|---|---|---|---|
| GetThreadId | 78 | 279 | 110 |
| SignalSema and PollSema | 402 | 2,396 | 308 |
| CreateSema and DeleteSema | 435 | 2,521 | 433 |
| SifGetReg | 131 | 294 | 125 |
| FlushCache(0) | 527 | 665 | 496 |

*Watched again,* 2026-12-28, beside the BIOS Tabula is held to, with the rest of the calls
that go the short way, each made by its number (`experiments/2026-12-12/calltime/run`).
"Before" is Tabula's as it was that morning, and the last is as it stood on 2026-12-30:

| | Sony's 2.00 | Tabula's, before | Tabula's | By the rule |
|---|---|---|---|---|
| GetThreadId | 78 | 115 | 51 | Shorter by 35% |
| GetMemorySize | 82 | 113 | 50 | Shorter by 39% |
| GsGetIMR | 82 | 115 | 50 | Shorter by 39% |
| GsPutIMR | 163 | 230 | 102 | Shorter by 37% |
| SifDmaStat | 95 | 120 | 54 | Shorter by 43% |
| DisableIntc and EnableIntc | 194 | 256 | 126 | Shorter by 35% |
| iDisableIntc and iEnableIntc | 132 | 256 | 126 | Shorter by 5% |
| DisableDmac and EnableDmac | 190 | 255 | 124 | Shorter by 35% |
| iDisableDmac and iEnableDmac | 132 | 255 | 124 | Shorter by 6% |
| SifGetReg | 135 | 130 | 128 | Shorter by 5% |
| SifSetDma, 64 bytes | 460 | 492 | 355 | Shorter by 23% |
| SifSetDma, 2,048 bytes | 574 | 715 | 465 | Shorter by 19% |
| FlushCache(0) | 531 | 513 | 511 | Shorter |
| CreateSema and DeleteSema | 444 | 443 | 393 | Shorter by 11% |
| CreateThread and DeleteThread | 504 | 315 | 311 | Shorter by 38% |
| SignalSema and PollSema | 410 | 318 | 251 | Shorter by 39% |
| SignalSema and WaitSema | 586 | 314 | 250 | Shorter by 57% |
| iSignalSema and iPollSema | 130 | 318 | 119 | Shorter by 8% |
| ReferThreadStatus | 130 | 147 | 88 | Shorter by 32% |
| iReferThreadStatus | 99 | 147 | 88 | Shorter by 11% |
| ReferSemaStatus | 101 | 133 | 69 | Shorter by 32% |
| iReferSemaStatus | 70 | 134 | 69 | Shorter by a cycle |
| ChangeThreadPriority, to what it is | 395 | 445 | 214 | Shorter by 46% |

*Watched,* the same day: the calls that take a second thread. "One below" is a started
thread of lower priority than the caller's, which never runs; "one above, and back" is a
thread of higher priority that takes over at once and then sleeps or waits again, which is
two changes of thread.

| | Sony's 2.00 | Tabula's, before | Tabula's | By the rule |
|---|---|---|---|---|
| WakeupThread and CancelWakeupThread, one below | 367 | 255 | 184 | Shorter by 50% |
| iWakeupThread and CancelWakeupThread, one below | 168 | 255 | 124 | Shorter by 26% |
| SuspendThread and ResumeThread, one below | 479 | 612 | 354 | Shorter by 26% |
| StartThread and TerminateThread, one below | 727 | 1,201 | 682 | Shorter by 6% |
| WakeupThread, one above, and back by SleepThread | 718 | 975 | 662 | Shorter by 8% |
| SignalSema, one above, and back by WaitSema | 783 | 1,125 | 727 | Shorter by 7% |

Sony's figures move by a few cycles from one run to the next; Tabula's are the count of
instructions, which the emulator's trace of a run gave too.

Not timed: the link's calls that send.

Sony's kernel is quicker by a handler's form than by the thread's for every call that has
both, by 30 to 60 cycles a call, and by 140 for the semaphores' pair. Tabula's take the same
either way but for that pair, which is why the call nearest Sony's of these is a
handler's form.

**The last four, 2026-12-30.** Each was longer than Sony's by 5 to 44 cycles, and each
had its own cause:

- **A change of thread** went from the short way into the long way's C to find out what
  it already knew: that a call had been made and another thread was to run. Now the short
  way keeps the rest of the thread's registers, makes the other thread the current one,
  and joins the way out directly. That's about 47 instructions less for each change, and
  the long way's C has one case fewer.
- **StartThread** cleared a new thread's 704 bytes of registers 32 at a time, and clears
  them 64 at a time.
- **iReferSemaStatus** found its semaphore by multiplying by 24. A semaphore is 32 bytes
  now, found by a shift; its last two words are copied as one; and it goes out without a
  jump. The other calls on a semaphore gained the shift's few cycles with it.

**What comes back from a call.** `probes/sysregs.c` gives every register a pattern in both
its halves, makes a call, and looks: one call that only answers, one that changes something,
and one that lets another thread run before it returns. *Measured,* 2026-12-12: the console
answered it, under ps2mcp (`tests/results/sysregs.txt`), and its 91 answers are the ones
BIOS 1.10 and 1.60 give in the emulator. It's part of `make test`:

- **Every register comes back as it went in, in both halves:** the arguments' but the
  first, the temporaries, the kept ones and `fp`; HI, LO and their second halves; the shift
  amount; and all 32 of the FPU's. That holds across another thread's running too.
- **$v0's high half is left alone:** the answer goes in its low half.
- Not asked: `at` and $v1. In an earlier form of the probe $v1 never came back, and `at`'s
  low half didn't from GetThreadId alone.

So a program may count on more than its compiler does, and Sony's kernel is quick all the
same: what it keeps, it keeps by not touching.

**An interrupt.** *Watched,* 2026-12-30, in the emulator under BIOS 2.00
(`experiments/2026-12-30/intrtime`): timer 1's interrupt with a handler of a program's,
the least of 16 tries, from the last instruction of the thread to the handler's first,
and from the handler's last to the thread's next.

| | Sony's 2.00 | Tabula's, before | Tabula's, after |
|---|---|---|---|
| In, to the handler | 166 | 639 | 156 |
| Out, from the handler | 142 | 379 | 134 |
| The whole, one handler | 329 | 1,039 | 311 |
| The whole, two handlers on the line | 417 | 1,266 | 387 |
| Three handlers | 505 | | 461 |
| Four | 593 | | 539 |
| Eight | 944 | | 843 |
| A DMA channel's end, one handler | 328 | 332 | 323 |
| The vertical blank's start, one handler | 315 | 342 | 303 |
| An alarm | 323 | 910 | 332 |
| iSignalSema and iPollSema inside the handler | 131 | 120 | 120 |
| iReferThreadStatus inside | 65 | 59 | 60 |
| GetThreadId inside | 52 | 52 | 52 |
| From a handler that wakes a thread above, to that thread | 367 | 375 | 261 |
| The same, whole, with the thread's turn and back | 1,332 | 1,577 | 982 |

`probes/intrregs.c` asks of an interrupt what `sysregs` asks of a call, *watched* the same
day (`tests/results/intrregs.txt`, 64 answers, part of `make test`):

- **Every general register comes back in both halves,** with HI, LO, their second halves
  and the shift amount, whatever a handler does that a compiler's function may.
- **The FPU's registers don't,** when the handler has changed them: none of the 32. Sony's
  kernel doesn't keep them across a handler, so a handler that uses the FPU has to.
- A handler that changes the registers a function has to give back, $s0 to $s7 and `fp`,
  stopped Sony's kernel in the emulator, inside the kernel at 0x8000FE30. The probe
  doesn't ask it.

## What Tabula does now

Three ways in for a system call, by how much each has to keep (`ee/exception.S`):

- **The shortest way** (`ee/shortest.S`), for a call that only answers, turns one bit of a
  mask or changes one count. Its routine is a few instructions that use $v0 and the two
  registers kept for the kernel, so nothing is kept, because nothing is touched. Fifteen
  calls have one: GetThreadId, GetMemorySize, GsGetIMR, GsPutIMR, SifDmaStat; the four
  that let an interrupt or a DMA channel through or stop it, in both their forms;
  ReferThreadStatus and ReferSemaStatus in both forms; CancelWakeupThread in both forms;
  and three forms a program's handlers make, iSignalSema, iPollSema and iWakeupThread. A
  signal or a wake-up that has a thread to wake goes on to the short way and the
  function. Each routine is its function in C over again, and the function stays the
  rule: thread.c and sema.c hold the compiler to the sizes and places the routines count
  on.
- **The short way,** for a call whose row says so (below): its function is called as it
  stands, on the kernel's stack, with only the registers a C function may change kept and
  put back, and the answer put in $v0's low half. Everything else comes back as it went
  in because nothing touches it. They're kept in the thread, where the long way would
  keep them. These are the calls whose functions don't look at the caller's kept
  registers, call nothing of a program's and don't mind the exception level staying set:
  the threads' but for those that end one or start a program, the semaphores', the
  link's, and a few that only answer. A number a program takes with SetSyscall leaves
  the short ways.
- **The long way,** for everything else, an interrupt and a call made in a branch's
  delay slot among it: every register kept in the thread, the FPU's too, and put back.

**Each call has a row beside its function** (`struct Call`, `ee/kernel.h`), since
2026-12-30: its number, what it can cause, its way in, and its routine if it has one. A
call *answers* if it can't make another thread the one to run, *changes* if it can, and
*leaves* if it doesn't come back or calls a program's code. One that leaves takes the
long way. Of the others, 77 take the short way and 22 of those have a routine; 37 that
only answer still take the long way, because their functions read the caller's registers
or nobody has looked whether they needn't. [way-in.md](way-in.md) has why it's laid out
so.

**A change of thread is the short way and then the rest of the long.** After the function,
the short way asks whether another thread is the one to run (`another_runs`,
`ee/thread.c`). If the caller still is, it goes back the short way. If not, the registers
a function gives back, the second HI and LO and the FPU's are kept beside what's kept
already, and the long way is joined to put the other thread's back.

**Who runs next is read, not looked for.** The threads that can run are kept in a line in
the order they'd run: a thread joins behind those of its priority when it's made ready,
and leaves when it sleeps, waits, is suspended or ends. The first is the one to run. Each
semaphore has a line of its waiters the same way, in the order they came, and a signal
wakes the first.

**A handler's calls go the short ways too:** one made from inside a program's handler, on
that handler's stack, and one in a handler's form, by a negative number. Neither changes
threads at its end, as neither did the long way: from a handler that waits for the
interrupt's end, and after a handler's form from a thread, what was made ready waits for
the next call that makes something ready (`probes/thread3.c` holds that).

**An interrupt has a way in of its own** (`interrupt_entry` in `ee/exception.S`). It keeps
what a C function may change, as the short way does and in the same place, runs the
handlers, and puts those back: what Sony's kernel was watched to give back, without the
FPU's, which nothing here touches unless a handler does. If a handler has made another
thread the one to run, the rest is kept, the FPU's too, and the way out is the other
thread's. A handler's way back, call -5, is one of the shortest way's routines. The
registers a function gives back are kept once an interrupt, in both halves, and not
around each handler: kept around each, a second handler cost 114 cycles against Sony's
88, and the line with two took 435. So a handler that changes them and doesn't put them
back stops Tabula's kernel as it stops Sony's. The Status a handler runs with is set once
an interrupt too: each handler comes back from an exception of its own with it as it was.
Each handler after the first costs 76 cycles against Sony's 88. A line's handlers are found from the lowest bit that's
pending, and are linked in a list, each with the next's number, read before each is
called so that a handler may remove itself: a copy of the line's handlers first, as it
was, made three handlers take 569 cycles against Sony's 505 and eight 1,106 against 944.
An interrupt that comes inside the kernel or a handler goes the long way.

## Where the time went

Found one after the other; each figure is the EE's cycles before and after.

| | What it was | Before | After |
|---|---|---|---|
| 2026-12-12 | Every look for a thread went through the whole table of 256, each with a thread's registers in it. A list of the threads there are was kept | SignalSema and PollSema 2,396 | 645 |
| 2026-12-12 | Every call kept all of a thread's registers, FPU and all, and put them back: the short way | the same pair 645 | 308 |
| 2026-12-28 | The short way kept nineteen registers for a call that reads one word: the shortest way | GetThreadId 115 | 54 |
| 2026-12-28 | SignalSema looked for a thread to wake when none waited | SignalSema and PollSema 318 | 260 |
| 2026-12-28 | A call that made a thread ready or put one aside took the long way to find the caller still ran | SuspendThread and ResumeThread 612 | 376 |
| 2026-12-28 | StartThread emptied a new thread's registers a word at a time | StartThread and TerminateThread 1,201 | 745 |
| 2026-12-29 | To change threads the short way put back what it had kept and the long way kept it again | a change of thread and back 1,002 | 894 |
| 2026-12-29 | The thread to run was looked for among every thread | the same 894 | 761 |
| 2026-12-29 | A semaphore's longest waiter was looked for among every thread | a signal that changes threads, and back 878 | 823 |

A trace of one change of thread, from the emulator, 2026-12-28, is what showed the last
four: about 490 instructions, of which 100 found the thread to run, 36 and 25 kept and put
back what the long way then kept again, and 115 and 87 were the long way's keeping and
putting back.

`probes/sysregs.c` gives on Tabula what it gave under Sony's, all 91. Project Emotion's
suite of the link's round trips, on a console, under Sony's 1.60 in the emulator, and
under Tabula's image, 2026-12-15 and not taken again since:

| | Console | Sony's 1.60 | Tabula's, before | Tabula's, after |
|---|---|---|---|---|
| A command and its answer | 5,738 | 6,006 | 7,201 | 6,118 |
| A remote call | 18,330 | 19,024 | 56,024 | 14,311 |

The remote call is quicker than Sony's: Tabula's two cores do less on the way. Nothing is
put in to make it wait.

**The link's sending was the last call not timed,** and was longer than Sony's when it was,
2026-12-31: 492 cycles against 460 for a piece of 64 bytes, and 715 against 574 for one
of 2,048. The time is in memory read and written around the cache, where the channel
reads it: the IOP's tag, the first quadwords of the data copied in after it, and the
channel's own tags. They were read and written 64 bits at a time; each quadword is now
one 128-bit load or store, and a piece whose data isn't laid on a quadword is copied as
before.

## Open

The ways in are settled: [way-in.md](way-in.md).

- **An alarm takes 3% longer than under Sony's,** 332 against 323. Under Sony's the
  alarms are the program's library's code, put in the kernel's place, and it costs 8
  cycles more than a handler; Tabula's own costs about 20, most of it the write that
  clears the timer's flag and the read of its count. It took 910 with every one of the
  32 looked at, 366 with the ones set kept as bits, 350 with them kept in a list in the
  order they're due, 334 with the interrupt controller's line left on, as it is
  under Sony's ([alarms.md](alarms.md)): turning it off after the last alarm was 16; and
  332 once the kernel's watch on ps2mcp's flags, looked at from the same interrupt, went.
- **One game can tell how long the semaphores' calls take.** Shadow of the Colossus counts
  turns of a loop of GetThreadId, WaitSema and SignalSema to know when to ask the time of
  day; on Tabula the loop turns 14% more often, and twice in two minutes that made the
  game read 72 sectors of its disc a second time ([../games.md](../games.md)). Harmless
  there, and allowed by the rule. That was counted on 2026-12-15, beside BIOS 1.60. The
  three calls take about 300 cycles together now where they took 421, and the loop hasn't
  been counted again; the game's run of 2026-12-29 beside 2.00 made one read twice in two
  and a half minutes, at its start, as its run of 2026-12-27 did.
- **Gran Turismo 4's still picture moves with these times** ([../games.md](../games.md)):
  it came after 21.6 s, 22.1, 23.3 and 23.7 as the calls were shortened, and after 21.5,
  23.4, 21.5, 22.2 and 21.4 as the interrupts were, and after 24.1 with the link's sending
  shortened, where Sony's is 22.6 s: earlier and later by turns, not later with each. Its steps, files and reads don't move. It's the
  measure and not the game: the picture slows to a stop there, and the moment it counts
  as still is the last of a chain of crossings a second or two apart, which a field's
  difference in the race's start moves by a whole link.
- **Three take about half Sony's time, and are left so:** Naomi's decision, 2026-12-29.
  A semaphore signalled and waited for takes about 255 cycles to Sony's 586, 56% less;
  WakeupThread and CancelWakeupThread of a thread that isn't asleep 184 to 367, 50% less;
  a priority changed to what it was 208 to 395, 47% less. That's 180 to 330 cycles each,
  about a millionth of a second. The ten games ran the same as beside Sony's on this
  kernel ([../games.md](../games.md)), the one above that can tell among them, and making
  them longer would be code that only waits. **What would open it again:** a game that
  does something on Tabula it doesn't under Sony's, in a way that follows how long a call
  takes. A wait put into that call is a few lines, and
  `experiments/2026-12-12/calltime` measures it.
- **The shortest way's routines are calls written twice.** Each has its function in C
  beside it, which a call made in a branch's delay slot still reaches and nothing else
  does. `make test` asks every probe of both since 2026-12-30, a kernel with the routines
  and one without ([way-in.md](way-in.md)), so each is held to the other. The other way to the same
  end, not taken: building the kernel so that every function keeps what it changes, which
  would make the short way short for all its calls and ask the same of every routine in
  assembly and every call to a program's handler.
- **The link's calls that send haven't been timed.**
- Whether a program anywhere leans on a remote call taking as long as Sony's: none is
  known to.
- An exception inside a call made the short way, a bad address given to the kernel, is
  reported with the call's own address and not the instruction's.
- Whether a console's kernel gives back what the emulator's run of it does across an
  interrupt: `intrregs` is watched only.
