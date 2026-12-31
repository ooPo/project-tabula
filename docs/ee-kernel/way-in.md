# The way in, thought through again

A design, not built: what a system call promises a program, how the calls are sorted, how
a routine in assembly is held to its function in C, and what a change of thread keeps.

**State, 2026-12-30:** a design, of which sections 1 to 3 are agreed and built: the
promise is Tabula's rule and a probe holds it, each call has a row that says its kind and
its way in, and `make test` runs every probe by the routines and by their functions.
Section 4's questions were asked and ended it: Sony's kernel keeps the FPU's registers
for every thread, and so does Tabula's. Section 5 was closed on 2026-12-31 with nothing to do, and nothing is open. It was written after the
kernel's calls were brought to Sony's times ([speed.md](speed.md)), which was done one
finding at a time and left three ways in that nobody had drawn first. Naomi asked for it
that day: step back, and say how it would be laid out knowing what's known now.

**Held by:** `make test`, for sections 1 to 3. Each other part says what would hold it.

## What's fixed, and what isn't

**The call itself is fixed.** A program carries its own copy of the library that makes
the kernel's calls: the number in `$v1`, the arguments where a function's go, the
`syscall` instruction, the answer in `$v0`. Every game has it inside it. Tabula can't
change a word of that for any program there is.

**What a call promises is Tabula's to say,** so long as it's no less than Sony's.

**Everything behind the call is Tabula's:** how the calls are sorted, what's written in
which language, what a change of thread costs.

So "a better ABI than Sony's" can't be a different one. It can be the same one, said
plainly and kept everywhere, with a kernel behind it that can be explained in a page.

## 1. The promise

**Every register comes back as it went in, but the answer's: `$v0`'s low half.** Both
halves of each, HI and LO and their second halves, the shift amount, and the FPU's. From
any call, made from a thread or from a handler, whether or not another thread ran before
it came back.

That's what Tabula's kernel does today, by every one of its ways in. It's more than
Sony's does:

- *Measured:* GetThreadId, SignalSema, and a SignalSema that lets another thread run give
  every register back on a console ([speed.md](speed.md), `probes/sysregs.c`).
- *Seen in the emulator:* a call under BIOS 1.60 gave an argument's register back changed
  ([discoveries.md](../discoveries.md)), and under 2.00 GetOsdConfigParam lost something
  the program before the hand-over counted on, 2026-12-29 ([console.md](../console.md)).

Sony's rule, as far as it's been seen, is a function's: a program may count on what a
function keeps and no more, and the small calls keep the rest by not touching it. A
program written to Sony's rule runs under Tabula's. One that counts on more, in assembly
written by hand, runs under Tabula's wherever it ran under Sony's.

**What it costs** is the short way's keeping of the nineteen registers a C function may
change, about 40 instructions a call. Giving the promise up for Sony's looser one would
save that. It isn't proposed: the saving lands on calls that are already quicker than
Sony's, and for each call it would have to be known first that Sony's doesn't keep more,
which is a probe of every call for the sake of making a simple rule a list.

**Agreed by Naomi and built, 2026-12-30.** `probes/promise.c` gives every register a
pattern, makes a call, and counts what doesn't come back: `at`, $v1 and every register
after it to `t9`, `gp`, `sp`, `fp` and `ra` in both halves, $v0's high half, HI, LO and
their second halves, the shift amount, the FPU's 32 and its control word. It asks 105
calls and forms, two of them with another thread run before the call comes back. Not
asked: the calls that don't come back, the two that would move the program's own stack
and heap, the link's three that send to the IOP, Deci2Call and AddSbusIntcHandler.

- **Tabula's kernel loses nothing, in all 105,** by its routines and by their functions.
  That's the record, `tests/results/promise.txt`: a choice of Tabula's own, as
  `alarmsign`'s is, which no console is asked.
- **Sony's 2.00 loses something in every one.** *Watched,* in the emulator alone
  (`experiments/2026-12-30/promise`): from one piece, for 13 of the calls, to 17 for
  CreateThread; GetOsdConfigParam loses 8. So the reading above holds for every call
  asked and not only the five it was drawn from, and the promise is more than Sony's
  everywhere. Which pieces Sony's loses wasn't looked at: the count says it's `at` or
  $v1 at the least, which `sysregs` never asked of a console.

**The same calls, for what they answer.** `probes/calls.c` is the same program noting
each call's answer where `promise` notes what it lost (`probes/everycall.h` is both):
the kernel's breadth in one run, where each other probe asks one family in depth. Its
record is an SCPH-70011's since 2026-12-31 for the 90 a console can be asked under ps2mcp
([console.md](../console.md)) and Sony's 2.00 in the emulator for the other fifteen, 105 answers, and Tabula's kernel gives all of them
but four that say what ran before. A number that's the surroundings' and not the
kernel's, a semaphore's or a handler's, is noted as whether it's the one given or a new
one. It found one thing: what ReleaseAlarm answers for a time longer than the timer's
count ([alarms.md](alarms.md)). It isn't for a console as it stands: it makes handlers'
forms from a thread, and takes away a handler never added.

