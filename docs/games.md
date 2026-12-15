# The ten games, against Sony's

**State, 2026-12-15:** each of the census's ten games was run on Tabula's image and under
Sony's BIOS 1.60 side by side in Project Emotion's emulator, for two to twelve minutes of
the game's own time. **On all ten, every step of input came on both, the disc's files were
first read in the same order, the games' modules printed the same lines, and Tabula
stopped nowhere.** Nothing was played through. This is milestone 4 of
[plan.md](plan.md), and where it stands.

*Watched, not measured:* everything here is in the emulator. Nothing of a game is kept:
names of files and counts only.

## How two runs are compared (`scripts/game-test`)

A game's disc and its steps of input are Project Emotion's. Each step waits for something
the game does, so the same steps mean the same thing under either BIOS.

- **The steps:** whether each came, and the time from each to the next.
- **The disc's files, in the order each was first read,** with times counted from the
  first read of the game's own program. The same files in the same order is the same way
  through the game; how many there are is how far it got. Times are counted from the
  program because Sony's shows its own screens between the disc's `SYSTEM.CNF` and the
  program, and Tabula shows none.
- **The lines the game's own modules print** on the IOP's console: each on Tabula has to
  be one that came under Sony's.
- **What Tabula says of itself:** a line for anything asked that it hasn't got, and a stop.
- **A picture** some seconds after the last step, by how many pixels differ. A picture
  that moves needn't be the same, and most of these move.

## The runs of 2026-12-15

| Game | Disc | Steps come, both | Files first read, both, in the same order | Times differ by at most | Run past the last step, or the program |
|---|---|---|---|---|---|
| Tekken Tag Tournament (demo) | CD | 3 of 3 | 9 | 0.29 s | 60 s |
| Tekken 5 (demo) | CD | none to make | 4 | 0.14 s | 120 s |
| Disgaea | CD | none | 6 | 0.42 s | 120 s |
| Okami | DVD | none | 7 | 1.15 s | 120 s |
| Shadow of the Colossus | DVD | none | 16 | 0.30 s | 120 s |
| Jak: The Lost Frontier | DVD | none | 23 | 0.41 s | 120 s |
| Sega Genesis Collection | DVD | 12 of 12 | 10 | 1.57 s | 30 s |
| Gran Turismo 4 | DVD | 32 of 32 | 28 | 0.33 s | 30 s |
| Katamari Damacy | DVD | 212 of 212 | 5 | 1.82 s | 30 s |
| Final Fantasy X | DVD | 105 of 105 | 9 | 1.19 s | 30 s |

What Tabula said of itself, all of it known and none of it a stop: one game's modules
import ten of ioman's functions that aren't written and never call them, and ask eighteen
times for a server Sony's hasn't got either ([iop/pieces.md](iop/pieces.md)); two games
ask the ROM's file service for a call it hasn't got, which Sony's answers with 0, and so
does Tabula.

## Where the times differ, and why

**A program on a DVD starts about a second sooner on Tabula, and it's meant to stay so.**
Watched for one game under BIOS 1.60, by the emulator's log of the drive's registers
while the program loaded: Sony's reads the first sectors of the program's file, sends the
drive the command that reads the disc's key, and then reads the file through, twice the
sectors Tabula reads, with the DVD's own read command. Tabula reads the file once, as a
file, and never asks for a key: it writes no cryptography ([design.md](design.md)). So
Okami's program is at its next file 1.5 s after its first read on Tabula and 2.6 s under
Sony's, and the games with the largest differences above are the ones on DVDs with large
programs or more than one program to start. A game can't tell: its program isn't running
yet. For a program on a CD, Sony's was seen to do neither.

**A program on a CD took twice as long on Tabula until 2026-12-15,** and is now within
0.14 s ([iop/cdrom.md](iop/cdrom.md)): the first thing this comparison found.

**What's left, 0.1 to 0.4 s, isn't explained.** It's there by the game's second file,
before the game has done much, so it's in the start of a program or the IOP's restart.

## What this doesn't show

- **Little about games that keep everything in a few large files.** Final Fantasy X reads
  its last new file 2.2 s in, of twelve minutes. For those the steps are the evidence, and
  many of a game's steps are waits of a set time, which come whatever the game does.
- **The pictures.** A while after the last step the two runs' pictures differed in 3% of
  pixels for Katamari Damacy, 8% for Shadow of the Colossus, 15% for Final Fantasy X, a
  third for Jak, and nearly all for the rest. The runs are a fraction of a second apart
  by then and the pictures move, so that says little either way.
- **Sound, the memory card being written, and anything past the first minutes.**

## Open

- A finer trace than files' first reads: every read's place on the disc, in order, would
  say whether two runs of a game with large files went the same way.
- A picture compared where it's still, not at a set time.
- The 0.1 to 0.4 s Tabula is ahead or behind at a game's second file.
- What Sony's BIOS 1.10, the console's, does to load a program from a DVD: the watch above
  is 1.60's.
