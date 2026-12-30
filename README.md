# Project Tabula

The PlayStation 2's BIOS, documented and written again with nothing of Sony's in it.

It's named for the clean slate: every program it starts finds the console's hardware in the
same documented state. It does three things, in this order
([docs/design.md](docs/design.md)):

1. **Documents the BIOS:** what a PlayStation 2's system software does, measured on a
   console or watched under Sony's BIOS in an emulator.
2. **Is a BIOS for emulators.** An emulator given this image needs no BIOS dumped from a
   console, and games run on it by the interfaces they use.
3. **Serves measurement on a console.** Its kernel, put in place of Sony's there, gives the
   probes that [Project Emotion](https://github.com/ooPo/project-emotion) holds its
   emulator to a start that's known and the same every time.

## Where it stands

**Ten games start and run on it in an emulator, and its kernel has run on a console.** In
an emulator the image boots with nothing of Sony's, and each game of the census is held
against the same game under Sony's BIOS 2.00 for two to twelve minutes. On two consoles,
an SCPH-30001 and an SCPH-70011, the kernel takes the EE from Sony's, and probes get
there the answers the console's own kernel gave.

**With no disc to start, it shows the memory cards and the console's settings** on screens
of its own ([docs/osdsys.md](docs/osdsys.md#the-screens) has the rest of them):

![A memory card's saves, in Tabula's browser](docs/pictures/card.png)

**[docs/features.md](docs/features.md) has every part of a BIOS with where Tabula is on
it and what holds that,** and is the one place the state is kept.
[docs/plan.md](docs/plan.md) has the milestones, what's checked and what's open.

## How it's made

Nothing is written before the real thing has been asked. No code, data or keys of Sony's
are here, and nothing taken from disassembling Sony's BIOS. Every page says how each fact
was come by, and Tabula is held to the kept answers by its tests.

**Six words these pages lean on** ([docs/glossary.md](docs/glossary.md) has the rest):

| | |
|---|---|
| **Measured** | A console answered a small program kept here |
| **Watched** | Seen in Project Emotion's emulator running Sony's BIOS: weaker than measured |
| **A record** | The kept answers, which Tabula is held to |
| **The census** | What ten games and the probes were counted asking of Sony's BIOS: the extent of what Tabula answers |
| **A piece** | A part of Tabula's IOP core that's also a module file in the ROM, for a game that brings its own core |
| **The hand-over** | Putting Tabula's kernel in the place of Sony's on a running console |

**The EE's kernel** answers the system calls the census's games and probes make, and no
more. Thirty-three probes get from it the answers on record (`make test`).

**The IOP's core** is one piece of Tabula's own: it loads modules, gives them threads, and
has the libraries they call, with drivers of its own for the pads' port and the disc.

**Nine of the ten games replace the core itself,** with an image of newer modules from
their disc that takes from the ROM only the few names it leaves out. For those the image
has thirteen small module files, each checked by standing in for Sony's module of its
name inside Sony's BIOS in the emulator.

## The documentation

| | |
|---|---|
| [docs/design.md](docs/design.md) | What Tabula is, what it won't hold, and how it's specified |
| [docs/features.md](docs/features.md) | Every part of a BIOS, where Tabula is on it, and what holds that |
| [docs/plan.md](docs/plan.md) | Milestones, the checks, and the way to what's open on each page |
| [docs/README.md](docs/README.md) | How these pages are kept true: what each opens with, and the check that holds them |
| [docs/glossary.md](docs/glossary.md) | The words these pages use, and the names others use for the same things |
| [docs/discoveries.md](docs/discoveries.md) | What was found on the way that wasn't expected, as it happened |
| [docs/census.md](docs/census.md) | What ten games and Project Emotion's probes ask of Sony's BIOS: the extent of what Tabula has to answer |
| [docs/games.md](docs/games.md) | The ten games on Tabula against Sony's: how they're compared, and where they differ |
| [docs/start-state.md](docs/start-state.md) | What a program finds in the hardware when it starts, and the table |
| [docs/console.md](docs/console.md) | The kernel on a console: how it gets there, what was measured, how the console is got back |
| [docs/osdsys.md](docs/osdsys.md), [docs/osdsys-screens.md](docs/osdsys-screens.md), [docs/romver.md](docs/romver.md) | The first program, the screens Sony's shows with no disc, and what the image says of its version and region |
| [docs/history/](docs/history/README.md) | Designs that are finished or were set aside, kept as written |

**What Sony's kernel does, and Tabula's** ([docs/ee-kernel/](docs/ee-kernel/)), a page for
each family of calls:
[the kernel as built](docs/ee-kernel/kernel.md),
[what a started program finds](docs/ee-kernel/start.md),
[threads](docs/ee-kernel/threads.md),
[semaphores](docs/ee-kernel/semaphores.md),
[interrupt and DMA handlers](docs/ee-kernel/interrupts.md),
[alarms](docs/ee-kernel/alarms.md),
[SetSyscall](docs/ee-kernel/setsyscall.md),
[ExecPS2](docs/ee-kernel/exec.md),
[LoadExecPS2](docs/ee-kernel/loadexec.md),
[the display's calls](docs/ee-kernel/display.md),
[the calls of the link to the IOP](docs/ee-kernel/sif.md),
[the debugger's call](docs/ee-kernel/deci2.md),
[a program's exception handlers](docs/ee-kernel/vhandlers.md),
[what it leaves the hardware as](docs/ee-kernel/hardware.md),
[the GS's first page](docs/ee-kernel/gs-page.md),
[how long its calls take](docs/ee-kernel/speed.md),
[the reboot](docs/ee-kernel/reboot.md),
[every call number and how far along it is](docs/ee-kernel/calls.md),
[nine small calls that answer](docs/ee-kernel/small.md), a plan put off,
[a note of what to start after one](docs/ee-kernel/recovery.md), and a design to agree,
[the way in thought through again](docs/ee-kernel/way-in.md).

**What Sony's IOP does, and Tabula's** ([docs/iop/](docs/iop/)):
[loading a module](docs/iop/modules.md),
[threads](docs/iop/threads.md),
[semaphores and alarms](docs/iop/semaphores.md),
[interrupts](docs/iop/interrupts.md),
[exceptions](docs/iop/excepman.md),
[memory](docs/iop/memory.md),
[the heap](docs/iop/heap.md),
[timers](docs/iop/timers.md),
[the vertical blank](docs/iop/vblank.md),
[DMA](docs/iop/dmacman.md),
[the link](docs/iop/sifman.md) and [its commands and calls](docs/iop/sifcmd.md),
[devices](docs/iop/devices.md),
[the pads' port](docs/iop/sio2man.md),
[the disc drive](docs/iop/cdvdman.md) and [a disc's files](docs/iop/cdrom.md),
[the memory card](docs/iop/card.md) and [its authentication](docs/iop/secrman.md),
[a restart with a game's image](docs/iop/restart.md),
[a start under a game's own core](docs/iop/corestart.md) and
[the module files for it](docs/iop/pieces.md).

## Building

`make` builds `build/tabula.bin`, the 4 MB image. It needs Docker, for the ps2dev toolchain's
container (`scripts/ps2dev`), which supplies the compiler and the linker and nothing else,
and Python, for `tools/mkrom`, which packs the image and documents its format.

`make check` boots the image in Project Emotion's emulator, taken to be built in
`../project-emotion` (`EMOTION=<folder>` says otherwise), and passes when the kernel's first
line comes:

    [info] console: tabula: the EE's kernel is up

`make test` asks Tabula's kernel what each probe asked a console's, and passes when the
answers are the console's (`scripts/probe <name> --tabula` for one). `make whole` asks the
kernel and the IOP's core together, with the IOP's tests. It asks twice: of the kernel as built, and of one with its
few routines in assembly left out, so that those and the C they stand for are held to
each other.

**What each check needs.** Nothing of Sony's is here, and the first two rows need none:

| | Needs |
|---|---|
| `make` | Docker and Python |
| `make check`, `make test` | Project Emotion's emulator, built. The image run is Tabula's alone |
| `make whole` | and the formatted memory card and the console's settings that Project Emotion's own checks make, which it makes under a BIOS of Sony's. The discs are made here, of nobody's files |
| `make handover`, `make iophandover`, `make startstate`, `make reboot` | and a BIOS image of your own console's, an SCPH-70011's 2.00, in Project Emotion's `bios` folder: Tabula's kernel or core is put in the place of Sony's while Sony's runs |
| `make sony`, `scripts/game-test`, `scripts/save-test`, `scripts/census` | and the games' discs, from your own copies, where Project Emotion keeps them |
| A probe on a console | a PlayStation 2 with [ps2mcp](https://github.com/ooPo/ps2mcp)'s loader running, and [docs/console.md](docs/console.md) read first: some probes can stop a console |

The records those checks hold Tabula to are kept here as text: a console's answers, and
the lines Sony's BIOS was watched to print. So `make test` says whether Tabula's kernel
still answers as a console's does without Sony's being there, and `make whole` the same
of the rest once a card has been formatted.

| Folder | What's in it |
|---|---|
| `rom/` | The reset: the first instructions either processor runs, and the loading of the kernel |
| `ee/` | The EE's kernel ([docs/ee-kernel/kernel.md](docs/ee-kernel/kernel.md)) |
| `console/` | The program that puts the kernel in place of Sony's on a console ([docs/console.md](docs/console.md)) |
| `eeload/` | EELOAD, the program the kernel runs to start another from a file ([docs/ee-kernel/loadexec.md](docs/ee-kernel/loadexec.md)) |
| `osdsys/` | OSDSYS, the first program: it starts the one a disc names, and shows the memory cards with none ([docs/osdsys.md](docs/osdsys.md)) |
| `iop/` | The IOP's core, and in `iop/modules/` the module files for a game that brings its own ([docs/iop/pieces.md](docs/iop/pieces.md)) |
| `probes/` | Programs that ask a kernel what its calls do: the specification (`make probes`) |
| `tests/results/` | What a console's kernel answered each probe: the record |
| `tests/` | The IOP's tests, each a module or a program with what Sony's BIOS was watched to print |
| `tools/` | `mkrom`, which packs a ROM image and lists one |
| `scripts/` | `probe`, which runs a probe against its record; `module-test` and `pieces-test`, for the IOP's; `game-test`, which runs a game on Tabula and under Sony's BIOS side by side; `save-test`, which has a game save and load its save on both; `screens-test`, which walks the first program's screens and looks at the card afterwards; `screens-pictures`, which takes the documentation's pictures of them; `kept-run`, which gives back what the same run of the emulator gave before, so that a check is only as long as what changed; `census`, which writes the census; `missing-imports`, which says what modules ask for that the core hasn't; `ps2dev`, the toolchain's container |
| `experiments/` | One-off questions, by date, each with what a console or Sony's BIOS in the emulator answered ([experiments/README.md](experiments/README.md)) |

## Relatives

- [Project Emotion](https://github.com/ooPo/project-emotion), an emulator and a set of
  hardware measurements. Everything here is run in it first, and its probes are what
  Tabula's known start is for.
- [ps2mcp](https://github.com/ooPo/ps2mcp) reaches a console's memory, runs programs on it
  and debugs them. It's how everything here gets to a console, and it's Tabula's debugger:
  Tabula has none of its own.

## Sources and credits

The code is this project's own, and what it does was asked of a console or of Sony's BIOS
running in an emulator. No code, data or keys of Sony's are here, and nothing was taken
from disassembling its BIOS ([docs/design.md](docs/design.md)).

- **[PS2SDK](https://github.com/ps2dev/ps2sdk)**, from the ps2dev community, under the
  Academic Free License 2.0. The probes and the tests are built with it, and it starts
  them and prints for them. Its public headers are read as documentation: the names and
  numbers of calls and the layouts of what's passed are its, and each page says so where
  it uses them. None of its code is in the kernel, the IOP's core or the first program,
  and its modules may be loaded as they're built, as any program's are.
- **The [ps2dev](https://github.com/ps2dev/ps2dev) toolchain**, by its container, is the
  compiler and the linker (`scripts/ps2dev`).
- **[Project Emotion](https://github.com/ooPo/project-emotion)** and
  **[ps2mcp](https://github.com/ooPo/ps2mcp)**, this project's relatives, run everything
  here: the first in an emulator, the second on a console.
- **The ten games** of the census are run from their discs and nothing of them is kept:
  names of files and counts only.

## Licence

BSD 3-Clause; see [LICENSE](LICENSE).
