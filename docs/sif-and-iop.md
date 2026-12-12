# SIF and the least of an IOP

**Agreed by Naomi, 2026-12-12,** all four decisions at the end as recommended: an IOP of
kind B, the stages in this order, the wire watched in the emulator, and a port for the
IOP's printing. Nothing of it is built yet. It's what milestone 1 still wants after the EE's
kernel: the kernel's SIF calls, the IOP they talk to, and LoadExecPS2.

## What's wanted, by the census

[census.md](census.md), ten games and Project Emotion's 83 probe programs under BIOS 1.60:

- **Every probe talks to the IOP,** before `main`: PS2SDK's start-up opens `rom0:ROMVER` and
  sets up printing. All 83 make SifSetDma, SifSetDChain and SifGetReg, and on the IOP the
  ROM's THREADMAN, VBLANK, IOMAN, ROMDRV, STDIO, SIFCMD and FILEIO are seen at work for all
  of them. 80 open files on `host:`.
- **15 probes go further:** they load a module of their own, which wants MODLOAD and
  LOADFILE and the exports of seven libraries, and they ask the ROM for `SIO2MAN`, `MCMAN`
  and `MCSERV`.
- **No probe calls LoadExecPS2.** All ten games do, twice each, and so its first user is a
  game's start: milestone 3.
- Games alone make SifStopDma, SifDmaStat, SifSetReg and Deci2Call.

So milestone 1's proof, Project Emotion's suites with no ROM of Sony's, is 68 probes with
an IOP that answers file calls, and 15 more with one that loads modules and has a pad's and
a card's drivers.

## The three layers

1. **The EE kernel's calls:** SifSetDma (0x77), SifSetDChain (0x78), SifGetReg and SifSetReg
   (0x7A, 0x79), SifDmaStat (0x76), SifStopDma (0x6B). They queue transfers on the two DMA
   channels between the processors and keep a few numbers both sides read.
2. **What goes over the wire:** commands and remote calls. On the EE this is the program's
   own library, PS2SDK's or Sony's, which Tabula doesn't write. Tabula's IOP has to answer
   it as the ROM's modules do.
3. **The IOP:** something has to run there, take the commands, and serve files.

## How each is specified

The rule stays: a console is asked, and what it answered is the record.

- **The kernel's calls, by a probe on the EE,** as the others were: what each returns, the
  ids SifSetDma gives and what SifDmaStat says of them before and after, what SifGetReg
  returns for each number as started, what SifSetReg keeps. **These are calls on the link
  the loader itself is using,** so every case is a risk to the console's session: emulator
  first, tracing build, a hand near the button, and the cases that only read asked first.
- **The wire, by what's public and then by watching.** PS2SDK publishes the layouts
  (`sifcmd.h`, `sifrpc.h`, `sifman.h`) and its own source for both ends. What Sony's modules
  send back, packet by packet, a console can't be asked for from outside: it's watched in
  the emulator under Sony's BIOS, as a log of the transfers each way for a probe's run,
  and marked *watched* (the rule in [design.md](design.md)). A program's library is the
  judge in the end: it works or it doesn't.
- **The IOP's exports, by probes on the IOP.** A module of ours that calls the ROM's
  exports and reports, run on the console through ps2mcp, which can start one. This is
  milestone 3's specification, begun early for the seven libraries the probes' module
  calls. Nothing of it has been tried yet.

## The IOP: what kind

The agreed shape is a small core with Sony's interfaces as a layer over it. Three ways to
begin:

- **A. One program that speaks SIF and serves files, and nothing else.** No threads of
  Sony's kind, no modules, no export tables. The least code, and enough for 68 probes. All
  of it is thrown away or rebuilt when a module has to be loaded.
- **B. A core in one file that keeps Sony's linkage from the start (recommended).** One
  program of Tabula's: its own scheduler, memory and interrupt handling, with the
  libraries built in and each registered under Sony's name with an export table, so that a
  loaded module links against them as it would the ROM's. It starts with the few exports
  the file path needs and grows by the census's list. The 15 probes' module and later a
  game's modules link against the same thing.
- **C. A file for each of Sony's modules,** loaded in order as the ROM does. The most
  faithful and the most parts; nothing in the census needs the parts to be separate.

B costs little more than A at the start, since an export table is a list of addresses, and
it's the only one of the three where the second stage builds on the first.

## Stages

| | What | Proves |
|---|---|---|
| 1 | The kernel's SIF calls; the IOP's reset and core; commands and remote calls; the file server with `rom0:` from the image, standard output and `host:` | The 68 probes run as built for a console, with no ROM of Sony's. Tabula's own `make test` drops its special builds |
| 2 | Loading a module from a file; the seven libraries' exports the probes' module calls, each specified by an IOP probe | Project Emotion's IOP suites that bring a module |
| 3 | LoadExecPS2 and the IOP's restart | A program starts another from `rom0:` or `host:`. Games want `cdrom0:` too, which is milestone 3's |

Not in any stage here: the pad's and the card's drivers. The card's is where MagicGate
lives, which Tabula doesn't write ([design.md](design.md)), so the 15 probes that ask for
`rom0:MCMAN` wait for that question, not for this one.

## What the emulator's form needs of Project Emotion

Two things the emulator does today by knowing Sony's ROM:

- **`host:` is answered by catching IOMAN's imports,** by library name and export number.
  A core of kind B can keep that working if its file server reaches its own IOMAN through
  an import, as a loaded module would.
- **The IOP's printing is caught at addresses in Sony's ROM.** Tabula's comes out through a
  port: with `--iop-console-port` the emulator takes a byte written to `0x1F802023` on the
  IOP as a character of its console (Project Emotion 2026-12-12). It's where a PlayStation
  development board's serial port took one, and no hardware of a PS2's that's known: what a
  console does with a write there hasn't been asked, and the console's form won't use it.

## Built so far

- **The port, and the reset's line through it** (2026-12-12): the IOP's side of the reset
  prints "the IOP's reset is reached", and `make check` wants both processors' lines.
- **`scripts/wire`** (2026-12-12): runs a program under a BIOS in the emulator with
  `--watch-sif` and shows every transfer each way, commands by their headers, with the
  console's lines between. A probe's whole run under BIOS 1.60 is about 660 of them from
  the reset, most of them the BIOS's own on the way.

- **The kernel's SIF calls** (2026-12-12): asked of the console by two probes, with the rest
  watched, and written in `ee/sif.c` ([ee-kernel/sif.md](ee-kernel/sif.md)). The one that
  makes a transfer, `sifdma`, waits for an IOP that answers a program's library.

## Open

- Whether an IOP probe can be run on the console as easily as an EE one, and what it can
  report through.
- How much of THREADMAN the file path really needs. The census sees it at work for every
  probe, and it may be FILEIO's own thread alone.
- What the ROM's IOP does at its start that a program can see: the numbers SifGetReg
  returns before anything is asked.
- LoadExecPS2's own steps, of which only this is known: BIOS 1.10 restarts the IOP first.
- Deci2Call (0x7C), which every game makes and no retail console can do much with.

## Decisions, agreed 2026-12-12

1. **The kind of IOP:** A, B or C. B is recommended.
2. **The stages' order,** and that LoadExecPS2 waits for stage 3.
3. **Watching the wire in the emulator** as the specification of what Sony's modules send
   back, under the rule already agreed for numbers a console can't be asked for.
4. **A port for the IOP's printing,** agreed between Tabula and Project Emotion.
