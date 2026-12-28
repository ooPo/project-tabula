# Deci2Call: the development tool's link

System call 124, which all ten games of the census make ([census.md](../census.md)): the
kernel's end of the link to Sony's development tool. A console as sold has nothing on the
other end. A game's library opens a socket there at its start all the same, and the census's
first game stopped Tabula's kernel doing it.

**State, 2026-12-13:** watched in the emulator, never measured, and built: Tabula's kernel
gives the answers on record.

**Held by:** `make test` (`scripts/probe deci2 --tabula`), against the console's answers in
`tests/results/`.

**Watched, not measured,** 2026-12-13: `probes/deci2.c` under the console's own BIOS 1.10
in Project Emotion's emulator, 16 answers in `tests/results/deci2.txt`, whose first line
says where they're from: BIOS 2.00 in the emulator, since 2026-12-26. `scripts/probe` won't run it on a console: it's a kernel call made
by number with arguments nothing has measured there, and two of its numbers stop Sony's
kernel.

The call is given a number for what's asked and where what's asked with is, as PS2SDK's
public `kernel.h` has it. The game opens with number 1 and three words: a protocol, 0x210,
a buffer and a handler.

## What was watched

- **Opening** answers a socket's number, from 5 up: 5, then 6 for another protocol.
- **A protocol can be open once:** the same again answers -3.
- **Twelve can be open at once.** The next answers -4.
- **Asking to send, and polling,** answer -10 for an open socket: there's no host.
- **Closing** an open socket answers 1.
- **A socket that isn't open** answers -2 to all three.
- **Printing,** number 0x10, and a number that isn't one of the call's answer -1.
- **The handler is never called.**
- **Receiving and sending, 5 and 6, stopped Sony's kernel** when asked outside a handler, of
  an open socket and of one never opened: the probe never finished, and they were taken out
  of it. Which of the four cases stops it wasn't looked into.

## What Tabula does

`ee/deci2.c` answers the same: twelve sockets from 5, the lowest free first, a protocol once,
no host. Numbers 5 and 6 answer -1 and stop nothing, which is a difference kept on purpose.
A program's sockets end when another is started in its place, which wasn't watched of
Sony's: the game's first open has to get a socket whatever OSDSYS did before it.

`make test` holds it to the 16.

## Not known

- A console's answers. The four numbers that answered here are a small risk there and the
  two that stop the kernel aren't to be asked: it waits for a reason and for Naomi's word.
- Which number a socket gets once others have been closed.
- Whether Sony's kernel closes a program's sockets when it ends.
