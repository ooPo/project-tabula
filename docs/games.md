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
- **The disc's files, in the order each was first read,** with times counted from where
  the game's own program starts to load. The same files in the same order is the same way
  through the game; how many there are is how far it got. Sony's shows its own screens
  between the disc's `SYSTEM.CNF` and the program, and Tabula shows none, so nothing before
  the program can be compared by time.
- **Every run of sectors read one after the other,** by its file and where in the file it
  starts, in order. This is what says two runs of a game went the same way when the game
  keeps everything in a few large files. A run that comes at a slightly different moment
  in one would put every later one out of step, so the two lists are matched as two texts
  are, and what's counted is how many runs are the same places in the same order.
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

**The clock has to start where the program's loading does.** Sony's first program reads
the first sectors of the disc's program, then asks for it to be loaded, and the IOP is
restarted in between; Tabula's doesn't look first. Counted from the program's first read,
Sony's came out 0.1 to 1.0 s behind, a different time for each disc, and a first account here put it down to Sony's reading a
DVD's program twice and reading the disc's key. That was wrong: the emulator's log of
each run of sectors (`ps2emu --watch-disc`) shows the first look, the gap, and then one
pass over the file. `scripts/game-test` now counts from the program's last read from its
first sector before any other file is read.

**A program's loading itself, from there to the game's next file:**

| | Tabula | Sony's 1.60 |
|---|---|---|
| Tekken 5 (demo), a CD | 0.35 s | 0.42 s |
| Okami, a DVD | 0.95 s | 1.60 s |

Tabula is sooner because it reads the parts of the file that are loaded and Sony's reads
the whole file: Okami's is 7.6 MB, of which half is loaded. A game can't tell: its program
isn't running yet.

**It took three changes to get there** (2026-12-15, [iop/cdrom.md](iop/cdrom.md)): a CD's
program took 1.43 s before them. The core's loader read a sector at a time, at a DVD's
speed setting on a CD, went back to the file's start for each part's header, and copied
every byte once more to send it.

**Sony's doesn't read a game's image of modules straight through.** It reads from the
image's start, and then from 134 or so sectors in: the one place in a run of Okami where
the two differ in what they read, of 55. Tabula reads the image whole. Not looked into.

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
- What Sony's reads of a game's image of modules, and in what order.
- What Sony's BIOS 1.10, the console's, does to load a program: the watch above is 1.60's.
