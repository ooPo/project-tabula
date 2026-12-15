# SIF and the least of an IOP

**Finished, 2026-12-12.** The core it began is described by the pages of [../iop/](../iop/) and the link by [../ee-kernel/sif.md](../ee-kernel/sif.md). Kept as it stood.

**Agreed by Naomi, 2026-12-12,** all four decisions at the end as recommended: an IOP of
kind B, the stages in this order, the wire watched in the emulator, and a port for the
IOP's printing. Nothing of it is built yet. It's what milestone 1 still wants after the EE's
kernel: the kernel's SIF calls, the IOP they talk to, and LoadExecPS2.

## What's wanted, by the census

[census.md](../census.md), ten games and Project Emotion's 83 probe programs under BIOS 1.60:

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
lives, which Tabula doesn't write ([design.md](design.md)). *Since, 2026-12-12:* the 15
probes that ask for `rom0:MCMAN` are answered by a card module of Tabula's own that reads a
card and sends nothing of MagicGate's ([iop/card.md](../iop/card.md)).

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
  watched, and written in `ee/sif.c` ([ee-kernel/sif.md](../ee-kernel/sif.md)). The one that
  makes a transfer, `sifdma`, waits for an IOP that answers a program's library.

- **The IOP's core, as far as a program's start and its printing** (2026-12-12): `iop/`,
  described below. `make whole` runs seventeen probes as they're built for a console, on
  Tabula's kernel and core with nothing of Sony's, and each gets the console's answers but
  for what a loader left.

- **OSDSYS** (2026-12-12): the program the kernel starts has the name a console's ROM gives
  it, and the plain image has one of Tabula's own, `osdsys/`, which says it has nothing to
  start and sleeps. The emulator swaps a program given with `--elf` in where the image's
  OSDSYS starts, which it now reads from the image, so Project Emotion's probes start on
  Tabula's image as they do on Sony's.

- **LoadExecPS2 and the IOP's restart** (2026-12-12), stage 3: a program starts another
  from `rom0:` or `host:`, through an `EELOAD` of Tabula's own in the image, the core's
  restart and its call that loads a program ([ee-kernel/loadexec.md](../ee-kernel/loadexec.md)).
  `scripts/loadexec-test` gets the 37 lines Sony's BIOS was watched to give. The three
  stages are built.

## The proof, as it stands

Milestone 1's proof is Project Emotion's hardware suites giving the same results with no
ROM of Sony's. *First run, 2026-12-12:* every saved suite, offline against the console's
answers, under BIOS 1.60 and under Tabula's image
(`PS2EMU_BIOS=<image> scripts/accuracy-status --output <file>` in Project Emotion):

| | Suites | As the console, under 1.60 | Under Tabula's image, first run | After the day's fixes | With the drivers |
|---|---|---|---|---|---|
| All | 299 | 260 | 227 | 248 | 260 |
| GIF | 12 | 12 | 1 | 12 | 12 |
| VIF | 23 | 18 | 9 | 18 | 18 |
| IOP | 15 | 12 | 0 | 0 | 12 |
| CPUs | 13 | 7 | 6 | 7 | 7 |

**With the drivers, the count under Tabula's image is the count under Sony's: 260,** and
suite for suite the same ones. The three IOP suites left read a disc of a game's, which
the run isn't given under either. *Run by hand the same day,* with the image of the disc
their console answers were recorded with: timed reads through CDVDMAN, 110 of 110 the same
under both; reads by the drive's own command, 114 of 114 under both; the table of contents
and the drive's commands, 23 of 25 under both, the same two apart. Three suites that match the console under neither differ
in how far off they are: the VUs' status (29 tests of 41 differ, for 30 under Sony's), the
performance counters (18 of 221 for 15) and the link's round trips (3 of 4 for 1: Tabula's
remote call is quicker than a console's).

The GS's, the VUs' and the IPU's suites, and the rest, give the same under both. What the
others stopped at, each a thing the kernel has yet to do:

- **The GS's first page of registers,** 0x12000000: the TLB's record has it not valid,
  Tabula copied that, and a program's first write there was an exception with no answer.
  *Done the same day:* it's ps2mcp's doing and not the kernel's
  ([ee-kernel/gs-page.md](../ee-kernel/gs-page.md)), and Tabula has the kernel's own entry.
- **What the kernel leaves the hardware as.** The VIFs' CYCLE reads 0x404 on a console and
  read 0x101 under Tabula, which set nothing up. *Done the same day:*
  [ee-kernel/hardware.md](../ee-kernel/hardware.md), and the 23 VIF suites give 18 as the
  console, as under BIOS 1.60.
- **SetVCommonHandler and SetVTLBRefillHandler,** which the suite of exceptions' causes
  asks for. *Done the same day:* [ee-kernel/vhandlers.md](../ee-kernel/vhandlers.md), and
  that suite gives all 44 of the console's answers.
- **Loading a module,** stage 2: all fifteen IOP suites, and the two that time the IOP and
  the link, bring one. *Begun the same day:* [iop/modules.md](../iop/modules.md). A module
  loads and runs, with threads of its own ([iop/threads.md](../iop/threads.md)), and the suite
  that times the IOP gives what it gives under Sony's. The one that times the link runs
  to its end: its mailbox's round trip takes what it takes under Sony's, a command's 6,118
  cycles for a console's 5,738, and a remote call's 14,311 for 18,330, once the EE kernel's
  own slowness was seen to ([ee-kernel/speed.md](../ee-kernel/speed.md)). The remote call is
  quicker than Sony's now, so that suite still counts it as not the console's: Tabula does
  less on the way, and nothing is put in to make it wait. *Done the same day:* the fifteen
  load a module that calls SIO2MAN and CDVDMAN, after a loader that asks about the memory
  cards; with drivers of Tabula's own for the three ([iop/sio2man.md](../iop/sio2man.md),
  [iop/cdvdman.md](../iop/cdvdman.md), [iop/card.md](../iop/card.md)), the twelve that need no
  game's disc give the console's answers: the pad's, the card's, the drive's and the SPU2's.
