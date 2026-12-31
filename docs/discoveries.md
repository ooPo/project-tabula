# Discoveries

What was expected, what a console or the emulator said, and what it took to see, as it
happens. The newest is last. *Measured* is a console's answer; *seen in the emulator* is
Sony's BIOS run by Project Emotion's emulator, which shows what its code does but is one
version of it, 1.60, where the console here has 1.10.

## The ROM is read at about 4.4 MB a second, by either processor, cached or not

*Measured, 2026-12-07,* on an SCPH-30001 with ps2mcp's `measure`: 64 loads between two readings
of the clock, from the ROM and from main memory, and the difference taken
([experiments/2026-12-07/rom-speed](../experiments/2026-12-07/rom-speed)).

| | The EE, in its cycles | The IOP, in its cycles |
|---|---|---|
| A word through KSEG1, more than main memory's | 335 | 27, which makes 34 with main memory's own 7 |
| A byte through KSEG1, more than main memory's | 130 | 3 |
| Eight bytes through KSEG1, more than main memory's | 590 | |
| A cache line through KSEG0, more than main memory's | 4,120 for its 64 bytes | 26 for its one word |
| The same address again through KSEG0 | nothing more | nothing more |

The EE pays about 65 of its cycles for each byte, whether the bytes are a word asked for or a
cache line being filled, and the IOP about 8.5 of its own: 4.5 and 4.3 MB a second. It's one
ROM on one bus, and both processors wait for it alike. The IOP's figures agree with Project
Emotion's, which had 34 a load.

What it means for the image:

- **Copying all 4 MB takes about a second.** A boot that copies what it runs is cheap.
- **Nothing hot can run from the ROM uncached.** An instruction fetched through KSEG1 costs
  the IOP 33 cycles where a cached one costs 1.
- **Through KSEG0, code runs at full speed once it's in the cache,** and pays the ROM's price
  for every line that isn't: on the EE 4,120 cycles for 16 instructions, on the IOP at least
  33 for 4 (its instruction lines weren't measured, loads can't fill them). The IOP's cache
  is small: Project Emotion measured straight-line code slowing past 2,048 instructions. So code that runs once, or rarely, could stay in the ROM and save
  the IOP's memory, and anything that loops over more than the cache holds can't.
- **This is the emulator's form only.** On a console Tabula's image is in main memory, and
  the ROM's speed doesn't come into it.

## The IOP is restarted by a jump into the ROM, at IOPBOOT and not at the reset's address

*Seen in the emulator, 2026-12-07,* under BIOS 1.60, by counting every jump the IOP makes from
main memory into the ROM. The expectation was one of two: that a restart is the IOP's modules
loading themselves again, in memory, or that it goes through the reset's address,
`0xBFC00000`. It's neither. Nothing ever jumps to `0xBFC00000`. Each restart is a jump to
`0xBFC4A000`, which is where the ROM's file `IOPBOOT` begins: once on the way to the browser
with no disc, and four to six times in each of the ten games from its reset
([census.md](census.md)). The only other place memory jumps to in the ROM is `0x3A4` into
the same file, about as often.

*Measured, the same day:* the console's 1.10 has `IOPBOOT` at the same place and the same
size, and `REBOOT` and `UDNL` of the same sizes as 1.60's, read from its directory. Its
restart wasn't watched.

What it means: **a restart leaves memory for Sony's code in the ROM, at a fixed address, and
that code builds the IOP's kernel again.** A program doesn't make the jump itself. It asks, by
a SIF command, and a module of the ROM's makes it. So:

- With Sony's IOP kept, as in milestone 2, a restart brings Sony's IOP back, which is what's
  wanted, and the EE's kernel isn't touched by it.
- With Tabula's IOP, the request arrives at Tabula's own module, which never needs to make
  that jump. A game's modules would have to jump into the ROM by address to get past it, and
  none of the ten games' did anything but through the ROM's own modules.
- In an emulator the image is the ROM, and `0xBFC4A000` is whatever Tabula puts there.

Still to see: which module makes the jump (`UDNL`, by every sign, loaded by `REBOOT`), and a
console's restart watched, which wants a program that survives one.

## A program can take the kernel's exception vector, and give it back

*Measured, 2026-12-07,* on an SCPH-30001 under ps2mcp, after the same program had run in the
emulator ([experiments/2026-12-07/kernel-vector](../experiments/2026-12-07/kernel-vector)).
The console's form of Tabula rests on a program replacing the EE's kernel where it lies in
memory, and the least of that is the common exception vector, `0x80000180`, where every
system call arrives.

The program turns interrupts off and enters kernel mode, as PS2SDK's programs may. It keeps
the four words Sony's kernel has at the vector, writes four of its own that jump to a handler
in the program, writes the data cache's line back and drops the instruction cache's, and makes
a system call. Its handler steps past the call and leaves a mark in `$v0`. Then it puts
Sony's words back the same way and makes the call again.

| | The call gave |
|---|---|
| Before, by Sony's kernel | `02000000`, the size of memory |
| With our vector, three times | `7ab01a00`, our mark, each time |
| After, by Sony's kernel again | `02000000` |

Status was `70030c11`: its BEV bit is clear, so exceptions go to the vectors in memory and
not the ROM's. Sony's words read back as kept, and ps2mcp stopped the program and went on
answering, so the kernel was whole again.

What it means: **the kernel in memory is a program's to replace.** Nothing protects it, the
vectors are in memory, and the caches obey the two instructions that renew a line. What's
left for the console's form isn't whether but how much: the other vectors, the kernel's
data, and its hold on the IOP through SIF, all at once and with nothing running between.

One thing to carry forward: the line has to be renewed with the cache's own instructions, as
the kernel's `FlushCache` is itself a system call and would go through the vector being
changed.

## A semaphore's maximum isn't kept to, and waiters are woken in the order they came

*Measured, 2026-12-07,* by the first kernel probe ([ee-kernel/semaphores.md](ee-kernel/semaphores.md)).
Three things weren't what a reader of the calls' names would expect:

- A semaphore made with a maximum of 1 counts 3 after three signals, each returning as if it
  worked. The maximum is kept and given back and does nothing else that was seen.
- Of two threads waiting, a signal wakes the one that came first, though the other's
  priority is higher.
- WaitSema on a semaphore that's been deleted returns its number at once, where every other
  call on it returns -1.

And one that makes a kernel simpler to write: every call returns the semaphore's number when
it works and -1 when it doesn't, for whatever reason.

## A thread's status call returns the status, and answers for threads that are gone

*Measured, 2026-12-07,* by the thread probe ([ee-kernel/threads.md](ee-kernel/threads.md)).
ReferThreadStatus returns the thread's status where the semaphore's call returns its number,
and for a thread deleted or ended it returns 0 and writes a status of 0 instead of failing.
ChangeThreadPriority returns the old priority. A thread's `attr` and `option` aren't kept.
And thread numbers aren't the lowest free, as semaphores' are: made in a row they go to the
top and come round.

## FlushCache with 1 stopped the console

*Seen twice, 2026-12-07, not understood.* A probe that made system call 0x64 by number with
an argument of 1 never came back on the SCPH-30001 (BIOS 1.10, under ps2mcp): a variant that
printed before each call printed "before flush 1" last. With 0 the call returns. The first
time ps2mcp's stop got the console back; the second time the console stopped answering the
network and had to be reset by hand. Project Emotion's emulator under BIOS 1.60 returns 2
for 0, 1 and 2 alike, so either the two BIOSes differ here or the emulator's caches hide
what goes wrong. With 2 the call returns on the console too. A guess, not tested: 1 throws
the data cache away without writing it back, which loses whatever a program had written
and not yet seen reach memory, and an emulator with no data cache loses nothing.

