# The IOP's side on a console: a design

**Shelved, 2026-12-15:** on a console Tabula is the EE's kernel alone, and Sony's IOP stays ([../design.md](../design.md)). What's here is kept as it was,
for a general replacement on hardware, if that's ever wanted.

**A design, written 2026-12-14. Nothing here is built and nothing of it has run on a
console.** Naomi read it the same day and found it reasonable; each try on a console and
the change to ps2mcp are still asked for one at a time. It says what "Tabula's IOP on a
console" can mean, what's known that bears on it, three stages that each show something,
what each risks on the console, and what has to be watched in the emulator before any of
it is asked for.

**Stage A can't be done as first written** (watched since, the same day: see "What the
first watch found"). A restart's image is read by the IOP that starts, where nothing of
ours is.

## Where it starts from

- **The EE's kernel runs on the console,** handed the EE by `PLAIN.ELF` with Sony's IOP
  kept ([console.md](console.md)), and the watch brings ps2mcp's loader back, or the whole
  console, without the button.
- **The IOP's core and its thirteen module files have run only in the emulator.** There
  they start ten games, and twelve of the files pass the module tests standing in for
  Sony's modules inside Sony's BIOS ([iop/pieces.md](../iop/pieces.md)).
- **ps2mcp is how the console is reached, and it lives on the IOP.** Its module, the
  network's modules under it and the adapter's driver are all loaded on Sony's IOP by its
  loader, from the loader's own file. An IOP that starts again loses all of them, and
  the loader's cold start puts them back after a restart it asks for itself, with no
  image (`console/ee/loader.c`, `cold_start`).

## What a console changes

**The reset's address is Sony's ROM.** In the emulator Tabula's image *is* the ROM: the
IOP's reset finds Tabula's core there, `rom0:` is Tabula's files, and the core's restart
jumps to the reset and comes up as itself. On a console every one of those leads to Sony's
BIOS. So nothing of Tabula's is on a console's IOP unless something puts it in memory
after Sony's has started, and nothing of Tabula's survives a restart there unless
Tabula's own code is what answers the request.

**A restart with an image is the console's own way to replace modules.** Sony's ROM takes
a restart whose text names an image and loads the image's modules in place of its own of
the same names ([iop/restart.md](../iop/restart.md)). Every game does it. It's what
`scripts/pieces-test` does in the emulator with Tabula's module files, from a disc made
for the test. On a console there's no disc of ours to put in the drive, so the image has to
come from a device that's there when the image is read: ps2mcp's `host:`, or memory,
through a small device of our own. **When Sony's reads the image, before the old IOP
stops or after the new one starts, decides whether either can work, and hasn't been
watched.**

**The card is Sony's modules' affair, always.** Nothing here changes that: an image for a
console has no file under SECRMAN's name (`NO_SECRMAN=1`), and no stage below writes to a
card or sends it anything of Tabula's.

**A hang is silent and costs the button.** The IOP has no screen. If it doesn't come back
after a restart, ps2mcp is gone with it; the EE may still be alive and can put a colour on
the screen, as `TABULA.ELF` does, which is the only sign there is.

## Three stages

Each is a different meaning of "Tabula's IOP on a console", smallest first.

### A. Tabula's module files inside Sony's IOP

Sony's IOP is restarted with an image of Tabula's module files, as a game restarts it with
its own, and the console's ROM does the rest. Then ps2mcp's modules are loaded on top, and
the module tests run there as they run in the emulator: each test's lines over Tabula's
files held against the same test over Sony's own, both on the console.

- **What it shows:** that a console's LOADCORE takes these files, and that the twelve
  names behave on hardware as they do in the emulator, interrupt manager and DMA
  controller's manager included, where the emulator and a console are likeliest to differ.
  It's the first of Tabula's IOP code on real hardware.
- **What it needs:**
  1. *Watched in the emulator first:* when Sony's reads a restart's image, and whether an
     image on `host:` or on a device a module adds can be read at all.
  2. A way to restart with that image and have ps2mcp back after: ps2mcp's loader starts
     cold with a restart of its own that names no image. **That's a change to ps2mcp:** a
     cold start that's given the restart's text.
  3. The module tests run through ps2mcp, as modules on the IOP, with their lines
     gathered from its journal in place of the emulator's console.
- **What it risks:** an IOP that doesn't come back, with any one file at fault, is the
  button. So one name at a time at first, the ones that only start and leave before the
  interrupt manager. A test module that takes a bus error takes the IOP down under
  either set of modules.
- **What it can't show:** anything of the core. Under a game, the game's own restart
  brings Sony's ROM's modules back for every name its image leaves out: Tabula's files
  last until the first restart and no longer.

