# A module's commands and servers

How a module takes commands from a program and serves its remote calls.

**State, 2026-12-12:** the core has the thirteen calls of `sifcmd` that the watch makes. The
watching module and its EE half print on Tabula's image what they printed under Sony's, all
54 lines (`scripts/module-test sifcmd`, part of `make whole`).

**Held by:** `make whole` (`scripts/module-test sifcmd`).

A driver talks to a program through `sifcmd`: it takes commands of its own in a handler, and
it serves remote calls on a thread. This is what Sony's IOP was seen to do with both.

**Nothing here was measured on a console** ([modules.md](modules.md) says why). It's
*watched:* `tests/modules/sifcmd/module.c` with its EE half `loader.c`, in Project Emotion's
emulator under the console's own BIOS 1.10 and under 1.60, which gave the same 54 lines
(`tests/modules/sifcmd/watched.txt`). The calls' names, numbers and structures are PS2SDK's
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

## How Tabula does it

`iop/sif.c`, under "The layer for modules". A command for a module's handler is given a copy
of the packet with its size cleared. The two ways to serve are one: sceSifRpcLoop is
taking the next and making it, and sleeping when there's none. sceSifSendCmd and
isceSifSendCmd are the same function, which sends with interrupts off either way.
sceSifInitRpc does nothing: the link is up before any module runs.

## Open

- **A module that calls the EE:** sceSifBindRpc, sceSifCallRpc and sceSifCheckStatRpc, and
  sceSifGetOtherData, which fetches a program's memory. Not watched and not written.
- Taking a server or a queue away (sceSifRemoveRpc, sceSifRemoveRpcQueue), the end
  function a server may name, and the system's own table (sceSifSetSysCmdBuffer).
- Two calls for one server before the first is made: the EE's library waits for each, so
  the watch couldn't ask.
- What the send calls' returned numbers are: only that they aren't 0.