*Seen again, 2026-12-31,* on the SCPH-70011 under BIOS 2.00, four times and by mistake:
`probes/small.c` made the handler's form given 1 and hadn't been read against this note.
ps2mcp 2.0.0's `stop` got the console back each time. It fits the guess: a count the
program had just stored read as it was before the store
([ee-kernel/start.md](ee-kernel/start.md)).

What it means for the work: a call made by number with an argument a program wouldn't
normally give is a probe that can hang the console, and is asked for as one.

## Five of the kernel's first guesses were wrong

*Measured, 2026-12-07,* by `probes/thread3.c`, written to ask a console what Tabula's kernel
had chosen for itself ([ee-kernel/threads.md](ee-kernel/threads.md)). The kernel had passed
seven probes with these in it:

- Free thread numbers wait in a line; they aren't given round from the last.
- A thread that suspends itself is told it worked and isn't suspended.
- A thread can't wake itself, and a thread not yet started can't have its priority changed.
- A thread's function returns to what the program gave InitMainThread, not to the kernel.
- After iSignalSema or iWakeupThread made from a thread, the thread made ready doesn't run
  until a later call that changes which thread should. The kernel had chosen again after
  every call.

The last is the one a game could lean on. The lesson is the design's own: a choice that
passes every probe is still a guess until a probe asks it.

## A program's library writes into the kernel's memory, at addresses it takes for free

*Found, 2026-12-07,* when Tabula's kernel was moved to 0x80080000 and stopped: PS2SDK's
start-up code had copied its idle code to 0x00082000, over the kernel. It copies to
0x80074000, 0x80075000 and 0x80076000 too, and runs the copies in kernel mode through
SetSyscall ([ee-kernel/kernel.md](ee-kernel/kernel.md)). Until then the kernel had lain
elsewhere by luck, and had let user mode read low memory, so the patches had gone in and
done nothing anyone saw. A replacement kernel has to keep those addresses clear, and for
each patch either stand being patched or show that it doesn't need it.

## The kernel's TLB is the same in BIOS 1.10 and 1.60, but for the GS

*Measured, 2026-12-07* (`probes/tlb.c`). A program's memory starts at 0x00080000, not 0, and
is mapped three times: cached, uncached at 0x20000000 more, and write-combined at
0x30000000 more from 0x00100000. 31 entries are kept for good.

## ExecPS2 hands the new program the old one's registers

*Measured, 2026-12-07* ([ee-kernel/exec.md](ee-kernel/exec.md)). `$a0` to `$a3` at the new
program's first instruction are ExecPS2's own arguments, and `$sp` is the caller's. The
program's arguments come later, through InitMainThread. BIOS 1.10 starts it with interrupts
on and 1.60 with EIE clear. And after it, on a console, ps2mcp's loader can be reset but
can't start a program: the console's button is needed.

## A load's value isn't there for the next instruction, on the IOP

*Found, 2026-12-12,* by getting it wrong. The IOP's processor is an R3000, and what a load
brings from memory isn't in the register for the instruction right after it: that one still
sees the old value. The compiler knows, and puts an instruction between. Assembly written
by hand has to.

The core's stub that enters a module ended `lw ra`, `jr ra`, with the stack's adjustment in
the jump's delay slot. The jump used the old `ra`, which was the stub's own middle, where the
module had returned to: so the end ran twice, the stack came back 32 bytes too high, and the
function that had called returned to its caller's caller with every kept register wrong.
What showed was an answer of 0 where 1 was sent. Project Emotion's emulator has the delay,
which is how it was found before a console was asked.

The EE has no such delay, so the same lines there are right.

## The IOP's tag and its data have to cross the link in one run

*Found, 2026-12-13,* on the console, where it cost five tries. A piece for the IOP crosses
as a quadword that holds the IOP's tag, where it goes and how many words, and then the data.
Tabula's kernel sent the quadword by one tag of the EE's channel and the data by the next,
from the program's memory. In the emulator, with Sony's IOP, everything passed. On the
SCPH-30001 the first program's second packet came to the IOP as the last quadword of the
packet before, four times, and the IOP then took the real data for a tag; no answer came
and the program waited for good.

Sony's kernel never leaves that gap: it copies the first of the data in after the tag and
sends both by one tag. Tabula does now, and the same program runs. The likely reason is
that the IOP's channel takes its data as soon as it has the tag, and reads what the link
last held if the EE hasn't sent it yet; that part wasn't measured.

It was found by a trace the kernel played out through a register the IOP can read
(removed 2026-12-31: [console.md](console.md)), and by reading the IOP's side while the EE's stood still.

## An idle loop of one branch went wrong on the console

*Found, 2026-12-13,* on the SCPH-30001, and not explained. The kernel's own thread, which
runs when no other can, was a branch to itself with nothing in its delay slot. In the
emulator that's all it needs to be. On the console, with that thread, ReferThreadStatus
ended a program and ReleaseAlarm answered 0 and did nothing, three times of three; with a
thread of ordinary code in its place, and after the loop was made eight instructions that
do nothing and a branch, both were right. The same change put two instructions that do
nothing at the start of each vector, as PS2SDK's own handlers have, so it isn't known which
of the two mattered ([console.md](console.md)).

## A buffer written around the cache can't share a cache line with one written through it

*Found, 2026-12-13,* on the SCPH-30001, and the emulator can't show it: it has no cache. The
kernel builds what it sends to the IOP in buffers of its own, written by their uncached
addresses, since the DMA channel reads memory. The first of those buffers began 16 bytes
into a line of the cache, 64 bytes, whose first words were two of the kernel's counters,
written through the cache after every transfer. So the cache held a copy of the whole line,
the buffer's first three quadwords included, as they were when the line was last read in;
and when the line was written back, it put that old copy over what had been written to
memory since. The IOP then got the IOP's tag and the first two quadwords of the transfer
before, in place of this one's.

How it showed: a program that left marks in the hardware, started itself again and printed
104 lines had every second line arrive as the line before, on the console, every time,
and never without the marks or under Sony's kernel. The marks only changed what else was
in the cache. It took eleven runs to find, by taking marks away, and was seen in the end
in the kernel's own list of symbols.

Both buffers now start a line and fill whole lines (`ee/sif.c`). The first fault of the
link on the console, the tag and the data sent apart, may have been this one too: the
change made for it moved the buffers.

## What the kernel copies for the link is to be read from memory, not the cache

Found 2026-12-13, on the console. The kernel copies a transfer's first quadwords into a
buffer of its own (above), and read them at the program's address, through the cache. ps2mcp's
loader writes its answers to the IOP around the cache, as a program may: the channel reads
memory. The kernel's read put that line in the cache, the next answer was written to memory
beside it, and the kernel copied the older one. ps2mcp's module, given an answer with the
last request's number, waited a second and said the EE wasn't answering.

