# Project Tabula

An open replacement BIOS for the PlayStation 2, written from measurements.

It's named for the clean slate: every program it starts finds the console's hardware in the
same documented state. It's meant to do three things, in this order:

1. **Serve measurement.** A known start state, and a debugger in the kernel, for the probes
   that [Project Emotion](https://github.com/ooPo/project-emotion) runs on a real console
   and holds its emulator to.
2. **Run with nothing of Sony's.** An emulator given this image needs no BIOS dumped from a
   console.
3. **Run games,** by keeping the interfaces they use, with improvements they can't see and
   others that new programs can ask for.

Like Project Emotion, it's documentation first: what Sony's BIOS does, asked of a real
console and written down, and then a BIOS that does what the pages say.

**The EE's kernel runs its first programs.** The image builds, in the format Sony's ROMs
use, and Project Emotion's emulator boots it with nothing of Sony's: the reset loads the
EE's kernel, and the kernel loads the image's `OSDSYS` and runs it in user
mode, with threads, semaphores, interrupt and DMA handlers, alarms, SetSyscall, ExecPS2, LoadExecPS2 and the calls of the link to the IOP. Seventeen probes that
a console's kernel answered get the same answers from Tabula's.
The IOP has a first core of Tabula's own, which a program's start and its printing go
through: eighteen probes run as they're built for a console (`make whole`), one of them reading
the ROM's files. It loads a module, gives it threads, and has the few libraries one calls
([docs/iop/modules.md](docs/iop/modules.md), [docs/iop/threads.md](docs/iop/threads.md),
[docs/iop/sifcmd.md](docs/iop/sifcmd.md), [docs/iop/interrupts.md](docs/iop/interrupts.md),
[docs/iop/sifman.md](docs/iop/sifman.md), [docs/iop/semaphores.md](docs/iop/semaphores.md),
[docs/iop/devices.md](docs/iop/devices.md), [docs/iop/memory.md](docs/iop/memory.md), [docs/iop/dmacman.md](docs/iop/dmacman.md),
[docs/iop/timers.md](docs/iop/timers.md), [docs/iop/vblank.md](docs/iop/vblank.md)), and two drivers of its own, for the port the pads are on
([docs/iop/sio2man.md](docs/iop/sio2man.md)) and for reading a disc ([docs/iop/cdvdman.md](docs/iop/cdvdman.md)), whose files it finds by name ([docs/iop/cdrom.md](docs/iop/cdrom.md)); and it says what's on a memory card
([docs/iop/card.md](docs/iop/card.md)). A program starts another from a file, with the IOP
started again on the way ([docs/ee-kernel/loadexec.md](docs/ee-kernel/loadexec.md)), and from the reset a disc's program is started ([docs/osdsys.md](docs/osdsys.md)).
Its EE kernel has run on one console, an SCPH-30001, started from the host with that console's
own IOP kept, and there the seventeen probes of `make test` get that console's own answers ([docs/console.md](docs/console.md)).
Its IOP's side has run on none.

- [docs/design.md](docs/design.md): what's agreed and what's open.
- [docs/start-state.md](docs/start-state.md): what a program finds in the hardware when it starts, and the table.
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
answers are the console's (`scripts/probe <name> --tabula` for one).

| Folder | What's in it |
|---|---|
| `rom/` | The reset: the first instructions either processor runs, and the loading of the kernel |
| `ee/` | The EE's kernel ([docs/ee-kernel/kernel.md](docs/ee-kernel/kernel.md)) |
| `console/` | The program that puts the kernel in place of Sony's on a console ([docs/console.md](docs/console.md)): tried in the emulator only so far |
| `eeload/` | EELOAD, the program the kernel runs to start another from a file ([docs/ee-kernel/loadexec.md](docs/ee-kernel/loadexec.md)) |
| `probes/` | Programs that ask a kernel what its calls do: the specification (`make probes`) |
| `tests/results/` | What a console's kernel answered each probe: the record |
| `tools/` | `mkrom`, which packs a ROM image and lists one |
| `scripts/` | `probe`, which runs a probe against its record; `census`, which writes the census; `ps2dev`, the toolchain's container |
| `experiments/` | One-off measurements, by date, each with what a console answered |

## Relatives

- [Project Emotion](https://github.com/ooPo/project-emotion), an emulator and a set of
  hardware measurements, is where the specification will be recorded and the image first
  run.
- [ps2mcp](https://github.com/ooPo/ps2mcp) reaches a console's memory, runs programs on it
  and debugs them. Tabula's monitor is meant to speak its protocol.

## What it won't hold

No code, data or keys of Sony's, and nothing taken from disassembling Sony's BIOS. What
Sony's kernel does is learnt by asking a console, with programs kept here.

## Licence

BSD 3-Clause; see [LICENSE](LICENSE).
