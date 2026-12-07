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

**Nothing of the BIOS is built yet.** This repository holds the design, which is
[docs/design.md](docs/design.md): what's agreed and what's open, and the first measurement,
[docs/census.md](docs/census.md): what ten games and Project Emotion's probes ask of Sony's
BIOS, which is the extent of what Tabula has to answer. What's found on the way is in
[docs/discoveries.md](docs/discoveries.md).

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