Whether it happened turned on which lines the cache had dropped in between, so on where the
kernel's own data lay: seventeen probes had passed over one build, and with a few words
added to the kernel (the watch, [console.md](console.md)) requests one after another
failed. The trace showed the kernel sending every answer with the right number in memory.
The copy is now read around the cache, as the channel reads the rest. A program that leaves
its data in the cache gets what it would from Sony's kernel: what memory has. The build
with the change ran on the console the same day, and the requests that had failed were
answered. Nothing shows in an emulator with no cache.

## Removing a file through the ROM's file service leaves a folder of its name

Seen 2026-12-13 on the console (SCPH-30001, BIOS 1.10), with the ROM's SIO2MAN and MCMAN
loaded and a file on a memory card removed by a program's `unlink`. The IOP's own log had
"remove file" for the path and then "mkdir name" for the same path; the remove answered 0,
and the folder afterwards held an empty folder of the file's name, which `rmdir` took away.
So on this ROM a remove is followed by a make-folder of the same name. A file service of
Tabula's own shouldn't copy that, and a program written for this ROM may be found to follow
its removes with an `rmdir`.

## An interrupt let through with no handler stops Sony's kernel

*Measured, 2026-12-13,* on the SCPH-30001 under ps2mcp, twice: a program that calls
EnableIntc for the end of the vertical blank and EnableDmac for channel 2, with no handler
added for either, is stopped by a breakpoint exception inside the kernel within a frame,
which ps2mcp reports as a crash. BIOS 1.10 in the emulator stops the same way. Tabula's
kernel takes the interrupt, finds no handler and goes on, on the console too. That's a
difference kept on purpose, and it means `probes/leftover.c` with all its marks can't be
run under Sony's kernel: built with `MARKS` less 32, it can.

## Games bring most of the IOP's core with them

*Counted, 2026-12-13,* from the ten games' discs and their runs in the emulator
(`scripts/asked-of-iop`): nine restart the IOP with an image from the disc that holds new
copies of fifteen or sixteen of the ROM's modules, the module loader, the threads, the file
layer, the SIF's two layers and the drive's among them, and in the later images the memory
manager too. No image has a boot list: the ROM's is used, each name taken from the image if
it's there. The tenth, with the earliest image, replaces four. What a game leaves of the ROM's on the
IOP is its lowest modules and the restart itself ([milestone-3.md](history/milestone-3.md)).

The census counted two modules of that game's own where it has ten: it tells a module by a
hash of its imports, and a copy on a disc that imports what the ROM's does counts as the
ROM's.

## Sony's disc files: a seek from the end goes the wrong way, and a write is printed

*Watched, 2026-12-13,* in the emulator under BIOS 1.10 and 1.60 (`scripts/disc-test`): on an
open file of `cdrom0:`, a seek of -4 from the end of a file of 31 bytes answers 35, and a
read there gets nothing; a write's bytes come out on the IOP's console and the write answers
their count; a file opens whatever it's opened for; and the device's number isn't looked at.
Tabula's does all four ([iop/cdrom.md](iop/cdrom.md)).

## A test disc as long as a DVD had no files under Sony's BIOS

*Watched, 2026-12-13,* in the emulator under BIOS 1.10: the same ISO 9660 image, made
600,000 sectors long so the emulator's drive takes it for a DVD, gave -1 for every name,
and at its own length, a CD's, gave every file. Not looked into: it's either what the BIOS
asks of a DVD beyond its length or the emulator's drive, and games on DVDs start there.

## A disc's program started by Sony's BIOS 1.60 can't print through the file service as PS2SDK's library asks

*Watched, 2026-12-13,* in the emulator: a program built with PS2SDK and started from a disc
by BIOS 1.60, as a game is, wrote twelve bytes to the console through the file service, and
the first eight came out and 0 was answered; lines printed that way were cut short or lost.
The same program started in OSDSYS's place prints whole lines. Opens and reads of the disc
worked both ways. Not looked into: the modules the BIOS starts for a disc's program aren't
the ones it starts for its own (`rom0:EELOADCNF` names others for two of them), and games
restart the IOP with their own before they print. `tests/boot/program.c` prints on the EE's
serial port for that reason.

## Sony's restart takes an image's module only at a version no lower than the ROM's

*Watched, 2026-12-13,* in the emulator under BIOS 1.10 and 1.60 (`scripts/restart-test`): a
module in a restart's image under a name of the ROM's boot list was started in the ROM's
place when the image's `EXTINFO` gave it the ROM's version or a higher one, and passed over
with nothing said when it gave a lower one, a date alone, or nothing, unless the ROM's own
has no version. A module started this way gets no arguments, not its name either. And an
image that isn't on the disc stops the IOP for good, with no message
([iop/restart.md](iop/restart.md)).

## Two of Deci2Call's numbers stop Sony's kernel

*Watched, 2026-12-13,* in the emulator under BIOS 1.10: system call 124 asked to receive or
to send, numbers 5 and 6, outside a handler, never came back, and the probe that asked
never finished. The other numbers answer ([ee-kernel/deci2.md](ee-kernel/deci2.md)). A
probe of this call isn't for a console without those two left out.

## A game talks to the ROM's drive servers before it brings its own

*Watched, 2026-12-13,* on the link in the emulator under BIOS 1.60: the census's first game
binds the ROM's drive servers and makes two calls before it restarts the IOP with its
image, and asks eighteen times for a server the ROM's haven't got. So a BIOS has to answer
the drive's servers a little even for a game that replaces them. Sony's own loader was also
seen to ask for the game's program to be loaded twice.

## An event flag's wait answers with every bit, and its clear clears every bit

*Watched, 2026-12-13,* in the emulator under BIOS 1.10 ([iop/interrupts.md](iop/interrupts.md)).
A wait or poll for one bit answers with all that's set, and asked to clear it clears all of
them, not the bit asked for. ClearEventFlag keeps the bits it's given and drops the rest,
so its argument is the opposite of what its name suggests. Two more of the same kind:
DisableIntr of a line that wasn't let through writes its error, -103, where the line's
number would go; and the IOP puts one of the EE's flags down by "setting" it.

## The emulator takes every write on the IOP for the console's

*Seen, 2026-12-13,* watching a module's device under BIOS 1.10
([iop/devices.md](iop/devices.md)): a write of ten bytes to a file of the module's own
device showed up on the emulator's console, ten zero bytes, and the next line the module
printed was joined to them and lost to the test. Project Emotion's console capture takes
what any `write` on the IOP is given, whichever file it's for. The watch writes no bytes
because of it, and a line printed from inside a device's write was lost the same way. It's
the emulator's, not Sony's: recorded there too.

## Sony's IOP gives modules plain addresses, and its modules pass them on as they are

*Watched, 2026-12-13,* in the emulator under BIOS 1.10 ([iop/memory.md](iop/memory.md)): a
module's memory, its code and its stack are under 0x80000000. Tabula's core lent the
kernel's addresses, 0x80020000 up, and nothing of its own minded. Sony's SIFCMD did: it
writes its buffer's address for the EE as it has it, the game put that in a DMA tag, and
with the top bit set nothing crossed the link. Three more things Sony's modules take for
granted, each found by the census's first game standing still: the system's flag starts
with bits that say nothing has started yet ([iop/restart.md](iop/restart.md)); a line's
number may come with 0x200 added ([iop/interrupts.md](iop/interrupts.md)); and the link's
way in is open before any SIFCMD starts.

## The first game runs on Tabula, and what it asked that no test had

