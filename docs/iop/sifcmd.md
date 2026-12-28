# A module's commands and servers

How a module takes commands from a program and serves its remote calls.

**State, 2026-12-12:** the core has the thirteen calls of `sifcmd` that the watch makes. The
watching module and its EE half print on Tabula's image what they printed under Sony's, all
54 lines (`scripts/module-test sifcmd`, part of `make whole`).

Since 2026-12-14 it has a module's calls to a server on the EE too, and taking a server
or a queue away: `scripts/module-test client`, 21 lines.

**Held by:** `make whole` (`scripts/module-test sifcmd`, `scripts/module-test client`).

A driver talks to a program through `sifcmd`: it takes commands of its own in a handler, and
it serves remote calls on a thread. This is what Sony's IOP was seen to do with both.

**Nothing here was measured on a console** ([modules.md](modules.md) says why). It's
*watched:* `tests/modules/sifcmd/module.c` with its EE half `loader.c`, in Project Emotion's
emulator under the console's own BIOS 1.10 and under 1.60, which gave the same 54 lines
(`tests/modules/sifcmd/watched.txt`). Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. The calls' names, numbers and structures are PS2SDK's
public ones (`sifcmd.h`, `sifrpc.h`). A handler runs where printing isn't safe, so the
module writes down what its handler saw and prints it from a server's call.

## What was watched

**A module's own commands:**

- sceSifSetCmdBuffer gives the IOP a table of the module's, and sceSifAddCmdHandler writes
  the function and what it's to be given into that table's entry: the table is the
  module's memory, and the IOP reads it there.
- **The handler runs in the interrupt** (QueryIntrContext says 1), given the packet and what
  was set for it.
- **The packet it's given has its own size put to nothing:** the header's low byte reads 0.
  The size of what was sent ahead of it, where that went, the command's number and the
  option are as sent, and so are the packet's words.
- **Memory sent ahead of a command is there when the handler runs.**
- A command of the header alone reaches the handler too. What lies past the header then is
  whatever was there before.
- The handler may send from the interrupt (isceSifSendCmd), which returns something other
  than 0, and the EE's handler gets the command.
- With its handler taken away (sceSifRemoveCmdHandler), a command is dropped: nothing
  answers and nothing breaks.

**A module's servers:**

- A server is put on a queue, and the queue names a thread. **A call runs on that thread**
  and not in the interrupt, with the call's number, the server's own buffer and the size
  the program sent, whatever that is: 0 is passed as 0, and the buffer holds what it held.
- **What the function returns is where the answer is sent from,** which needn't be its
  buffer. As many bytes go as the program asked for, in whole 16s: asked for 8, it got 16.
  If the function returns nothing, no memory is sent, and the call still ends.
- There are two ways to serve. sceSifRpcLoop never returns. Or the thread sleeps, is woken
  when a call comes, takes each with sceSifGetNextRequest, which gives the server the call
  is for and then nothing, and makes it with sceSifExecRequest.
- A bind for a server nobody has is answered, with no server.

**A send from a thread** (sceSifSendCmd) returns something other than 0 and leaves the
packet's header filled in: its size, the size of the memory ahead of it, and the command's
number. The memory is at the EE's address when the EE's handler runs.

**The numbers a module may keep words in** (sceSifGetSreg, sceSifSetSreg): 0, 1 and 31 read
0 after a program has started the link, and one that's set reads back.

## A module that calls a server on the EE: what was watched

`tests/modules/client/module.c`, under BIOS 2.00. Its EE half has the server, which
answers what it was sent with the call's number added to each word.

- **sceSifBindRpc returns 0 whether the EE has the server or not.** With one, the
  client's record has the server and its buffer; with none, the server reads as nothing.
- **sceSifCallRpc returns 0 and brings as many bytes as were asked for,** and no more:
  what's past them is left. Nothing sent and nothing brought is taken.
- **A function given for the call's end is called once,** with the word given, before
  the call returns.
- **A call that doesn't wait** returns 0 at once, and its end's function is called
  later, with the answer there by then.

**Taking a server or a queue away:**

- sceSifRemoveRpc returns the server, and nothing when it's asked again, for a server
  never registered, or for a queue the server isn't on.
- **sceSifRemoveRpcQueue returns something that's neither the queue nor nothing,** even
  for a module's only queue; asked again it returns nothing. What it is wasn't found.

## How Tabula does it

`iop/sif.c`, under "The layer for modules". A command for a module's handler is given a copy
of the packet with its size cleared. The two ways to serve are one: sceSifRpcLoop is
taking the next and making it, and sleeping when there's none. sceSifSendCmd and
isceSifSendCmd are the same function, which sends with interrupts off either way.
sceSifInitRpc does nothing: the link is up before any module runs.

A client's record keeps the thread that waits on it. The EE's answer to a bind fills in
the server and its buffers; the answer to a call calls the end's function, if there's
one, and wakes the waiter. sceSifRemoveRpcQueue returns the queue that was next to the
one removed, and the queue itself if it was the only one, where Sony's returns what
wasn't identified.

## Open

- sceSifInitCmd and sceSifCheckStatRpc, which the core hasn't. Three games' modules call
  them, each in a SIFCMD the game's image brings (`experiments/2026-12-28/exports`).
- What sceSifRemoveRpcQueue returns.
- The end function a server may name, and the system's own table
  (sceSifSetSysCmdBuffer).
- Two calls for one server before the first is made: the EE's library waits for each, so
  the watch couldn't ask.
- What the send calls' returned numbers are: only that they aren't 0.