### B. A game on the console over Tabula's EE kernel, with Sony's IOP

`PLAIN.ELF`'s kernel, and then a disc's program started by LoadExecPS2: Tabula's EELOAD
asks Sony's IOP to start again and to load the program from the disc, as it asks Tabula's
core in the emulator.

- **What it shows:** a game running on real hardware over Tabula's kernel, which is
  design.md's milestone 4 for the EE's half. Every system call a game makes, at a game's
  pace, with real interrupts.
- **What it needs:** *watched in the emulator first,* Tabula's EELOAD against Sony's IOP:
  `scripts/loadexec-test` under the hand-over, which hasn't been run that way, and one
  game started so. Then a form of `PLAIN.ELF` whose first program is the disc's.
- **What it risks, plainly:** **this stage always ends with the button.** The restart
  takes ps2mcp's modules with it, so nothing answers from then on: what the game does is
  seen on the screen by whoever is at the console, and the way back is the button. A
  kernel fault shows as a picture that stops. LoadExecPS2 from a disc isn't the case that
  loops on this console (that was `mc0:` and `host:`, which the restarted IOP can't
  read), but it has never been made there by Tabula's kernel.
- **What it can't show:** anything of Tabula's IOP.

### C. Tabula's core in place of Sony's

The whole core in memory in place of Sony's kernel modules, put there by a module on Sony's
IOP as `PLAIN.ELF` puts the EE's kernel in place: the IOP's counterpart of the hand-over.

- **What it shows:** Tabula with nothing of Sony's running on either processor, on a
  console.
- **What it needs, none of it built:**
  1. **A core that never goes to the reset's address.** Its restart, and REBOOT's file,
     jump there today. On a console they'd have to copy the core in afresh from a place in
     memory that outlasts a restart.
  2. **Tabula's files in memory,** since `rom0:` is Sony's ROM: the open question in
     design.md, which this stage has to answer. Both, by name, is the likely answer: Sony's
     for the card's three modules, Tabula's for the rest.
  3. **ps2mcp on Tabula's core,** or nothing can be seen. Its module imports fifteen
     libraries, the network's modules and the adapter's driver more, and the core has
     never loaded any of them. In the emulator there's no adapter to try them against.
     Without it the stage is as silent as B.
  4. **A hand-over on the IOP,** which nothing has tried: interrupts off, the DMA
     channels still, the link's state carried across to an EE that mustn't notice.
- **What it risks:** every try is a silent hang until the monitor works, and a restart
  that reaches Sony's ROM by mistake looks like success.

## What the first watch found

*Watched, 2026-12-14, under BIOS 1.10 and 1.60 in the emulator, by `scripts/image-test`.*
A module adds a device, `img:`, that holds an image in memory with Tabula's interrupt
manager under the ROM's two names for it, and says by the emulator's console port whenever
it's opened. Then the IOP is restarted, and a module loaded afterwards reads LOADCORE's
list and says how big the first modules' code is.

| The restart's text | The device is opened | The IOP comes back | The interrupt manager's code |
|---|---|---|---|
| none | | yes | 5,488 bytes: the ROM's |
| `rom0:UDNL cdrom0:\OVER.IMG;1`, an image whose module nothing asks for | | yes | 5,488 |
| the same, with the interrupt manager | | yes | 4,736: Tabula's |
| `rom0:UDNL host:OVER.IMG`, the emulator's own `host:` | | yes | 4,736 |
| `rom0:UDNL img:OVER.IMG` | never | no | |
| `img:FIRST img:OVER.IMG` | never | no | |

**Corrected, 2026-12-15: that's true of a restart asked by the link's command, and not of
UDNL itself** ("What a third watch found", below). Naomi said the ROM's UDNL takes an image
from any device, and it does when it's loaded as a module. As first written:

**Neither name in a restart's text is opened by the IOP that's asked.** Both are opened
by the one that starts, which has the ROM and the drive and nothing a module added, and
when it can't open them it doesn't come up. The emulator's `host:` works because it's the
emulator's and no module's, so it's there for any IOP; ps2mcp's on a console is a module's
device and would be gone.

**So stage A as written has no source for its image on a console.** What a newly started
IOP of Sony's can read is `rom0:` and a disc in the drive. That leaves:

- **A disc the drive will read with the image on it.** This console has a modchip, for
  development, and reads a CD-R; there's nothing here to write one with (Naomi,
  2026-12-14). So stage A waits on a way to write a disc, and nothing else of it is
  worth building until then.
- **Not restarting at all:** Tabula's code loaded beside Sony's modules as modules of
  other names. It replaces nothing, so it shows only that the code runs on the hardware,
  which the tests' own modules would show as well.