*Seen, 2026-12-13,* in the emulator: the Tekken Tag Tournament demo starts from its disc on
Tabula's image, restarts the IOP with its own image of modules, loads its six drivers, and
plays its demonstration's fight ([milestone-3.md](history/milestone-3.md)). Its own SIFCMD,
CDVDMAN, CDVDFSV, FILEIO, pad, card and sound modules are Sony's, from its disc, running on
Tabula's IOP core and talking to Tabula's EE kernel.

Every suite passed before it ran, and it still found things none of them had asked: plain
addresses for modules; the system's flag; a line's number with bits added; and in the EE's
kernel that an interrupt handler runs with the `$gp` it was added under
([ee-kernel/interrupts.md](ee-kernel/interrupts.md)), which a probe then showed in four
answers. Each was watched under Sony's BIOS before it was written.

## The IOP's start hands LOADCORE a list of files, and SYSMEM says where LOADCORE goes

*Watched, 2026-12-13* ([iop/corestart.md](iop/corestart.md)): a module of ours in SYSMEM's
place is started with the size of memory, and what it answers is the address the next
module is loaded at. One in LOADCORE's place is handed a record with the address of 29
addresses, each a module's file in the ROM or copied into memory from the image. So an
image's LOADCORE loads the ROM's remaining modules itself, as files: with nine of the ten
games, what Tabula keeps has to be module files, and most of its core isn't run at all.

## A thread's switch carries its answer and the interrupts' switch with it

*Watched, 2026-12-13* ([iop/corestart.md](iop/corestart.md), [iop/pieces.md](iop/pieces.md)):
Tabula's interrupt manager, built as a module file, stands in for Sony's inside Sony's
BIOS, and all fifteen module tests print what they print over Sony's. Two things between
the interrupt manager and a thread manager had to be found first. The system call that
asks for a switch keeps its caller's first two arguments as the two answer registers and
its third as word 36 of what's kept, and word 36 is the interrupt controller's switch,
put back when what's kept is gone on with. So a thread manager says, as it switches away,
what the call will answer and whether interrupts will be on when the thread goes on.

**The first tries looked like a dead IOP and were a silent one.** The emulator reads
Sony's console at fixed places in Sony's modules; a piece of another size moves every
module after it, and nothing shows. A control run, the same restart standing in for
nothing, is what told the two apart, and it's now what such a test is held against.

## A game with its own core runs on eleven small module files

*Seen, 2026-12-13* ([iop/pieces.md](iop/pieces.md)): Okami's own LOADCORE loads its sixteen
modules and, for the names its image leaves out, Tabula's module files from the ROM, and
the game runs to its opening as it does under Sony's BIOS. It asked for nothing under
REBOOT's name or SIFINIT's, which have no file yet.

**One fault was the core's own, and no suite had found it.** The DMA controllers raise
their line once, when the first channel's flag goes up. The core answered the flags it
found and went back; a flag that went up meanwhile stayed up, the line stayed raised,
and no DMA interrupt came again. Tabula's own drivers never had two channels finishing
that close together. The game's did, at its pad module's first call.

## A program's link library trusts three words the kernel keeps past the program

*2026-12-13.* The kernel keeps numbered words for the link that a program's library reads
and writes, and they outlast LoadExecPS2: the address the IOP takes packets at, the EE's,
and a mark that commands were started. A library that finds the first one set sends its
packets there without asking the IOP. Sony's loader writes them for the IOP it has just
restarted; given marks just before LoadExecPS2, it never got a program started at all.
Tabula's loader left them alone, which nothing showed until a game started a second
program from under its own IOP modules, whose address isn't the ROM's
([ee-kernel/loadexec.md](ee-kernel/loadexec.md)).

## Two games' images bring a LOADCORE and no SYSMEM

*2026-12-13.* So the ROM's SYSMEM has to be a file an image's LOADCORE can stand on, and
what LOADCORE finds in it as it starts was watched: one block taken, from 0 to 0x1500, and
everything else free, its own memory too ([iop/memory.md](iop/memory.md)).

## A restart asked under a game's own core comes to the ROM's REBOOT file

*2026-12-13.* When a game that has replaced the IOP's core starts another program, the
loader's request to restart the IOP arrives at the game's modules, where nothing of
Tabula's core is left to hear it. The boot list's REBOOT is the one name whose file is
there to answer ([iop/restart.md](iop/restart.md)).

## A probe that replaces a system call spoils the next probe that makes it

*2026-12-14.* On the console, `alarm` run after `setsyscall` gave 16 of its 26 answers:
`setsyscall` leaves calls 253 and 254 replaced, 254 is ReleaseAlarm, and what SetSyscall
is given outlasts the program. Alone on a fresh kernel it gives its 22. The same count had
come once before and been put down to the kernel ([console.md](console.md)). A probe's
record holds only for a kernel nothing has replaced a call of.

## The alarms' four call numbers mean different calls in different libraries

*2026-12-14.* An eleventh disc, the Final Fantasy XII demo, stopped Tabula's kernel with
an exception in a handler, at an address in the program's unset data. Its library has
ReleaseAlarm at call 253, where PS2SDK's has it at 254 and its SetAlarm for a handler at
-253. Under Sony's kernel each library answers its own numbers with its own code, so no
kernel had to know; under one that says it has alarms, both leave their code out and go
on calling. Tabula answered every release as a set, with a function from whatever the
registers held. Gran Turismo 4 makes the same call three times and had got away with it.
The number's sign tells the two apart, and Tabula goes by it
([ee-kernel/alarms.md](ee-kernel/alarms.md)).

With that the demo does on Tabula what it does under BIOS 1.60 in the emulator: the same
nine files read, the same servers bound, the same requests in the same proportions, and
no picture in three minutes under either. That it shows nothing is the emulator's to find
out, not a BIOS's.

## Ending a thread that's ready and hasn't run stops Sony's IOP later

*Watched, 2026-12-14, BIOS 1.10 in the emulator.* A module's start made a thread of
lower priority than its own, started it, and called TerminateThread on it before it had
run. The call returned 0 and the thread read as dormant. Everything the start did after
that worked, and once it had returned the IOP answered nothing more: the EE's wait for
the load never ended. With that one call left out the same module loads and returns. A
thread ended while it waits, on a message box or a semaphore, does no such harm.

Tabula's ends such a thread and goes on, which is chosen: there's nothing in what Sony's
does there to be held to. The test of these calls leaves the case out
(`tests/modules/boxes`).

## The ROM's thread library hasn't got ExitDeleteThread

*Watched, 2026-12-14, BIOS 1.10 and 1.60.* The call returns -1 and the thread goes on. A
module written for a later library, as PS2SDK's network stack is, gets that from the ROM,
and its thread ends by returning. Tabula answers the same.


## Taking a remote-call queue away returns something that's neither the queue nor nothing

*Watched, 2026-12-14, BIOS 1.10 and 1.60.* sceSifRemoveRpcQueue returns nothing for a
queue that isn't there. For one that is, PS2SDK's header says it returns the queue; Sony's
returned a value that was not the queue, not nothing, and not the module's other queue,
even when the module had only the one. What it is wasn't identified, and nothing of the
monitor's reads it. Tabula returns a queue (`tests/modules/client`).

## A bind to a server the EE hasn't got returns 0, as a bind that found one does

*Watched, 2026-12-14, BIOS 1.10 and 1.60.* The IOP's sceSifBindRpc returns 0 either way;
the only sign is that the client's record has no server in it. Registering a library
that's registered already, and releasing one that isn't, both return -1.

