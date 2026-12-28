# How long the kernel's calls take

Nothing asked this until a remote call was timed. Project Emotion's suite of the link's
round trips has one take 18,330 of the EE's cycles on a console; under Tabula's image it
took 56,024, and the IOP's part of that was about 7,000. The rest was the EE kernel.

**State, 2026-12-15:** the calls were made quicker than they were, and are now quicker than
Sony's in places. Open, below.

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

*Watched again,* 2026-12-27, beside the BIOS Tabula is held to:

| | Sony's 2.00 | Tabula's | By the rule |
|---|---|---|---|
| GetThreadId | 78 | 111 | **Longer, by 42%** |
| SignalSema and PollSema | 402 | 310 | Shorter by 23% |
| SignalSema and WaitSema | 578 | 310 | Shorter by 46% |
| CreateSema and DeleteSema | 433 | 435 | Longer by 2 cycles |
| SifGetReg | 131 | 126 | Shorter |
| FlushCache(0) | 527 | 509 | Shorter |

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

Two things, found one after the other.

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
  there, and allowed by the rule.
- **GetThreadId takes longer than Sony's,** 111 cycles to 78: the short way keeps and puts
  back nineteen registers for a function that reads one word. By the rule it shouldn't.
- **Only these calls have been timed.** Every other call on the short way pays the same
  hundred cycles, and which of them Sony's does in less isn't known.
- Whether 46% less, for a semaphore signalled and waited for, is a great deal less.
- Whether a program anywhere leans on a remote call taking as long as Sony's: none is
  known to.
- An exception inside a call made the short way, a bad address given to the kernel, is
  reported with the call's own address and not the instruction's.
- Whether Sony's kernel also gives back everything across an interrupt handler of a
  program's, which may use the FPU: not asked.