- **Stage C's first step,** putting modules in memory by our own hand and not the ROM's.
  That's the IOP's hand-over, with all it needs.

Stage B needs none of this: its restart names no image of ours.

## What a third watch found: UDNL loaded as a module reads any device

*Watched, 2026-12-15, under BIOS 1.10 and 1.60, by two more runs of `scripts/image-test`.*
The first watch asked for the restart the way a program's library does, by the link's
command with a text. A program can also have the running IOP load `rom0:UDNL` as it loads
any module, with the image's name as the module's argument. Then UDNL runs on the IOP
that's there, with every device that IOP has:

| How | The image | The device is opened | The IOP comes back | The interrupt manager's code |
|---|---|---|---|---|
| UDNL loaded as a module | the emulator's `host:` | | yes | 4,736: Tabula's |
| UDNL loaded as a module | `img:`, a module's own device | yes: opened, its size asked | yes | 4,736: Tabula's |

**So stage A has a source for its image on a console after all:** any device a module
has added, which on the console includes ps2mcp's `host:` and a device of our own that
holds the image in memory. No disc is needed. What stage A still needs is ps2mcp back
afterwards without undoing it: its loader's cold start asks for a plain restart, which
would put the ROM's modules back, so decision 2 below, or the monitor's modules brought
by some other way, still stands.

It doesn't put the core on a console: the image stands in for modules of the ROM's list
by name, under Sony's start, and the core isn't built as those
([iop-handover.md](iop-handover.md)).

## What the second watch found

*Watched, 2026-12-14, in the emulator: Tabula's kernel handed the EE under BIOS 1.10, with
Sony's IOP kept, as on the console.* Stage B's two questions.

**LoadExecPS2 through Tabula's EELOAD and Sony's IOP:** `scripts/loadexec-test --bios
<1.10> --handover` gives 46 of the record's 49 lines, the three that differ being the name
the hand-over gives its first program. It gave 5 at first, and three things were wrong,
each from having met only Tabula's own core:

- **EELOAD asked for the loading service once.** Sony's IOP says it has started before its
  list reaches that service, so the one asking found nothing and no program was ever
  loaded. It asks until the service is there, as a program's library does.
- **OSDSYS waited for the IOP's flag for having started,** which under a hand-over was put
  down long before. It doesn't wait when the link's word 2 says commands were started.
- **OSDSYS asked the IOP to say remote calls were ready, which Sony's says once** for each
  time it starts, to the first that asks. It asks only when word 2 says nobody has.

**A game:** `build/console/tabula-disc.elf` is the hand-over with Tabula's OSDSYS as its
first program, which reads the disc's SYSTEM.CNF through Sony's file service and starts
its program by LoadExecPS2. All ten games of the census start that way and show their
pictures, with nothing from the kernel about a call it hasn't got or an exception: the
first game through its three steps into a fight at 48 pictures a second, the other nine
left for 75 seconds with no presses.

So stage B's part that can be rehearsed is rehearsed. What a console adds is what the
emulator hasn't got: real timing, a real drive, and the button at the end.

## The order proposed (as first written)

**A, then B, and C only after both.** A is small, uses what's been tested most, and its
failures are the kind the emulator can explain. B needs almost nothing built but costs
the button every time, so it's worth one or two sittings when there's a kernel worth
showing, not a way of working. C is a milestone of its own: it needs a monitor that
doesn't depend on Sony's IOP, which design.md left open, and that's where its design
would have to start.

## What's to be watched in the emulator first

None of this needs the console, and all of it comes before any try is asked for.

1. ~~When Sony's BIOS reads a restart's image.~~ Watched: by the IOP that starts (above).
2. ~~`scripts/loadexec-test`, and a census game, with Tabula's kernel handed the EE under
   Sony's BIOS.~~ Watched: all ten games start (above).
3. The module tests run as ps2mcp would run them, a module loaded on an IOP that's
   already up, in place of the emulator's own loading.
4. What ps2mcp's modules import that the core hasn't got, counted as the census counts a
   game's: C's size.

## Decisions that are Naomi's

1. **The order:** A, B, C as proposed, another, or none of it yet.
2. **A change to ps2mcp for stage A:** a cold start that takes the restart's text, so the
   loader comes back over an IOP restarted with an image. It's her tool.
3. **Tabula's code inside Sony's IOP on the console.** She agreed to it in the emulator
   (2026-12-13). On the console it's the same thing with real hardware under it, and it's
   asked again here.
4. **Stage B's cost:** a sitting where every try ends with the button and what's seen is
   what's on the screen.
5. **Whether C is wanted at all before the monitor's own design.**