## A module's exception handler is entered with all but two registers as they were

*Watched, 2026-12-14, BIOS 1.10 and 1.60.* Sony's IOP keeps register 1, where it trapped,
Status, the cause and register 26 in five words of low memory from 0x400, and enters the
handler with register 26 holding the handler's own address and everything else untouched,
on the stack of what was running. A handler passes an exception on by jumping to the next
one's code, whose address the manager wrote in its record. Sony's own handlers of
interrupts and system calls are in the same lists at priority 2, so a module's handler at
a lower number sees every system call the thread library makes
([iop/excepman.md](iop/excepman.md)).

Tabula's first try put a module's handlers before its own for every exception, and
PS2SDK's trap module, which asks for system calls too, reported the core's own thread
switch as a fault.

## A count of what's missing took a library's name for its functions

*2026-12-14.* The count of what ps2mcp's six modules import and Tabula's core lacks came
to 36. It was 38: the core had `excepman` by name, with no functions, and the count looked
no further than the name. Loading the modules found the two. `scripts/missing-imports` now makes it
from the built files, a module's import tables against the core's export tables, function
by function.

## After a hand-over the EE still sends its commands to the old IOP's address

*Seen in the emulator, 2026-12-15, BIOS 1.10 and 1.60.* An IOP tells the EE where it takes
commands by a register of the link, and a program's library reads that once, when it
starts the link. So when Tabula's core is put in Sony's place without the EE being told,
the EE's next command, the very request to restart, is sent to where Sony's SIFCMD took
them: 0x00019600 under both versions, which is inside the core's own 120 KB. The first try
had the core look in its own buffer, find nothing, and say it had no answer to command 0.

The core's buffer for commands is now at that address, by its link script, so it's the
same place before and after. A hand-over from an IOP that takes them elsewhere is taken
only if the place is in what the core lends, and refused by the module otherwise
([iop-handover.md](history/iop-handover.md)).

## Sony's UDNL takes an image from any device, when it's loaded as a module

*Watched, 2026-12-15, BIOS 1.10 and 1.60, after Naomi said so.* The day before, a restart
asked by the link's command with a text naming an image on a module's own device never
opened the device, and the conclusion written was that an image can only come from the
ROM or the drive. That holds for the command: its names are opened by the IOP that
starts. But a program can have the running IOP load `rom0:UDNL` as a module with the
image's name as its argument, and then UDNL opens the image on the IOP that's there, a
module's device included, and restarts with it. The conclusion was wider than what had
been watched: one way of asking was tried and taken for all of them
([console-iop.md](history/console-iop.md)).

## A game's own IOP image takes a module from the EE's memory without the patch

*Watched, 2026-12-15, BIOS 1.10, ten games' images.* Sony's ROM refuses the loading
service's call 6 until PS2SDK's patch is made, and it was taken that games' IOPs would too.
Nine of the ten images, IOPRP234 to 310, take the call as they are; only the oldest,
IOPRP165, refuses it, and takes it after the patch. And after a game's image PS2SDK's
`printf` on the EE never returned, where after the ROM's own restart it does
(ps2mcp's `docs/game-iop.md`, where the measurement now lives).

## A CD's program took twice as long to load, a sector at a time

*Watched, 2026-12-15.* The first longer comparison of games counted the disc's files as
each was first read, with times from the read of the game's own program, and two games on
CDs came 0.75 s late to their second file on Tabula where a game on a DVD came 0.1 s late.
Three things, each seen in the emulator's log of the drive's registers: Tabula's loader
read the program 2,048 bytes at a time from where a part happened to start, which the
disc's layer turned into 1,962 reads of one sector, where Sony's sent 359 reads of eight;
it told the drive a DVD's speed, 0x83, where Sony's tells it 0x85 for a CD; and it read
the volume's sector and the folders again for every open. With all three changed the
program loads in 0.78 s to Sony's 0.64 s ([iop/cdrom.md](iop/cdrom.md),
[iop/cdvdman.md](iop/cdvdman.md)). A picture taken so many seconds after the disc's
`SYSTEM.CNF` had hidden it: Sony's shows its own screens in between, so the two runs were
never at the same place.

## The play history's entry is drawn by lot, and a run that read the wrong card

*2026-12-16,* Sony's history file on the memory card ([osdsys.md](osdsys.md)).

- A game's entry was at 15 of 21, which looked like a rule on its name. **Ten games all
  went to 15,** and with entries filled beforehand the place moved: it's the empty entry
  at a number's remainder by how many are empty. Filling the file by hand found it in two
  batches; more games alone would never have.
- **Eight runs said "nothing changes" and were wrong.** A script run from the terminal's
  input had no folder of its own, so its cards' paths were relative, the emulator started
  elsewhere made new cards there, and the script read the ones it had written itself. A
  case whose answer was already known, run beside the others, showed it. Paths given to
  another program are made absolute first.

## A saved game that's never the same twice

*2026-12-16,* Gran Turismo 4's card after a run ([games.md](games.md)).

- Two of its five saved files differed from Sony's run in nearly every byte, which looked
  like a fault of Tabula's. **Under Sony's BIOS alone, one press made a frame later
  changes them as much,** in the same second of the drive's clock.
- So the comparison of cards says whether a game wrote, which files and how large. It
  can't say whether such a file is right. The check that could was to move Sony's own run
  a little and see what that did, before looking for a cause on Tabula's side.

## A piece that was only a name, found by a check not run

*2026-12-15,* `scripts/pieces-test`, run for the first time since two module tests were
added ([iop/pieces.md](iop/pieces.md)).

- **The exception manager was written in the core and not in its module file.** The file
  a game's own LOADCORE loads was still a library with no calls, and the page said
  "written". A module that registered a handler there stopped the IOP. No census game
  does, so nine games ran on it.
- **The interrupt manager's piece took the processor's vector for itself.** Now it
  registers with the exception manager as Sony's was watched to, at priority 2, and the
  same piece runs over Sony's EXCEPMAN or Tabula's.
- The other failure was the test's own build: a loader that wanted a library the pieces'
  form didn't link.
- `pieces-test` isn't part of `make whole`, because it needs a BIOS of Sony's. That's how
  it went stale.

## A freed cluster keeps its link, and the core is full

*2026-12-15,* writing the memory card's files ([iop/card.md](iop/card.md)).

- **Sony's frees a cluster by clearing one bit.** The entry keeps the number of the
  cluster that came next, so a card that's had files deleted has free entries that aren't
  the "free" value, and Sony's counts them free. Tabula's count, held to seven cards made
  by hand, had been wrong for any card with a deleted file: none of the seven had one.
- **Tabula's card, after sixty calls, is Sony's card byte for byte** but for the seconds
  in the times, the backup block included. Expected was a card that read the same; the
  rules watched (lowest free cluster, first empty entry, whole blocks rewritten) turned
  out to be all there is to it.
- **The IOP's core had 3 KB left** under the address where commands arrive. The card's
  files didn't fit, so they're a module of their own in the ROM, which is where Sony's
  has them too.
- A time field written four bytes wide where it's two ran over the next field, the file's
  first cluster, and every file started in cluster 0. Found by a print, not by reading.

## A game tells how quick the kernel's calls are, by counting its own idling