**Held by:** `make test` (`scripts/probe promise --tabula`, `scripts/probe calls
--tabula`).

## 2. Calls sorted by what they can cause

Today there are two lists in `ee/syscall.c` and a table in `ee/shortest.S`, and a call is
on one because somebody timed it. The sorting underneath is simple, and would be said in
one table, a line a call:

| Kind | What it can do | Way in | What's kept |
|---|---|---|---|
| **Answers** | Reads the kernel's state, or changes one word of it that no thread waits on | The shortest: a routine, where there is one | Nothing, since nothing's touched |
| **Changes** | Changes the kernel's state, and may make another thread the one to run | The short: its function, then a look at who runs | What a function may change; the rest only if another thread runs |
| **Leaves** | Doesn't come back to where it was called: ends a thread, starts a program, restarts the machine. And anything that calls a program's own code | The long | Everything |

- **The kind is the call's, not the timing's.** GetThreadId answers. SignalSema changes.
  ExecPS2 leaves. A call's kind can be read off what it does, and a new call gets its
  kind when it's written, without a stopwatch.
- **A call of the first kind with no routine yet takes the short way,** and loses only
  time. Writing its routine is then a matter of speed alone, done when something asks.
- **An interrupt isn't a call** and stays as it is: everything kept, since a handler of a
  program's may use anything.

What changes in the code: one table with number, function, kind and routine, in place of
the three there are. The ways in themselves don't change.

**Built, 2026-12-30,** with one thing the table above didn't foresee. Each family's calls
are rows beside their functions (`struct Call`, `ee/kernel.h`): number, kind, way,
function, routine. The two lists and the routines' table are gone, and the kernel's
tables are filled from the rows. The kinds have a test that can be read off a function:
it *changes* if it can set the mark that another thread may be the one to run, *leaves*
if it doesn't come back or calls a program's code, and *answers* otherwise.

**What wasn't foreseen: 26 calls that only answer take the long way,** and a kind doesn't
say why. Some of their functions read the caller's registers, which only the long way
keeps where a function finds them: SetGsVParam, SetVSyncFlag, the alarms' pair that
shares a number. The rest nobody has looked at. So a row says its way as well as its
kind, SHORT or LONG, and a call that could go the short way and doesn't is a row that
says LONG beside ANSWERS: 26 of the 72. Moving one is then a change of one word, timed
and probed by itself.

Nothing runs differently for it. The probes pass both ways, and of the 59 times
`experiments/2026-12-12/calltime` takes, 57 are to the cycle what they were; two moved
by 1 and by 4, the same each run, as they have before when the kernel's layout moved.

**Held by:** the probes there are. The kernel stops as it starts if a row has a call
that leaves on a short way, or a routine on the long one.

## 3. The function is the rule, the routine is held to it

Fifteen calls are written twice: a function in C and a routine in assembly that does the
same. The routine is what runs. The function is reached only by a call made in a branch's
delay slot, so the probes hold the routines and nothing holds the functions.

That's the wrong way round for a kernel meant to be read. The function is the page a
reader understands; the routine is a quicker copy.

**So: every probe is run twice, once on the kernel as built and once with the routines
left out,** and gives the same answers. A build that sends every call the long way to its function from the start
(`NO_ROUTINES`) is a line.

With that, a routine can't drift from its function without a probe saying so, and writing
one more is safe. The two copies stop being a cost that's put up with and become the
project's usual pair: the plain form that's the rule, and the quick form held to it.

**Built, 2026-12-30.** `build/functions/kernel.bin` is the kernel with the routines left
out of its table, `scripts/probe <name> --tabula --functions` asks it, and `make test`
asks every probe of both. All 23 gave the same answers the first time, so the fifteen
routines and their functions agreed already. With GetThreadId's function made to answer
one more than it should, the probes by the routines passed as before and the ones by the
functions stopped at the first of them: which is what nothing held until now.

**Held by:** `make test`.

## 4. A change of thread, and the FPU

The four timings that were longer than Sony's until 2026-12-30 were all changes of
thread or the way in ([speed.md](speed.md)). A change of thread keeps and puts back 32 of the FPU's
registers, its control word and its accumulator, every time: about 70 instructions of the
380 or so one change takes. That's more than the 6% it's over by.

**The usual answer is to keep them only for a thread that has used them:** the processor
is told the FPU is off for a thread that's newly run, the first FPU instruction traps,
and the kernel turns it on and puts that thread's registers back then. A thread that
never touches the FPU never pays.

