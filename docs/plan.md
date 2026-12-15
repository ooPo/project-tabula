# Plan

Where the work stands. What Tabula is and its rules are in [design.md](design.md).

## Milestones

Agreed 2026-12-15. An earlier table numbered them differently; the designs in
[history/](history/README.md) use the earlier numbers.

| | What | Done when | State |
|---|---|---|---|
| 0 | The census: what games and probes ask of a BIOS | the extent is written down | Done, 2026-12-07: [census.md](census.md) |
| 1 | The EE's kernel, the loader and the least of an IOP, in the emulator | Project Emotion's hardware suites give the same with no ROM of Sony's | Done, 2026-12-12: 260 of 299 suites as the console, the same ones as under Sony's BIOS |
| 2 | The kernel on a console, for probing | probes run under it on the console and match the record, with ps2mcp brought back after each | Done, 2026-12-14: [console.md](console.md) |
| 3 | The IOP's core in the emulator | every module test passes, and games start with nothing of Sony's | Done, 2026-12-13: the ten games of the census all start |
| 4 | **Games in the emulator** | the census's ten games run as they do under Sony's BIOS, held to it by their steps of input, their modules' lines and their pictures | **The work now.** All ten run so for two to twelve minutes ([games.md](games.md)); none is played through |
| 5 | The documentation complete for what 0 to 4 touched | every interface used has its page and its record | Goes on beside 4 |

## What's checked, and how

| Command | What it holds |
|---|---|
| `make check` | The image boots in the emulator |
| `make test` | The kernel gives 22 probes the answers on record: 20 measured on the console, one watched, one of a choice of Tabula's own |
| `make whole` | The same probes with the IOP's core under them, and the IOP's tests: the module tests, the disc, the start from the reset, a restart with an image, LoadExecPS2 |
| `make handover` | The probes under Sony's BIOS 1.10 with Tabula's kernel handed the EE, as on a console |
| `make startstate`, `make reboot` | The start state, and the reboot |
| `scripts/game-test <game>` | A game on Tabula and under Sony's BIOS, side by side |
| `scripts/pieces-test` | Each module file standing in for Sony's of its name, inside Sony's BIOS |

All run in Project Emotion's emulator. Nothing here runs on a console by itself: each try
there is asked for ([console.md](console.md)).

## Open

One list, collected from the pages. Each page has its own in more detail.

**Games (milestone 4):**

- How far each of the ten runs before it first differs from the same game under Sony's:
  in two to twelve minutes each, five read their discs the same way but for the BIOS's
  own reads, three choose something else to show after a minute, likely by the time,
  and two make a read twice, one of them shown to be because Tabula's kernel calls are
  quicker than Sony's: whether they should take Sony's time is to decide
  ([games.md](games.md)).
- What the census can't tell apart: the files the BIOS's own programs open on the way to a
  game, and a game's own.
- `OSDSYS` starts the disc's program and has nothing else: no browser, no settings
  ([osdsys.md](osdsys.md)).
- The memory card: formatting and the newer protocol (`XMCMAN`) in Tabula's own module
  ([iop/card.md](iop/card.md)); and in games, why two of Gran Turismo 4's saved files
  differ from Sony's run, a save loaded again, and the `history` Sony's first program
  writes at each game's start, which Tabula's doesn't ([games.md](games.md)).
- `scripts/pieces-test` fails on the two newest module tests, found 2026-12-15 when it
  was next run: `frombuffer` doesn't build in that form, and `traps` prints 1 line of 33
  over Tabula's pieces inside Sony's BIOS. Both pass on Tabula's own image. Not looked into.
- What SIFINIT is for, and what Sony's REBOOT does under a game's own core: no game
  missed either ([iop/pieces.md](iop/pieces.md)).

**The kernel:**

- An interrupt's way in and out is slower than Sony's ([ee-kernel/speed.md](ee-kernel/speed.md)).
- What a console does with a write to file 2 when no file has that number.

**On a console:**

- One probe's record is watched and never measured: `deci2`, whose calls stopped Sony's
  kernel in the emulator ([console.md](console.md)).
- What each loader leaves after the kernel has set the start state: only ps2mcp's marks
  are read ([start-state.md](start-state.md)).
- Why one probe, `thread`, stopped once under the plain build and never again
  ([console.md](console.md)).
- Other consoles: everything measured is one SCPH-30001 with BIOS 1.10.

**Shelved with the console's IOP** ([history/](history/README.md)): the IOP's
instruction cache at a hand-over, a game's restart of the IOP watched on a console, and
the decisions those designs left with Naomi.