*2026-12-15.* Shadow of the Colossus made a read of its disc twice on Tabula and never
under Sony's. The drive, the modules and the sound were the same on both. What differed
was when the game asked the time of day: every 5.3 s on Tabula and every 6.0 s under
Sony's, because it asks after so many turns of a loop of three kernel calls and Tabula's
take less time. Asked in the middle of a read, the game makes the read again. Slowing two
of Tabula's calls by 31 instructions each put it right. Expected was something Tabula
answered wrongly; it answers rightly, sooner ([games.md](games.md)).

## Corrected: Sony's doesn't read a DVD's program twice

*2026-12-15, the same day as the entry below, which is wrong and kept for what it shows.*
With a log of each run of sectors read, the second of Sony's lead turned out to be the
clock's: Sony's first program reads the start of the disc's program before it asks for
the load, with the IOP's restart in between, and the comparison counted from that first
read. Sony's reads the file once, the whole of it. Twice the reads of Tabula's was Tabula
reading only the parts that are loaded, half of that file. Naomi asked whether the
difference might be something skipped at the start, not the loading, and it was. The
entry below took a count of commands for an account of what they were for, with one way
of counting ([games.md](games.md)).

## Sony's reads a DVD's program twice over, and Tabula's start is a second sooner (wrong: see above)

*Watched, 2026-12-15, BIOS 1.60, one game.* With a CD's program loading as fast as Sony's,
programs on DVDs turned out to start about a second sooner on Tabula than under Sony's.
The emulator's log of the drive's registers has why: Sony's reads the first of the
program's file, sends the drive the command that reads a disc's key, and reads the file
through with the DVD's own read command, twice the sectors a plain read of the file takes.
For a CD's program it did neither. Tabula has no cryptography and reads the file once, so
this difference stays, and a game can't see it: its program isn't running yet
([games.md](games.md)). Before the CD's fix the two had been the same to a tenth of a
second on a DVD, which was Tabula's slow reading cancelling what it leaves out.

## The card's second protocol, and what a full card keeps

*Watched, 2026-12-16, BIOS 1.10 and 1.60 in the emulator* ([iop/card.md](iop/card.md)).

- **Sony's goes on writing the card after it has answered.** A run stopped as soon as the
  program printed its line kept a card caught mid-write: a table of clusters whose block
  was erased and not yet written back, read as every cluster being a file's last. The
  watch now waits two seconds before and after the line it stops on. The earlier record
  wasn't hurt by it: that run ends in a sleep.
- **A write that runs out of room leaves more written than the file says.** The piece of
  8,192 bytes that doesn't fit is written as far as there are clusters, the clusters stay
  the file's, and the length stops at the piece before. Expected was a short count; the
  answer is -3 and the file is closed.
- **Renaming is a flag of the call that sets an entry's times,** not a call of its own, and
  the older protocol takes the flag, answers 0 and renames nothing.
- **Two answers that say a name isn't there aren't errors by their sign:** 1 and 2, from the
  call that sets what an entry says.
- **The newer protocol's answer to "what's there" carries whatever was on the module's
  stack** in most of its 192 bytes. The word that looked like "formatted", the third, isn't:
  it was 1 for an empty slot. The one a program's library reads is at 0x90.
- **The newer modules won't format or unformat a card twice running:** -14 until the card
  has been asked about again. The older ones will.

## The BIOS 1.10 image the records were made under had a modchip's bytes in it

*Found, 2026-12-17.* The 1.10 image used here until now was read from the console with
its modchip, a Crystal Chip, in place, and held the chip's code: 686 bytes in six of the
ROM's files, `OSDSYS`, `CDVDMAN`, `XCDVDMAN`, `SECRMAN`, `MODLOAD` and `UDNL`. Project
Emotion's `docs/discoveries.md` has how it was found and shown: Sony's first program never
ran under that image, and a second 1.10 image, without the bytes, does.

- **What was watched under 1.10 was watched under the chip's image.** That's the card's
  records, the pieces, and the hand-over tests' Sony side. None of it entered the first
  program.
- **Checked against the clean image, 2026-12-17:** the card's records hold whole, 128 and
  994 lines and 172 and 757 pages as watched, and `make handover`, `startstate`, `reboot`,
  `iophandover` and `scripts/image-test` pass under it.
- **The scripts name the clean image now,** `ps2-0110a-20000727.bin`. The console itself
  still runs with its chip: what's measured there is the chip's console's.

## Sony's kernel doesn't keep the registers a call's arguments come in

*Seen in the emulator, 2026-12-17,* under BIOS 1.60. A test program made a kernel call
with the `syscall` instruction written in line in C, and never printed its next line: it
had stopped inside the kernel. The compiler had kept an address in `a3` across the call,
since nothing in the C said the call changes it, and read memory through it afterwards.
That Sony's kernel gave `a3` back changed is the reading that fits; the register wasn't
looked at.
Making the call a function of its own in C didn't help: the compiler saw into it and went
on counting on `a3`. Written as a routine in assembly, as a library's calls are, it
worked.

Tabula's kernel gives every register back but the result's, so the same code had always
worked on it, and `eeload/link.h` makes its calls in line. That's sound only for programs
that run on Tabula's kernel alone, which EELOAD and OSDSYS are. A probe or a test that
also runs under Sony's has to call through assembly.

## Handing the kernel the settings makes every program ask for a call Tabula hadn't got

*Seen in the emulator, 2026-12-17.* Once Tabula's first program handed the kernel the
settings' word as Sony's makes it, the first disc program started stopped the kernel: it
asked for call 0x6F, which wasn't there. PS2SDK's start-up code reads the settings' word,
and when its bits 13 to 15 aren't 0 it asks for more settings by a second pair of calls,
0x6E and 0x6F. With the word left at 0, as it had been, no program had asked. The pair
was watched under Sony's and written ([ee-kernel/start.md](ee-kernel/start.md)).

It says something of the census too: its games ran on Tabula with a settings' word of 0,
which Sony's never hands a game. `scripts/game-test` and `scripts/save-test` now give
Tabula the same settings as Sony's.

## The hand-over had no room for the screens, and two checks were still on the old image

*Seen in the emulator, 2026-12-17.* Two things came out of pointing `scripts/probe` and
`scripts/reboot-test` at the BIOS 1.10 image that has no modchip's bytes in it. They'd
been left choosing an image by a pattern in its name, which only the old one fits, so
`make handover`, `make startstate` and `make reboot` had gone on running under the old
image after the other checks were moved.

- **The hand-over stopped before the kernel, under either image.** The program that puts
  Tabula's kernel in Sony's place copies the image's files to just above the kernel, and
  stops if they'd reach 0x80074000, where programs' libraries write. There are 192,512
  bytes of room. The image had been 171,360 bytes; the first program's screens, its
  controller module and the settings took it to 195,136. Nothing had said so, since the
  hand-over's checks aren't part of `make whole`.

  The hand-over now carries the image without what only the emulator's image uses: the
  cards' module, the controller module, and the first program's history and screens, none
  of which runs where the IOP was running first. That's 138,608 bytes, and it's what an
  image made for a console has.
- **The first program built without the history hadn't compiled** since the settings were
  added: a function only the screens use was left in it. Only the hand-over builds that
  form, so that went unseen too.
- **Under the clean image the console's IOP starts more than twice in the reboot's
  check.** After the reboot Sony's first program goes on, as it doesn't in the old image,
  and starts the IOP again itself. The check counted exactly two and now counts at least
  two.