**What stands in the way here** is that a program can see it. A program starts with
Status 0x70030C11 ([exec.md](exec.md)): the FPU on, and COP0 on too, so a program in user
mode can read Status and write it. One that read it would find the FPU's bit off where
Sony's had it on, and one that wrote Status back from a copy would turn the FPU on behind
the kernel's back, with another thread's numbers in it.

So this one was questions before it was a design, and the first settled it.

**Asked, 2026-12-30. Sony's kernel doesn't do it, so Tabula's won't.**

1. **Does Sony's kernel do it? No.** *Watched,* under BIOS 2.00 in the emulator
   (`experiments/2026-12-30/fpu`): a new thread reads Status 0x70030C11 before any FPU
   instruction of its own, the same after another thread has used the FPU, and the same
   after its own first. The FPU's bit is on throughout. The emulator does stop an FPU
   instruction made with the bit off, so a kernel that turned it off would have shown.
2. **What there was to gain: a fifth.** A kernel built for the asking with nothing of the
   FPU kept or put back, timed and thrown away: a thread woken that takes over and sleeps
   again took 604 cycles where it takes 761, and one signalled that waits again 666
   where it takes 826. Sony's are 718 and 783. So the FPU's registers are all of what
   Tabula's change of thread is over by and as much again, and Sony's kernel, which keeps
   them too, is quicker at the rest.
3. **Whether the census's games read Status** wasn't asked: it's a run of every game, and
   the first answer had already decided.

So the FPU's are kept as they were. What was left to look for was in the rest of the
long way, and it was its C: since 2026-12-30 a change of thread after a call made the
short way doesn't go through it, and takes 7% to 8% less than Sony's
([speed.md](speed.md)).

## 5. The way in itself

For the smallest calls the routine isn't the cost. iReferSemaStatus is a handful of
instructions and still takes 75 cycles to Sony's 70: the rest is the vector, finding that
it's a system call, and finding the routine.

**Closed, 2026-12-31, with nothing done.** When this was written the smallest calls were
longer than Sony's. They aren't since the shortest way: iReferSemaStatus takes 69 cycles
to Sony's 70, and no call that's timed is longer than Sony's ([speed.md](speed.md)).
The rule is that a call isn't longer and needn't be much shorter, so a count of the way
in, instruction by instruction, has nothing to answer.

## 6. Calls of Tabula's own

A promise kept for Sony's calls helps the programs there are. The people writing new
ones, and ps2mcp, could be given more: calls Sony's kernel never had, on numbers it never
used, that say plainly what Sony's make a program piece together. What the threads are,
in one call. What the kernel refused and why.

That's the last of Tabula's purposes in order, and isn't designed here. The one call of
Tabula's own there was, a reboot at 0x1FF, went on 2026-12-31
([history/reboot.md](../history/reboot.md)); the table has room to 0x1FF, and Sony's use
nothing past 0x7F and the alarms' four from 0xFC, so the numbers are clear when one is
wanted.

## What was looked at and not taken

- **Building the kernel so every function keeps what it changes** (the compiler's
  `-fcall-saved` for each register). It would make the short way short for every call and
  let most routines go. Against it: every call out to a program's handler would need a
  wrapper that keeps everything, and a missed one is a rare fault found far from its
  cause; every routine in assembly that C calls would have to keep what it uses; a
  helper of the compiler's would break it; and the compiler's handling of it on this
  processor hasn't been tried. Its gain is on calls already quicker than Sony's.
- **Keeping and putting back by hand inside each function.** C doesn't say which
  registers a function uses or when, so a list written by hand is right until the next
  build picks another.
- **A step of the build that reads each function's instructions** and keeps only what it
  changes. Sound, since it reads what the compiler made, and a tool in the build that
  has to follow every call a function makes, for the same gain.
- **Sony's looser promise,** above.

## The order, if it's agreed

1. Section 3, the probes run both ways: small, and it holds what's there already. Done.
2. Section 2, the one table: no change to what runs. Done.
3. Section 1's probe of every call. Done.
4. Section 4's three questions: asked, and the answer is to leave it. Section 5:
   closed, the smallest calls being no longer than Sony's.

None of it changes an answer a program gets, and each step is held by the probes there
are before the next is begun.

## To agree

- Nothing: sections 1 to 4 are agreed and done or settled.

## Open

Nothing here. Closed on 2026-12-31:

- **Section 5's trace:** not needed, as that section says.
- **The 26 calls that only answer and take the long way:** left there. None is longer
  than Sony's, and each on the short way would be a routine more to hold to its function.
- **A kind for a handler's forms:** not wanted. It stays a matter of the number's sign,
  which is how Sony's kernel tells them and what the probes ask.
- **Which registers Sony's kernel loses in each call** is watched for 62, on one BIOS, and
  not measured: that's a console's to say, and is on the list of
  [milestone 7](../plan.md#after-the-first-six).
