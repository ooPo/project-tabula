# Project Tabula

An open replacement BIOS for the PlayStation 2, written from measurements.

It's named for the clean slate: every program it starts finds the console's hardware in the
same documented state. It's meant to do three things, in this order
([docs/design.md](docs/design.md)):

1. **Document the BIOS:** what a PlayStation 2's system software does, measured on a
   console or watched under Sony's BIOS in an emulator.
2. **Be a BIOS for emulators** with nothing of Sony's: an emulator given this image needs
   no BIOS dumped from a console, and games run on it by the interfaces they use.
3. **Serve measurement on a console.** Its kernel, put in place of Sony's there, gives the
   probes that [Project Emotion](https://github.com/ooPo/project-emotion) holds its
   emulator to a start that's known and the same every time.

The debugger, on a console and for an emulator, is [ps2mcp](https://github.com/ooPo/ps2mcp),
and Tabula has none of its own. A general replacement on hardware and enhancements are for
later, if at all.

Like Project Emotion, it's documentation first: what Sony's BIOS does, asked of a real
console and written down, and then a BIOS that does what the pages say.

**It runs ten games in an emulator, and its kernel has run on a console.** The image
builds, in the format Sony's ROMs use, and Project Emotion's emulator boots it with nothing
of Sony's: the reset loads the EE's kernel and the IOP's core, and the kernel runs the
image's `OSDSYS`, which starts the program a disc names ([docs/osdsys.md](docs/osdsys.md)).
The ten games of the census ([docs/census.md](docs/census.md)) all start and run on it,
each held against the same game under Sony's BIOS by its steps of input, its modules'
lines and its picture ([docs/milestone-3.md](docs/milestone-3.md),
[docs/iop/pieces.md](docs/iop/pieces.md)). That's as far as each was taken, minutes at
most, not a game played through.

**The EE's kernel** answers the system calls the census's games and probes make, and no
more: threads, semaphores, interrupt and DMA handlers, alarms, SetSyscall, ExecPS2,
LoadExecPS2, the display's calls and the calls of the link to the IOP, with the TLB a
console's kernel has. Twenty-one probes get from it the answers recorded for them
(`make test`): twenty asked of a console, one watched in the emulator, and one of a choice of Tabula's own.

**The IOP's core** is one piece of Tabula's own: it loads modules, gives them threads,
and has the libraries they call ([docs/iop/modules.md](docs/iop/modules.md),
[threads](docs/iop/threads.md), [semaphores](docs/iop/semaphores.md),
[interrupts](docs/iop/interrupts.md), [memory](docs/iop/memory.md),
[heap](docs/iop/heap.md), [timers](docs/iop/timers.md), [vblank](docs/iop/vblank.md),
[dmacman](docs/iop/dmacman.md), [sifman](docs/iop/sifman.md),
[sifcmd](docs/iop/sifcmd.md), [devices](docs/iop/devices.md),
[excepman](docs/iop/excepman.md)). It has drivers of its own
for the port the pads are on ([sio2man](docs/iop/sio2man.md)) and for reading a disc
([cdvdman](docs/iop/cdvdman.md)), whose files it finds by name
([cdrom](docs/iop/cdrom.md)), and it says what's on a memory card without writing to one
([card](docs/iop/card.md)). A program starts another from a file, with the IOP started
again on the way ([docs/ee-kernel/loadexec.md](docs/ee-kernel/loadexec.md)), and a game
restarts the IOP with an image of newer modules from its disc
([restart](docs/iop/restart.md)).

**Nine of the ten games replace the core itself,** with a LOADCORE of their own that
loads everything and takes from the ROM only the few names their image leaves out. For
those the image has thirteen small module files
([corestart](docs/iop/corestart.md), [pieces](docs/iop/pieces.md)), each checked by
standing in for Sony's module of its name inside Sony's BIOS in the emulator.

**On a console,** an SCPH-30001, the EE's kernel has run started from the host with that
console's own IOP kept, and there the seventeen probes got the console's own answers
([docs/console.md](docs/console.md)), most lately on 2026-12-14 with the kernel as it
stood that day. The IOP's side has run on no console.

**What it hasn't got:** a browser or settings in `OSDSYS`; writing to a memory card; card
authentication, which it won't have ([secrman](docs/iop/secrman.md)); sound, network or
USB modules, which games bring themselves; and whatever no game of the census and no probe
has asked for, which stops with a line that says what was asked.

- [docs/design.md](docs/design.md): what's agreed and what's open.
- [docs/start-state.md](docs/start-state.md): what a program finds in the hardware when it starts, and the table.
- [docs/monitor.md](docs/monitor.md): a monitor that doesn't need Sony's IOP: a design, written 2026-12-14 and shelved 2026-12-15.
- [docs/iop-handover.md](docs/iop-handover.md): how Tabula's IOP core gets into a console's memory in place of Sony's: a design, written 2026-12-14, running in the emulator, and shelved 2026-12-15.
- [docs/console-iop.md](docs/console-iop.md): the IOP's side on a console: a design, written 2026-12-14 and shelved 2026-12-15.
- [docs/console.md](docs/console.md): milestone 2, Tabula's kernel on a console: a design, agreed 2026-12-12.
- [docs/romver.md](docs/romver.md): what the image says of its version and region.
- [docs/census.md](docs/census.md): what ten games and Project Emotion's probes ask of
  Sony's BIOS, which is the extent of what Tabula has to answer.
- [docs/discoveries.md](docs/discoveries.md): what's found on the way.
- [docs/ee-kernel/](docs/ee-kernel/): what Sony's kernel does, a page for each family of
  calls, each asked of a console by a probe and kept as a record. So far:
  [semaphores](docs/ee-kernel/semaphores.md), [threads](docs/ee-kernel/threads.md),
  [interrupt and DMA handlers](docs/ee-kernel/interrupts.md),
  [SetSyscall](docs/ee-kernel/setsyscall.md), [ExecPS2](docs/ee-kernel/exec.md),
  [LoadExecPS2](docs/ee-kernel/loadexec.md),
  [alarms](docs/ee-kernel/alarms.md), [the display's calls](docs/ee-kernel/display.md),
  [the SIF calls](docs/ee-kernel/sif.md),
  [what it leaves the hardware as](docs/ee-kernel/hardware.md),
  [the GS's first page](docs/ee-kernel/gs-page.md),
  [a program's exception handlers](docs/ee-kernel/vhandlers.md),
  [how long its calls take](docs/ee-kernel/speed.md) and
  [what a started program finds](docs/ee-kernel/start.md).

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
kernel and the IOP's core together, with the IOP's tests.

| Folder | What's in it |
|---|---|
| `rom/` | The reset: the first instructions either processor runs, and the loading of the kernel |
| `ee/` | The EE's kernel ([docs/ee-kernel/kernel.md](docs/ee-kernel/kernel.md)) |
| `console/` | The program that puts the kernel in place of Sony's on a console ([docs/console.md](docs/console.md)): tried in the emulator only so far |
| `eeload/` | EELOAD, the program the kernel runs to start another from a file ([docs/ee-kernel/loadexec.md](docs/ee-kernel/loadexec.md)) |
| `osdsys/` | OSDSYS, the first program: it starts the one a disc names ([docs/osdsys.md](docs/osdsys.md)) |
| `iop/` | The IOP's core, and in `iop/modules/` the module files for a game that brings its own ([docs/iop/pieces.md](docs/iop/pieces.md)) |
| `probes/` | Programs that ask a kernel what its calls do: the specification (`make probes`) |
| `tests/results/` | What a console's kernel answered each probe: the record |
| `tests/` | The IOP's tests, each a module or a program with what Sony's BIOS was watched to print |
| `tools/` | `mkrom`, which packs a ROM image and lists one |
| `scripts/` | `probe`, which runs a probe against its record; `module-test` and `pieces-test`, for the IOP's; `game-test`, which runs a game on Tabula and under Sony's BIOS side by side; `census`, which writes the census; `missing-imports`, which says what modules ask for that the core hasn't; `ps2dev`, the toolchain's container |
| `experiments/` | One-off measurements, by date, each with what a console answered |

## Relatives

- [Project Emotion](https://github.com/ooPo/project-emotion), an emulator and a set of
  hardware measurements, is where the specification will be recorded and the image first
  run.
- [ps2mcp](https://github.com/ooPo/ps2mcp) reaches a console's memory, runs programs on it
  and debugs them. It's Tabula's debugger too.

## What it won't hold

No code, data or keys of Sony's, and nothing taken from disassembling Sony's BIOS. What
Sony's kernel does is learnt by asking a console, with programs kept here.

## Licence

BSD 3-Clause; see [LICENSE](LICENSE).