`make handover`, `make startstate` and `make reboot` pass under the clean image.

## A game's steps had worked by chance, and a save test failed when the start got longer

*Seen in the emulator, 2026-12-17.* With the first program's screens in the image,
`scripts/save-test` stopped making Sega Genesis Collection's save on Tabula: the game sat
at "Press START button" and the presses that follow went nowhere.

Nothing was wrong with the game or with Tabula. The game's steps, which are Project
Emotion's, press cross to skip its attract video and then wait for "the next read of the
video's file" before pressing at the title. The video is already playing when the press
comes, so the only read left to hear is another piece of it, if one happens to be read
between the press and the video stopping. Whether one is depends on where the press falls
among the pieces. Swept from 1.7 to 4 s, three waits in ten missed on Tabula and two on
Sony's, with no order to them. The first program is 24 KB where it was 3 and reads the
console's settings, so a game starts a field later, and that moved the press from a wait
that happened to work to one that didn't.

**What I got wrong first.** I took it for an edge: the press falling on the very frame the
title starts to take one. That fit the first three things seen (it passed at the commit
before, passed with the plain first program, and the two runs' steps were a field apart),
and giving the step more time in the save test made it pass. It passed by landing on
another wait that happened to work. Moving the step to 2 s in the game's own steps then
failed on Sony's instead, and the sweep showed there was no edge at all.

The step that follows now waits for the file the press itself makes the game read, in
Project Emotion's `scripts/games.toml`. With that, every wait swept reached the game on
both.

## A quick press could be lost while the screens asked both cards

*Seen in the emulator, 2026-12-17.* Tabula's screens asked both card slots what's there,
one after the other, four times a second, and read the controller between. Asking a slot
with a card in it took most of a tenth of a second, and the controller wasn't read
meanwhile. With a card in each slot that's a gap of between 0.15 and 0.2 s, four times a
second: a press of 0.15 s that began just as the cards were asked was gone before the
controller was read again. A press of 0.2 s was seen; with one card, so was one of 0.15.

Nothing had shown it, because the screens' test pressed at whole seconds from the start,
which happened to fall outside the gap. It came out when the test's presses were made to
follow the screens' own lines, 0.3 s after each: the copy's cases, the only ones with two
cards, lost their first press every time.

The screens now ask one slot each quarter second, turn about, so the controller is read
at least every tenth of a second or so and each slot is asked twice a second. Sony's asks
each about four times a second; how it keeps reading the controller meanwhile wasn't
looked into.

The same lesson as the game's step the same day: a test whose presses come at fixed times
tests those times.

## What made the checks against Sony's slow, and what didn't help

*Measured, 2026-12-17,* on the host the checks run on, sixteen processors. `make sony` took
about 50 minutes, its eight checks one after another.

- **Running more at once gains little: the machine is the bound.** Sixteen starts of a
  game under Sony's BIOS, 30 s of the guest's time each, took 153 s five at a time, 140 s
  eight at a time and 134 s all at once. An emulator keeps several threads busy, so a few
  of them fill the machine. On one thread each (`--one-thread`) the sixteen took 107 s and
  left the same cards: a fifth better, not taken up. With every check and every case
  started together, some sixty emulators, the load passed 200 and nothing moved. The eight
  checks at once with nothing kept took 36 minutes.
- **Not running what hasn't changed is what gains.** With each run of the emulator kept
  under everything it was given (`scripts/kept-run`), the eight checks took 68 s with
  nothing changed, all of it the pieces' check, which isn't kept; and 11 minutes after a
  change to Tabula's first program, when Tabula's half of each check is made again and
  Sony's isn't.
- **Runs that share a file they write can't be started as others end.** The play
  history's check starts a game 38 times under Sony's, and every run was given the one
  file of the console's settings in Project Emotion's `build/checks`, which the emulator
  writes back as it ends. All started together that had done no harm. Started as places
  came free, one run read the file while another was writing it, found it empty, and
  wrote it back empty: the shared file was left with nothing in it. It was put back from
  a copy with the same sum. Each run now has a copy of its own, in that check and in the
  save test, and a kept run's files are put back whole.

## A copy over a save deleted the save before asking whether the new one fits

*Found by reading, 2026-12-17.* Tabula's copy asked whether the other card had room only
when the save wasn't there already. When it was, the save there was deleted and the copy
begun: one larger than the room left would have failed partway, with the save that was
there gone. The room is now counted first, the save there giving up its own, and nothing
is deleted unless the copy fits. No test had a save larger than the one it replaced, and
none has yet: the test has a copy over a save on a card with nothing free, which fits
exactly.

## Sony's clock goes round at the drive's ends, not the calendar's

*Watched, 2026-12-17.* The years in Sony's Clock Adjustment don't go from 2000 to 2099 as
shown. The drive keeps 2000 to 2099 in Japan's time, and the screen shows that through
the time zone, so with a zone behind Japan's the first moment is shown in 1999 and the
year's field goes from 1999 to 2099. A time past either end becomes that end exactly,
to the second, which is why a year stepped past 2098 shows 19:29:59 and keeps it on
the way back down. Tabula had kept the year from 2000 to 2099 as shown, and would have
set a drive's clock wrongly at the ends: found only by holding the button down.

## Sony's kernel stops at an interrupt that has no handler

*Watched, 2026-12-28.* A probe enabled the interrupt for the vertical blank's end before
adding a handler for it. BIOS 2.00 in the emulator printed `# INTC(3) Handler does not
exist.` at the next one and went no further: nothing more ran. So EnableIntc before
AddIntcHandler is a way to stop a console, and a probe adds its handler first
(`probes/iforms.c`).

The same day a probe stopped under both kernels before its first answer. The C library's
`errno` had been put right after the probe's own text of 25 bytes, at an odd address,
and its first use was a store to a word there. The text is in 32 bytes now
(`probes/tty.c`).

## A thread's form of a call, made from a handler, stops Sony's kernel

*Watched, 2026-12-29.* A probe made CancelWakeupThread, 0x35, from its handler for the
vertical blank, where the form for a handler is iCancelWakeupThread, -0x36. BIOS 2.00 in
the emulator went no further and printed nothing; the same call from a thread was
answered. Tabula's kernel answered both, and had no -0x36 at all until the probe asked for
it. So a probe that asks from a handler asks by the handler's forms only, on a console
above all (`probes/iforms.c`).

Finding which call it was took an hour it needn't have: `scripts/probe` ran the program
as last built, so each version of the probe tried was the first one again. A record run
builds the probe first now.


## A line counted as the loader's was a tinted picture

*Measured, 2026-12-29,* on the SCPH-70011, and seen by Naomi on its component cable: the
picture was tinted purple all the while Tabula's kernel had the EE.

`vparam` asks GetGsVParam as the program starts. Sony's kernel there answers 133, whose
lowest bit is the video output's number, 1 for a component cable's signal
([ee-kernel/display.md](ee-kernel/display.md#setgsvparam-and-getgsvparam)). Tabula's
answered 132 on both days it was handed that console. The record lists the line among
those that say what ran before the probe and not what the kernel does, so both runs
counted it as the loader's and passed. It was the kernel's: the hand-over gave it nothing
of the number, it started with 0, and every SetGsCrt after sent the cable red, green and
blue.

The hand-over asks Sony's kernel for the number now and Tabula's keeps it
(`console/takeover.c`, `ee/display.c`); `vparam` answers 133 there.

What it's worth beyond the fix: **a line set aside as the loader's can still be a fault
of the kernel's,** when the kernel is the one that should have carried it. The other
lines set aside on that console are in [console.md](console.md), and haven't been gone
through again for this.

## One program that makes every call found what a family's probe hadn't asked

*Watched, 2026-12-30,* in the emulator under BIOS 2.00. `probes/calls.c` makes 62 of the
kernel's calls one after another and notes what each answers, to be compared between
Sony's and Tabula's. Its alarm was set for 60000 lines, for no reason but that it mustn't
ring. Released, Sony's answered 5555 and Tabula's -59965.

`probes/alarm.c`, measured on a console, sets its alarm for 2000 lines with the timer's
count at 34139, and the answer there, 32139, is the count less the time whichever way
it's reckoned. With the time more than the count the two part: Sony's answer is a number
of 16 bits and goes round, and Tabula's went below 0
([ee-kernel/alarms.md](ee-kernel/alarms.md)). Tabula's goes round now.

Two things on the way. The first try at the program made the release by 253, which is a
game's library's number for it and PS2SDK's for setting an alarm from a handler: under
Sony's that set a second alarm and answered its number, which looked like a difference
of the kernel's for a quarter of an hour. And a breadth of calls with ordinary arguments
chosen without thought found, on its first day, a case that a probe written with care
for its family had no reason to ask.

## Sony's kernel answers one call without looking in its own table

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator. The kernel's table of calls, read
for [the list of every number](ee-kernel/calls.md), has behind Deci2Call the function it
gives numbers it knows nothing of. Every game of the census makes that call and gets an
answer. A function of a program's own put in the table for it with SetSyscall is never
called: the kernel takes 0x7C before the table
(`experiments/2026-12-30/calltable/around.c`).

So a list made from the table alone was one short, and said of a call that all ten games
make that Sony's has nothing there. What caught it was that the list and a probe's record
disagreed, and the record was the one watched.

## Two calls on threads that Sony's kernel answers and doesn't do

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator, by `probes/thread4.c`
([ee-kernel/threads.md](ee-kernel/threads.md)). DisableDispatchThread and
EnableDispatchThread each answer 1, and between them a thread woken above the caller
takes over as it would have. And ReleaseWaitThread of a thread that isn't waiting, ready
or suspended or never started, answers that thread's number as though it had worked, and
leaves the thread alone. A program that reads either answer as "done" is told so by
Sony's, and Tabula's says the same.

## Some of Sony's calls answer with whatever a register held

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator ([ee-kernel/small.md](ee-kernel/small.md)).
PSMode gives `$v0` back as the caller had it. SetGsHParam returned a number that looked
like an address. GetCop0 of a register the processor hasn't got returned the length of the
line the probe had just printed, and of a number past 31 it returned 38, then 0, then -1,
and for 64 never came back. A probe that makes such a call with `$v0` at 0 by chance records
"returns 0" and is wrong: it was the every-call probe, which fills every register with a
pattern before each call, that showed PSMode's answer for what it is.

## A program can take the kernel's interrupts away, and can't give them back

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator ([ee-kernel/interrupts.md](ee-kernel/interrupts.md)).
SetVInterruptHandler with line 2 puts a function of the program's in place of the kernel's
handling of every interrupt, and with line 3 of every DMA channel's: handlers added in the
ordinary way are called no more. The call doesn't say what was there before, and giving 0
stops the machine at the next interrupt. A probe of it can't print through the IOP
afterwards, so `probes/timer.c` asks it last and prints by the EE's serial port.

Beside it: the four calls that turn one handler on and off take a handler's number, not an
interrupt's, the numbers are one set for interrupts and DMA channels, and the call named
for one kind works on the other's.

## Four calls named for event flags count things, and Sony's own alarms don't work

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator. PS2SDK's list names calls 0x50 to
0x53 CreateEventFlag, DeleteEventFlag, SetEventFlag and iSetEventFlag. Given anything at
all, each returned the same small number: 3, 18, 0 and 2. Asked again after one change of
the kernel's state and another, the first went up with a thread made, the second with a
semaphore, the fourth with a handler and the third with an alarm of the kernel's own: they
count what's in use ([ee-kernel/small.md](ee-kernel/small.md)). A name in a list of calls
is somebody's reading of a number, and no more.

The kernel's own alarms, 0x18 and 0x19, turned out to be why every library brings its
own: in a program that starts the ordinary way one stops the machine when it comes due,
and with no library in the way it never rings ([ee-kernel/alarms.md](ee-kernel/alarms.md)).
They were the first calls left out of Tabula on purpose. Since later that day Tabula
answers them with alarms that work, its own choice: Naomi's decision.

## The last of Sony's calls: selectors, one bit for two VIFs, and a call that zeroes Config

*Watched, 2026-12-30,* under BIOS 2.00 in the emulator, as the rest of the list was taken.

- **CpuConfig doesn't take a value for the Config register.** It takes a number from 0 to
  5 that turns one of three bits on or off, and 6 or more stopped the kernel
  ([ee-kernel/small.md](ee-kernel/small.md)).
- **After KSeg0, Config read 0,** whatever the call was given. That's left out of Tabula
  until a console says so.
- **ResetEE's bit 0x04 resets both VIFs** and its bit 0x20 nothing, and a reset of the
  data channels' controller keeps every channel's count
  ([ee-kernel/hardware.md](ee-kernel/hardware.md)).
- **ResumeIntrDispatch, made by a thread, stops the kernel,** and the kernel's own print
  prints nothing.
- **A probe that marks the link's own data channels stops Sony's kernel** before it has
  printed a line: the first draft of the ResetEE probe did.
- **Sony's kernel doesn't keep the FPU's registers across an interrupt's handler.** Every
  general register comes back in both halves; none of the FPU's does if the handler used
  them. And a handler that changes $s0 to $s7 stopped the kernel
  ([ee-kernel/interrupts.md](ee-kernel/interrupts.md)). Watched in the emulator.
- **Tabula rang an alarm of more than half the timer's round early,** with the next
  alarm to ring, whichever that was: it told a late alarm from one to come by 16 bits.
  Found reading the code for its speed; Sony's, watched, waits
  ([ee-kernel/alarms.md](ee-kernel/alarms.md)).
- **Under Sony's kernel the alarms' timer's line reads on whether an alarm is set or
  not.** Tabula turned it on and off, and the turning off was half of what an alarm
  cost it over Sony's.
- **ResetEE turns off the vertical blank's two interrupt lines, whatever it's given,**
  and returns which were on. Nothing had either on when it was first watched, so it read
  as a call that returns 0 and, given 0, does nothing. Found rehearsing `calls` under
  ps2mcp, which went deaf to `stop` after it; Tabula's does the same since
  ([ee-kernel/hardware.md](ee-kernel/hardware.md)).
- **A rehearsal can pass for the wrong reason.** `misc` raises the link's flag 14, which
  the EE can't put down and which ps2mcp reads as its own; every `stop` after it seemed
  answered. A probe is rehearsed alone now ([console.md](console.md)).
- **An interrupt took Tabula three times as long as Sony's,** 1,039 cycles against 329,
  all of it in keeping and putting back what nothing had touched
  ([ee-kernel/speed.md](ee-kernel/speed.md)).
