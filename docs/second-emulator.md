# A second emulator

Everything Tabula does away from a console had been seen in one emulator, Project
Emotion's, which is written beside it. This page is what its image does in another,
PCSX2, and what that showed of Tabula. It judges Tabula and nothing else: nothing of
PCSX2's is read but what it prints, nothing is timed against Project Emotion's, and
neither emulator is ranked by the other.

**State, 2026-12-31:** the image boots there to its first screen, and two of the census's
games start on it. One fault of Tabula's was found and mended on the way.

**Held by:** nothing yet. `scripts/second-emulator` runs it; no check does.

## Running it

    scripts/second-emulator --until "screen first"
    scripts/second-emulator --disc <image> --seconds 75 --picture build/second/game.png

PCSX2 isn't in this repository. The script looks for it at `$PCSX2`, or
`~/Applications/pcsx2`, as an unpacked AppImage made portable, so that all it keeps stays in
that folder; the script's top says how. It was 2.8.2 here. The script writes the few
settings it needs before each run: the fast start off, which would skip the BIOS; the
image's name; no sound; its consoles' lines kept; its software renderer. PCSX2 has no way
to run without a display, so it's given one of its own, and a picture is of that display.
Pictures are a game's and aren't kept.

## What the image needed

Nothing. PCSX2 took `build/tabula.bin` as it's built, read its version file as "USA
v02.00", and made the two files it keeps beside a BIOS itself, for the settings and the
drive's controller.

## What was seen

| | In PCSX2 | In Project Emotion |
|---|---|---|
| The image alone | the kernel's line, "nothing to start", the first screen | the same |
| Katamari Damacy | starts, and asks about the memory card | the same screen |
| Tekken Tag Tournament's demo | starts, and plays its fight | the same |

Katamari Damacy starts the IOP again from an image of its own, so what runs under it then
is Sony's, from its disc. Tekken Tag Tournament's demo doesn't: it loads its modules onto
Tabula's core, and ran on it there.

## The differences, and whose each is

- **Tabula's, mended: the first screen never came.** The first program loaded the cards'
  and the pad's modules and asked once for each one's service; both answers were "none",
  and it gave up. A module registers its service from a thread of its own, which the call
  that loads the module doesn't wait for. In Project Emotion's emulator that thread had
  always run by the time the question arrived, and in PCSX2 it hadn't. Neither is wrong:
  how soon is the machine's to say. A game's library asks in a loop, and Tabula's loader
  did already; the first program does now too (`bind_waiting`, `eeload/link.h`).
- **Neither's: Tabula's IOP's lines don't come.** They're printed through a port that's
  Project Emotion's alone (`iop/registers.h`), where a console has nothing. So the IOP's
  two lines of a start aren't seen in PCSX2, and what the IOP does there is known by what
  the EE gets back from it.
- **PCSX2's: a cue sheet isn't a disc to it.** It takes the image beside the sheet.
- **PCSX2's: it warns that it can't find a list of threads** in the BIOS, for its own
  debugger's use. It looks for Sony's.
- **Not settled: five seconds pass before "nothing to start"** with no disc. Tabula's drive
  server waits for the drive to say it's ready, and PCSX2's drive takes that long to say
  there's no disc. What Sony's own does with those seconds there hasn't been looked at.

## Open

- The other eight games of the census.
- A check that holds it: the script run by `make`, where PCSX2 is installed.
- The IOP's lines by a way a second emulator shows.
