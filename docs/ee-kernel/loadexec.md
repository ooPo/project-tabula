# LoadExecPS2: starting a program from a file

What Sony's kernel does when a program asks it to start another from a file, and what
Tabula's does. LoadExecPS2 is system call 6: the file's name, the count of its arguments,
and the arguments. Every game in the census makes it twice on its way up
([census.md](../census.md)).

*Watched, 2026-12-12,* under the console's own BIOS 1.10, read out and run in Project
Emotion's emulator, and under 1.60, which agree in every line: `tests/loadexec/first.c`
leaves a module with a server on the IOP, a semaphore, a thread and three words in memory,
and asks for `second.c`'s program from `host:`, which says what it finds. Three cases: the
file is there, it isn't, and it's a second thread that asks. 37 lines in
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
   remote calls.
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
the file calls a module has, `rom0:` or `host:`, and sends each part to the EE's memory 2 KB
at a time, and what a part wants cleared as nothing.

The kernel also gives the first program its name, `rom0:OSDSYS`.

`scripts/loadexec-test` gets Sony's 37 lines from Tabula's image, and is one of
`make whole`'s.

## Where Tabula's differs

- **The restart's text isn't read.** It names the ROM's files Sony's IOP starts again with,
  and a game's own can name an image of newer modules on its disc. Tabula's core starts
  again as itself whatever it says. Reading it is milestone 3's, with the disc's files.
- **The restart goes through the reset's address,** where Sony's goes to its `IOPBOOT`
  ([discoveries.md](../discoveries.md)). In Tabula's image the reset's is the only way in
  there is.
- **A part of a program has to start on a sixteenth byte,** or the loading call answers
  that it couldn't. Every program built for the console that's been met does.
- **Sony's kernel initializes the hardware on the way,** which its lines name: Tabula's puts
  back the interrupt and DMA controllers' masks, as for ExecPS2.

## Open

- A console's own answer. A program on the card can't be started this way on BIOS 1.10, and
  one in the ROM is the browser. What's left to ask is narrow and costs the console's
  button each time, so it waits for a reason.
- `cdrom0:`, which is every game's case: the drive's file system, for milestone 3.
- The restart's text, and an image of modules it names.
- What a second LoadExecPS2 finds of the first's files left open on the IOP.
- More arguments or longer ones than the kernel keeps: sixteen, in 256 bytes.
