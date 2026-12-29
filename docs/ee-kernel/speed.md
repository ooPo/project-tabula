# How long the kernel's calls take

Nothing asked this until a remote call was timed. Project Emotion's suite of the link's
round trips has one take 18,330 of the EE's cycles on a console; under Tabula's image it
took 56,024, and the IOP's part of that was about 7,000. The rest was the EE kernel.

**State, 2026-12-29:** the calls were made quicker than they were, and most are now quicker
than Sony's. Four of the 27 timed are still longer, none by more than 6%: the change of
thread itself, and two calls by a few cycles. Open, below.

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
"Before" is Tabula's as it was that morning, and the last is as it stood on 2026-12-29:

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
| FlushCache(0) | 531 | 513 | 511 | Shorter |
| CreateSema and DeleteSema | 444 | 443 | 394 | Shorter by 11% |
| CreateThread and DeleteThread | 504 | 315 | 311 | Shorter by 38% |
| SignalSema and PollSema | 410 | 318 | 255 | Shorter by 38% |
| SignalSema and WaitSema | 586 | 314 | 254 | Shorter by 57% |
| iSignalSema and iPollSema | 130 | 318 | 124 | Shorter by 5% |
| ReferThreadStatus | 130 | 147 | 88 | Shorter by 32% |
| iReferThreadStatus | 99 | 147 | 88 | Shorter by 11% |
| ReferSemaStatus | 101 | 133 | 75 | Shorter by 26% |
| iReferSemaStatus | 70 | 134 | 75 | **Longer, by 7%** |
| ChangeThreadPriority, to what it is | 395 | 445 | 211 | Shorter by 47% |

*Watched,* the same day: the calls that take a second thread. "One below" is a started
thread of lower priority than the caller's, which never runs; "one above, and back" is a
thread of higher priority that takes over at once and then sleeps or waits again, which is
two changes of thread.

| | Sony's 2.00 | Tabula's, before | Tabula's | By the rule |
|---|---|---|---|---|
| WakeupThread and CancelWakeupThread, one below | 367 | 255 | 184 | Shorter by 50% |
| iWakeupThread and CancelWakeupThread, one below | 168 | 255 | 124 | Shorter by 26% |
| SuspendThread and ResumeThread, one below | 479 | 612 | 354 | Shorter by 26% |
| StartThread and TerminateThread, one below | 727 | 1,201 | 734 | **Longer, by 7 cycles** |
| WakeupThread, one above, and back by SleepThread | 718 | 975 | 761 | **Longer, by 6%** |
| SignalSema, one above, and back by WaitSema | 783 | 1,125 | 827 | **Longer, by 6%** |

Sony's figures move by a few cycles from one run to the next; Tabula's are the count of
instructions, which the emulator's trace of a run gave too.

Not timed: the link's calls that send.

Sony's kernel is quicker by a handler's form than by the thread's for every call that has
both, by 30 to 60 cycles a call, and by 140 for the semaphores' pair. Tabula's take the same
either way but for that pair, which is why the one call still longer of these is a
handler's form.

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

## Where the time went, and what Tabula does now

Nine things, found one after the other.

- **Looking through all the threads.** The scheduler and the semaphores looked through
  the whole table of 256 threads, each with the whole of a thread's registers in it, so
  every look went through memory the cache didn't hold. A list of the threads there are
  is kept now, and a look goes through that. That alone took the semaphores' pair from
  2,396 to 645.
- **Keeping every register for every call.** The way in kept all of a thread's registers,
  FPU and all, and the way out put all of them back: about 150 instructions around a call
  of ten. There's a **short way** now (`ee/exception.S`): for a call on a list, the
  function is called as it stands on the kernel's stack, with only the registers a C
  function may change kept and put back, and the answer put in $v0's low half. Everything
  else comes back as it went in because nothing touches it. If the call has made another
  thread the one to run, the registers are put back and the long way is taken, with a mark
  that the call is made already, to keep the whole thread and change over.

  The list (`ee/syscall.c`) is the calls whose functions don't look at the caller's kept
  registers, call nothing of a program's and don't mind the exception level staying set:
  the threads' but for those that end one or start a program, the semaphores', the link's,
  the interrupts' enables, and a few that only answer. A number a program takes with
  SetSyscall leaves the list. A call made in a branch's delay slot goes the long way.

- **Keeping nineteen registers for a call that reads one word.** The short way's keeping
  and putting back is about a hundred cycles, and Sony's kernel answers GetThreadId in 78.
  There's a **shortest way** now (`ee/shortest.S`), for nine calls that only answer or turn
  one bit of a mask: GetThreadId, GetMemorySize, GsGetIMR, GsPutIMR, SifDmaStat, and the
  four that let an interrupt or a DMA channel through or stop it, in both their forms. And
  for iSignalSema and iPollSema, which a program's handlers make every frame: the routines
  are `ee/sema.c`'s functions over again, which stay the rule, and a signal to a semaphore
  a thread waits on goes the short way to the function. And for ReferThreadStatus and
  ReferSemaStatus in both forms, `ee/thread.c`'s and `ee/sema.c`'s functions over again.
  And for iWakeupThread of a thread that isn't asleep, whose wake-up is only counted,
  and CancelWakeupThread in both forms; a thread that waits, which may be asleep and to
  be woken, goes the short way to the function.
  Each
  is a few instructions that use the two registers kept for the kernel and $v0, so nothing
  is kept, because nothing is touched. The list has such a routine with its address's top
  bit clear, which is how the way in tells it from a function. Each call's function stays,
  for a call made in a branch's delay slot.
