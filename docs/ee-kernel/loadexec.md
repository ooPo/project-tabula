# LoadExecPS2: starting a program from a file

What Sony's kernel does when a program asks it to start another from a file, and what
Tabula's does. LoadExecPS2 is system call 6: the file's name, the count of its arguments,
and the arguments. Every game in the census makes it twice on its way up
([census.md](../census.md)).

**State, 2026-12-13:** watched in the emulator, and built.

**Held by:** `make whole` (`scripts/loadexec-test`).

**KExit, call 4, and _ExecOSD, call 0x7B, are this with the console's own program for the
file.** *Watched, 2026-12-30,* under BIOS 2.00 in the emulator, as two more cases of the
same test: the first program makes the call by number, with nothing for arguments. Sony's
kernel said "Restart", the IOP was started again and its loader loaded `rom0:OSDSYS`, as
it does for a LoadExecPS2 of a file that isn't there. Tabula's kernel does the same, by
the same function. What _ExecOSD's arguments become wasn't looked at: Tabula's hands them
to the program as LoadExecPS2's are.

*Watched, 2026-12-12,* under the console's own BIOS 1.10, read out and run in Project
Emotion's emulator, and under 1.60 and 2.00, which agree in every line: `tests/loadexec/first.c`
leaves a module with a server on the IOP, a semaphore, a thread and three words in memory,
and asks for `second.c`'s program from `host:`, which says what it finds. Three cases at first: the
file is there, it isn't, and it's a second thread that asks, and more since. 57 lines in
`tests/loadexec/watched.txt`; `scripts/loadexec-test` runs it.

**Not measured, and it won't be this way.** On this console, with BIOS 1.10, a LoadExecPS2
from `host:` or `mc0:` was seen to leave a black, flickering screen that only the console's
button ends (Project Emotion's work, 2026-12-03): the restarted IOP has nothing that reads
either. What a console can be asked is in Open.

## What was found

**The new program's first argument is the file's name,** and the ones given follow it: five
given make six.

**The thread is the asker's,** by its number, the first program's first thread or another
of its threads, at priority 1 from a first priority of 0. Its stack is where a program's
start-up code puts one.

**Everything of the old program's is gone, its memory too.** Its semaphore and its other
thread answer as ones that don't exist. A word it left under where programs are, at
0xF0000, one above them, at 0x1800000, and one in the scratchpad all read as nothing.
ExecPS2 clears no memory ([exec.md](exec.md)): Sony's kernel says "Restart" for this one,
with "Initialize User Memory" among its steps, and "Restart Without Memory Clear" for that.

**The IOP is started again.** The module the first program loaded is gone and its server
isn't found; loaded again, it gets the number it had the first time. On the link, a command
0x80000003 goes to the IOP, 0x68 bytes: after the header a length, 0x18, a mode, 0, and the
text `rom0:UDNL rom0:EELOADCNF`. The IOP says "Get Reboot Request From EE", and its modules
start as at the reset.

**The file is loaded by the IOP,** after its restart, which says the name and "Loaded" on
its console, and the kernel then starts it as ExecPS2 does.

**A file that isn't there gives way to `rom0:OSDSYS`.** The IOP says it can't open the file,
is restarted a second time, and loads `rom0:OSDSYS`.

**A function given with SetSyscall is still the call's.** The first program gave call 0x70
a function at an address where the second program has a function of its own, and the
second's call 0x70 reached it: the kernel keeps the address through the change of
programs, and the memory it points into is the new program's.

**The link's numbered words outlast the program, and the loader writes three of them.**
The kernel keeps words a program's library reads and writes by SifGetReg and SifSetReg with
0x80000000 added to a number. Words 4 to 31, each given a mark by the first program,
all still have them in the second; word 3 reads 0, and a number past 31 reads 0. As the second starts, word 0 is the address the IOP takes
packets at now, word 1 is an address under the programs' memory, the loader's own, and
word 2, which a library sets when it has started commands, is 1. A program's library
trusts them: if word 0 isn't 0 it's where packets are sent. And so does Sony's loader:
with the three given marks just before LoadExecPS2, neither the second program nor
`rom0:OSDSYS` ever started.

**The first program of all is given its name too:** a program started in OSDSYS's place
finds one argument, `rom0:OSDSYS`.

## What Tabula does

The kernel's part is in `ee/thread.c`: it keeps the name and the arguments, ends the old
program as ExecPS2 does, clears memory from 0x80000 to its top and the scratchpad, puts back
the few instructions it keeps in programs' memory, and has the asking thread go on in
**EELOAD**, a file of the image's as it is of Sony's ROMs, loaded at 0xA0000 with the
arguments in the page under it.

EELOAD is a program of Tabula's own in user mode, `eeload/`, 2 KB:

1. It puts the IOP's flags down and sends the restart's command, with the text Sony's was
   watched to send, and waits for the IOP to say it has started.
2. It starts the link as a program's library does: where it takes commands, and then
   remote calls. And it writes the link's three words for the IOP that's just started:
   the IOP's address, its own, and 1. Before it did, a game that started a second program
   from under its own IOP modules sent the new program's packets to where the old IOP had
   taken them.
3. It binds the IOP's loading service, 0x80000006, and makes its call 1 with the file's
   name, which answers where the program starts and its `gp`.
4. It flushes the caches and calls ExecPS2 with what the kernel gave it.
5. If the IOP answers that it couldn't, it calls LoadExecPS2 for `rom0:OSDSYS`, and stops
   with a line on the serial port if that's the file that couldn't be loaded.

It has no interrupt handler and nothing of PS2SDK's: an answer is waited for by watching the
channel from the IOP stop. It speaks to the IOP only by the commands and the remote call a
program's library uses, so it doesn't know whose IOP it's talking to.

The IOP's part is in the core: **the restart** (`iop/main.c`) stops what could interrupt or
move memory and jumps to the ROM's reset, which copies the core in afresh, so nothing loaded
or started is left. **Call 1 of the loading service** (`iop/module.c`) reads the ELF file by
the file calls a module has, `rom0:`, `host:` or `cdrom0:` ([iop/cdrom.md](../iop/cdrom.md)),
and sends each part to the EE's memory 2 KB
at a time, and what a part wants cleared as nothing.

The kernel also gives the first program its name, `rom0:OSDSYS`.

`scripts/loadexec-test` gets Sony's 57 lines from Tabula's image, and is one of
`make whole`'s.

## Where Tabula's differs

- **The restart goes through the reset's address,** where Sony's goes to its `IOPBOOT`
  ([discoveries.md](../discoveries.md)). In Tabula's image the reset's is the only way in
  there is.
- **A part of a program has to start on a sixteenth byte,** or the loading call answers
  that it couldn't. Every program built for the console that's been met does. A part
  with no size in memory is passed over: one game's program has a second part like that,
  at address 0, and Sony's loads the program.
- **Sony's kernel initializes the hardware on the way,** which its lines name: Tabula's puts
  back the interrupt and DMA controllers' masks, as for ExecPS2.

## Open

- A console's own answer. A program on the card can't be started this way on BIOS 1.10, and
  one in the ROM is the browser. What's left to ask is narrow and costs the console's
  button each time, so it waits for a reason.
- What a second LoadExecPS2 finds of the first's files left open on the IOP.
- More arguments or longer ones than the kernel keeps: sixteen, in 256 bytes.