- A few results of the two timing suites. *Looked into the same day:* one test times a load
  from a cache just emptied, and Tabula's FlushCache emptied nothing; it does now
  ([ee-kernel/start.md](../ee-kernel/start.md)), and that suite gives what it gives under
  Sony's. The other suite, of the performance counters, has three results more than under
  Sony's that differ: a loop of 776 cycles there takes 818 here, round after round. That
  is about what one miss of the instruction cache costs, and the likely cause is that
  Tabula's kernel, run between rounds to print, puts the loop's line out of the cache
  where Sony's happens not to. Not shown, and left.

## The core so far

The reset finds the file `IOPCORE` in the image, copies it to 0x80001000 in the IOP's RAM
and enters it. It is one flow and its interrupts, with no threads yet: it brings up the link
and answers what comes over it, one thing at a time. It lends memory from 0x00020000 up.

**What it answers,** each seen asked for by PS2SDK's start-up and printing:

| Command | What the core does |
|---|---|
| 0x80000000 | Takes the EE's new address for commands |
| 0x80000001 | Keeps the number given, one of 32 |
| 0x80000002 | Option 0: takes the EE's address for commands. Option 1: sends 0x80000001 setting number 0 to 1, which the EE waits for |
| 0x80000009 | Finds the server asked for and sends 0x80000008 with it and its buffer, or with 0 if it hasn't one |
| 0x8000000A | Calls the server's function on what was sent to its buffer, and sends the answer to where the call says, then 0x80000008 |
| 0x8000000C | Sends the memory asked for, then 0x80000008 |
| 0x80000008 | The end of something the core asked: so far only memory fetched from the EE |

Two servers: **the heap's,** 0x80000003 (1 lends, 2 takes back, 3 loads a ROM file to an
address), and **the file service,** 0x80000001 (open, close, read, write and seek). A
write's first bytes, up to the EE's next 16, come with the call, and the core fetches the
rest from the EE with 0x8000000C, as Sony's was watched to. A read's whole 16s go straight
to the EE's memory and the bytes at either end go back beside the answer, for the program's
library to put in place.

**The files** are the console, for writing, and the ROM's, for reading. *Measured,
2026-12-12,* on the SCPH-30001 by `probes/file.c`, 34 answers that the emulator under BIOS
1.60 and Tabula's core all give:

- A file the ROM hasn't got is -2, a device there isn't is -19, a number that isn't open is
  -9 for close, read and seek, and a ROM file opened for writing is -13.
- A second open's number is one more than the first's, and each keeps its own place.
- A read ends at the file's end: 5 bytes of 16 asked for 5 before it, then 0.
- **A seek to anywhere outside the file lands on its end,** before its start as well as
  past it. A way of seeking that isn't 0, 1 or 2 is -22.
- A write to a ROM file returns 0.
- **Closing returns the file's number,** not 0.

**`host:` is the emulator's.** Project Emotion answers it where a module calls IOMAN
through an import, so the file service reaches the core's own files through an import
table of its own (`iop/imports.S`), and a `host:` path never gets to the core. It needed a
fix there: the emulator took the calls' addresses as Sony's modules pass them, and the
core's are kseg0's. `experiments/2026-12-12/host/try` reads a file and writes it back.

**Watched, not measured:** the packets Sony's modules send back, word for word, by
`scripts/wire` under BIOS 1.60; and the values Sony's IOP writes to its DMA controller and
the link's registers to bring the link up, by the emulator's log of device writes
(`--trace-io`). `iop/sif.c` names each. No console has been asked any of it.

**Found on the way:**

- PS2SDK's start asks the heap's service to load `rom:ROMVER`, twice, and not `rom0:`. The
  core takes both names. Tabula's image had no ROMVER then, and the start went on without;
  it has one now ([romver.md](../romver.md)).
- An interrupt line has to be put down before what raised it is served: letting the next
  command in raises it again at once, and putting it down afterwards lost the second
  command of a program's first two.
- The tags a DMA channel reads from memory have to be written before the channel's
  registers, and a compiler doesn't know that: it moved the stores after. Both the core and
  the EE's kernel now say so to it.
- The core keeps under 0x00010000 and lends from 0x00020000: Project Emotion's emulator
  takes three addresses between as Sony's print routines, and would print what ran there.

## Open

- File 2: a console's first open file is 2, and Tabula's is too, but while none has that
  number a write to 2 goes to the console, since programs print errors there. What a
  console does with such a write isn't measured.
- The file service's other calls: directories, a file's status, removing, and devices
  added by a module.
- Threads, which the first loaded module will want.
- Whether an IOP probe can be run on the console as easily as an EE one, and what it can
  report through.
- How much of THREADMAN the file path really needs. The census sees it at work for every
  probe, and it may be FILEIO's own thread alone.
- What the ROM's IOP does at its start that a program can see: the numbers SifGetReg
  returns before anything is asked.
- Deci2Call (0x7C), which every game makes and no retail console can do much with.

## Decisions, agreed 2026-12-12

1. **The kind of IOP:** A, B or C. B is recommended.
2. **The stages' order,** and that LoadExecPS2 waits for stage 3.
3. **Watching the wire in the emulator** as the specification of what Sony's modules send
   back, under the rule already agreed for numbers a console can't be asked for.
4. **A port for the IOP's printing,** agreed between Tabula and Project Emotion.