- **Taking the long way to find the caller still runs.** A call that made a thread ready
  or put one aside went the long way to look for the thread to run, whoever that was:
  every register kept and put back, the FPU's too, to go on with the same thread. The
  short way asks first now, while what a function may change is still kept
  (`another_runs`, `ee/thread.c`), and takes the long way only to change threads. That
  took SuspendThread and ResumeThread from 612 to 376, and a priority changed to what it
  was from 447 to 218.
- **Keeping the same registers twice to change threads.** The short way kept what a
  function may change on the kernel's stack, and to change threads put it all back and
  took the long way, which kept it again in the thread. It keeps it in the thread to
  begin with now, where the long way would, with $s0 saying where across the function; a
  change of thread keeps only the rest, the nine registers a function gives back, the
  second HI and LO and the FPU's, and joins the long way there. A call from a handler
  keeps them under the handler's stack as before. That took a change of thread there and
  back from 1,002 to 894. The jump at each vector is one instruction where it was three,
  which is every call's.
- **Looking at every thread to find the one to run.** About 100 instructions with five
  threads, at every call that might change who runs. The threads that can run are kept
  in a line now, in the order they'd run (`ee/thread.c`): a thread joins behind those of
  its priority when it's made ready and leaves when it sleeps, waits, is suspended or
  ends, and the one to run is the first. A thread's turn is its place, and no count of
  turns is kept. That took a change of thread there and back from 894 to 761.
- **Looking at every thread to find a semaphore's longest waiter.** About 95 instructions
  with five threads, at every signal to a semaphore that had one, and again for each at
  its deleting. Each semaphore has its line of waiters now, in the order they came
  (`ee/sema.c`): a thread joins the end when it waits, and the first is the one woken.
  That took a signal that changes threads, there and back, from 878 to 823.
- **Emptying a new thread's registers a word at a time:** 176 turns of a loop in
  StartThread, now 22.
- **Looking for a thread to wake when none waits.** SignalSema went through the list of
  threads for the one that had waited longest, whether or not the semaphore had any. It
  looks only if the semaphore's count of waiters isn't 0.

  **A handler's calls go the short way too:** one made from inside a program's handler,
  on that handler's stack, and one in a handler's form, by a negative number. Neither
  changes threads at its end, as neither did the long way: from a handler that waits for
  the interrupt's end, and after a handler's form from a thread, what was made ready
  waits for the next call that makes something ready (`probes/thread3.c` holds that).

`probes/sysregs.c` gives on Tabula what it gave under Sony's, all 91. Project Emotion's
suite of the link's round trips, on a console, under Sony's 1.60 in the emulator, and
under Tabula's image:

| | Console | Sony's 1.60 | Tabula's, before | Tabula's, after |
|---|---|---|---|---|
| A command and its answer | 5,738 | 6,006 | 7,201 | 6,118 |
| A remote call | 18,330 | 19,024 | 56,024 | 14,311 |

The remote call is quicker than Sony's: Tabula's two cores do less on the way. Nothing is
put in to make it wait.

## Open

- **An interrupt still goes the long way,** in and out, with every register kept and put
  back.
- **One game can tell how long the semaphores' calls take.** Shadow of the Colossus counts
  turns of a loop of GetThreadId, WaitSema and SignalSema to know when to ask the time of
  day; on Tabula the loop turns 14% more often, and twice in two minutes that made the
  game read 72 sectors of its disc a second time ([../games.md](../games.md)). Harmless
  there, and allowed by the rule. That was counted on 2026-12-27; the three calls take about
  300 cycles together since the next day where they took 421, and the loop hasn't been counted
  again.
- **A change of thread takes 5% to 6% longer than Sony's,** and by the rule shouldn't: a
  thread woken that takes over and sleeps again is 761 cycles to 718, and one signalled
  that waits again 823 to 783. What's left is the way in and out: the short way's keeping,
  the long way's keeping of the rest and the FPU's, and its C.
- **Two more are longer, by a few cycles.** iReferSemaStatus takes 75 cycles to Sony's
  70, and StartThread and TerminateThread 734 to Sony's 727.
- Whether 50% less, for WakeupThread and CancelWakeupThread of a thread that isn't asleep,
  is a great deal less: the cancelling has one routine for both its forms.
- Whether 47% less, for a priority changed to what it was, is a great deal less.
- **The shortest way's routines are calls written twice.** Each has its function in C
  beside it, which a call made in a branch's delay slot still reaches and nothing else
  does, so the probes hold the routines and not the functions. The other way to the same
  end, not taken: building the kernel so that every function keeps what it changes, which
  would make the short way short for all its calls and ask the same of every routine in
  assembly and every call to a program's handler.
- **The link's calls that send haven't been timed.**
- Whether 56% less, for a semaphore signalled and waited for, is a great deal less. It was
  46% before SignalSema stopped looking for waiters that weren't there.
- Nothing times a call from inside a handler, where a handler's forms are mostly made.
- Whether a program anywhere leans on a remote call taking as long as Sony's: none is
  known to.
- An exception inside a call made the short way, a bad address given to the kernel, is
  reported with the call's own address and not the instruction's.
- Whether Sony's kernel also gives back everything across an interrupt handler of a
  program's, which may use the FPU: not asked.
