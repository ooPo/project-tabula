# The ten games, against Sony's

The census's ten games on Tabula and under Sony's BIOS, side by side: how each is held to
the other, and where they part.

**State, 2026-12-27:** each of the census's ten games was run on Tabula's image and under
Sony's BIOS 2.00, the one Tabula is held to, side by side in Project Emotion's emulator,
for two to twelve minutes of the game's own time; the same runs were first made beside
1.60 on 2026-12-15, and gave the same account. **On all ten, every step of input came on both, the disc's files were
first read in the same order, the games' modules printed the same lines, and Tabula
stopped nowhere.** By every read of the disc, five went the same way but for reads of
the BIOS's own, three chose something different to show after a minute, and two had a
read on Tabula that Sony's run hadn't. Nothing was played through. This is milestone 4 of [plan.md](plan.md), which is done by what it's held by: the steps, the modules' lines and the pictures.

**Held by:** `scripts/game-test` and `scripts/save-test`, which need a BIOS of Sony's and
the games' discs: `make sony` runs a short set.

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
  starts, in order; a sector in no file, where a game keeps its data outside the disc's
  file system or a folder is read, counts by its place on the disc. This is what says two
  runs of a game went the same way when the game keeps everything in a few large files. A
  run that comes at a slightly different moment in one would put every later one out of
  step, so the two lists are matched as two texts are, and what's counted is how many
  runs are the same places in the same order.
- **The lines the game's own modules print** on the IOP's console: each on Tabula has to
  be one that came under Sony's.
- **What Tabula says of itself:** a line for anything asked that it hasn't got, and a stop.
- **A picture where it's next still,** from some seconds after the last step: the first
  time the picture then goes a second without changing, by the emulator's own measure of
  that, which a game's steps wait by. Two runs are never at the same moment, so a picture
  taken at a set time is of two moments of something moving. It's compared by pixels and
  by squares of 16 pixels, a square differing when its colour does by more than 8 of 255;
  a still picture may itself change in one square of twenty, so two that are no further
  apart are the same screen. `--same-picture` makes that a failure otherwise, and the
  Sony check asks it of the Sega Genesis Collection.

## The runs of 2026-12-27

Beside BIOS 2.00. In brackets, what the runs of 2026-12-15 beside 1.60 gave where it
was different.

| Game | Disc | Steps come, both | Files first read, both, in the same order | Runs of sectors: Tabula, Sony's, the same in order | Times differ by at most | Run past the last step, or the program |
|---|---|---|---|---|---|---|
| Tekken Tag Tournament (demo) | CD | 3 of 3 | 9 | 34, 36, 30 | 0.09 s (0.12) | 60 s |
| Tekken 5 (demo) | CD | none to make | 4 | 30, 28, 21 (30, 30, 22) | 0.12 s | 120 s |
| Disgaea | CD | none | 6 | 222, 199, 186 (206, 199, 185) | 0.32 s | 120 s |
| Okami | DVD | none | 7 | 67, 69, 66 (67, 68, 65) | 0.75 s | 120 s |
| Shadow of the Colossus | DVD | none | 16 | 96, 98, 95 (98, 97, 95) | 0.33 s | 120 s |
| Jak: The Lost Frontier | DVD | none | 23 | 49, 50, 49 | 0.27 s | 120 s |
| Sega Genesis Collection | DVD | 12 of 12 | 10 | 39, 43, 37 (39, 44, 37) | 1.22 s (1.58) | 30 s |
| Gran Turismo 4 | DVD | 32 of 32 | 28 | 271, 276, 271 | 0.34 s | 30 s |
| Katamari Damacy | DVD | 212 of 212 | 5 | 30, 32, 30 | 1.25 s | 30 s |
| Final Fantasy X | DVD | 105 of 105 | 9 | 261, 263, 261 | 0.76 s | 30 s |

The times are of files' first reads, and the largest are where a program is loaded:
Tabula reads less of it (below).

**Run again, 2026-12-29,** all ten, after the kernel's way in for a system call and its
choosing of the thread to run were written again ([ee-kernel/speed.md](ee-kernel/speed.md)).
Every step came on both, the files were first read in the same order, the modules' lines
were Sony's, and nothing stopped. The times were within 0.02 s of the table's. Five games'
counts of reads were the table's exactly: Jak, the Sega Genesis Collection, Gran Turismo
4, Katamari Damacy and Final Fantasy X. The other five, which show themselves off with
nothing pressed, read a little differently from their own runs of two days before, as
they do from Sony's: Tekken Tag Tournament 34, 36, 32; Tekken 5 28, 28, 21; Disgaea 205,
199, 185; Okami 67, 68, 65; Shadow of the Colossus 97, 98, 95.

**Where the reads differ,** all of it (`scripts/game-test <game> --files`):

- **Sony's own reads at a restart of the IOP,** on every game, at each restart with an
  image: a sector in no file, 257 of the disc on most, and the image again from 120 to
  135 sectors in. Tabula reads the image once through, and on three discs a nearby
  sector, 261, where Sony's read 257. For Gran Turismo 4, Katamari Damacy, Final Fantasy
  X and Jak these are the only differences: every read the game itself makes, 261 runs of
  them in Final Fantasy X's twelve minutes, is the same place in the same order.
- **Sony's look at a program before it loads it,** in the Sega Genesis Collection, where
  one program starts another: the same first look as at a game's start.
- **Something else chosen to show,** in the two Tekken demos from 52 s and 78 s and in
  Disgaea from 64 s: the same file read at other places, by turns, where each is showing
  itself off with nothing pressed. Likely chosen by the time, which is a tenth of a
  second apart by then. Not shown: see [below](#what-was-tried-to-show-a-choice-by-the-time).
- **A read made twice, only on Tabula,** in Shadow of the Colossus: at 54 s and 114 s
  beside 1.60, where the cause was found to be how long the kernel's calls take
  ([below](#a-game-that-keeps-time-by-its-own-idling)). Beside 2.00 there was one read
  only on Tabula, at 12.6 s, and one only under Sony's, at 14.5 s, both of the same large
  file; that run wasn't looked into further. On 2026-12-29, with the kernel's calls a
  good deal quicker again, it was one place read twice at 10.9 s on Tabula, the same one
  read under Sony's at 14.5 s, and nothing else in two and a half minutes: no more reads
  made twice than before. How often the game's loop turns wasn't counted again.
- **One read only on Tabula** in the Sega Genesis Collection, at 142.6 s, of the game it
  had started: not looked into.
- **Disgaea's run on Tabula goes further,** twenty-one reads of its sounds from 146 s that
  Sony's run hasn't reached: Sony's shows its own screens first, and both runs are given
  the same time.

What Tabula said of itself, all of it known and none of it a stop: one game's modules
import ten of ioman's functions that aren't written and never call them, and ask eighteen
times for a server Sony's hasn't got either ([iop/pieces.md](iop/pieces.md)); two games
ask the ROM's file service for a call it hasn't got, which Sony's answers with 0, and so
does Tabula.

## The pictures, where they're still

*Watched, 2026-12-27,* beside BIOS 2.00: the picture where it's next still for a second,
looked for from 30 s after the last step, or from 20 s after the program's first read in a
game with no steps, but where the table says otherwise.

| Game | Looked for | Still after, Tabula and Sony's | Pixels that differ | Squares that differ |
|---|---|---|---|---|
| Sega Genesis Collection | | 17.0 s, 17.0 s | none | none |
| Disgaea | | 1.0 s, 1.0 s | none | none |
| Okami | | 1.0 s, 1.6 s | none | none |
| Jak: The Lost Frontier | | 2.3 s, 2.6 s | none | none |
| Tekken 5 (demo) | from 5 s | 1.0 s, 1.0 s | none | none |
| Final Fantasy X | | 1.0 s, 1.0 s | 8% | 26 of 832 |
| Gran Turismo 4 | still for 3 s | 21.6 s, 22.6 s | 91% | 38 of 1,120 |
| Shadow of the Colossus | still for 3 s | 5.4 s, 4.5 s | 70% | 144 of 896 |
| Tekken Tag Tournament (demo) | from 5 s | 22.2 s, 22.2 s | 30% | 342 of 1,280 |
| Katamari Damacy | from 10 s | 1.0 s, 1.0 s | 68% | 451 of 896 |

- **Six are the same screen:** five to the pixel, and Final Fantasy X within what a
  still picture may change by, one square in twenty. Final Fantasy X is twelve minutes
  and 105 steps in. Gran Turismo 4 was the seventh by the table's run, its pixels nearly
  all different and its squares not, and is counted with the next four since
  2026-12-30.
- **Gran Turismo 4's picture moves with how long the kernel's calls take.** *Watched,
  2026-12-30:* on that day's kernel it was still after 23.3 s where the table has 21.6 s,
  with 82 of 1,120 squares differing where the table has 38: one in fourteen, past the
  one in twenty. Sony's side is 22.6 s as before. The kernel of the table's day still
  gives the table's numbers on the same emulator, and going through the commits between
  found the first change at the one that answers the simplest calls without keeping a
  register (2026-12-28, 22.1 s) and the rest by the shortest way's later routines. The
  game makes GetThreadId alone 18 million times in the census, so a call some tens of
  cycles shorter puts it at another moment of what it shows. The squares that differ are
  scattered. The two pictures, looked at and not kept, are the same screen: a race on
  the Nürburgring, the car stopped at the same place against the same barrier, sixth, on
  lap 1 of 2. The race's clock reads 0'34.133 on Tabula and 0'33.366 under Sony's, 0.77 s
  on, which is as much later as the picture came. With that go the gear shown, 1 against
  R, a second car's mark on the map, and a warning light at the lower left; and one
  picture is half a line off the other all over, the display's other field. Its steps,
  its files and its 271 runs of reads are the table's. Why shorter calls make that screen
  later wasn't found. With the last four timings brought under Sony's the same day
  ([ee-kernel/speed.md](ee-kernel/speed.md)) it came after 23.7 s, with 124 squares
  differing, and the steps, files and reads as before; those two pictures weren't looked
  at. With an interrupt's own way in, later that day, it came after 21.5 s with 40
  squares differing, and the other nine games as before; and with the registers a
  function gives back kept once an interrupt, on 2026-12-31, after 23.4 s with 112;
  and with a line's handlers linked in a list, the same day, after 21.5 s with 39;
  and with the watch and the trace out of the kernel and the link's sending shortened,
  the same day, after 24.1 s with 185, the latest yet, its steps, files and reads as
  before.
- **Why it moves: the picture there never stops, it slows, and "still" is a line it
  crosses.** *Watched, 2026-12-30,* with a copy of the emulator made to print its measure
  of stillness for every field, and not kept. A picture counts as changed each time it has
  drifted 5% from where it last settled. On Tabula and under Sony's those changes come at
  the same moments to the hundredth of a second, counted from the last step, for the
  race's first 24 s: 16.40 s, 22.54, 23.29, 23.51, 23.76 on both. Then the car, which
  nobody drives, slows to a stop, and the changes come further and further apart, 0.3 s,
  then 0.5, 1, 1.5, 2: the last is at 50.65 s on Tabula and 49.57 s under Sony's, and
  three still seconds after it is the picture. So the two runs are the same race to
  within a field or two, and the second between them is one link of a chain that's a
  second or two long by then: which crossing is the last depends on where the chain
  happens to fall. Nothing was found that makes it later because calls are shorter; the
  four kernels' times, 21.6 s to 23.7 s, are four places for the chain to fall.
- **Four show the same screen with a part of it moving,** which is taken as the same
  screen: Naomi's decision, 2026-12-28, for three, and with it the milestone's pictures
  are met; and her decision of 2026-12-30 for Gran Turismo 4, whose race is caught 0.77 s
  apart on that day's kernel (above). `--squares` shows where the
  two part: in the Tekken Tag Tournament demo one block of the right half, in Shadow of
  the Colossus the upper right, in Katamari Damacy bands across the lower half, and the
  rest of each picture the same. Each has something on it that moves and doesn't stop,
  caught at two moments.
- **What was tried first,** and why the table isn't that: from 20 s the Tekken 5 demo
  went still 25 s apart on two different screens, and from 60 s the Tekken Tag
  Tournament demo did too, since both choose what to show by the time; Gran Turismo 4
  and Shadow of the Colossus, still for a second, were a fifth of their squares apart;
  Katamari Damacy from 30 s went still seven seconds apart.
- At a set time the seven differed in 14%, all, 85%, 70%, 3%, 16% and 79% of their
  pixels.

## Where the times differ, and why

**The clock has to start where the program's loading does.** Sony's first program reads
the first sectors of the disc's program, then asks for it to be loaded, and the IOP is
restarted in between; Tabula's doesn't look first. Counted from the program's first read,
Sony's came out 0.1 to 1.0 s behind, a different time for each disc, and a first account
here put it down to Sony's reading a DVD's program twice and reading the disc's key. That was wrong: the emulator's log of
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
image's start, and then from 120 to 135 sectors in, after a sector in no file. Tabula
reads the image whole. Not looked into.

**Okami has no read of its own that differs.** *Watched, 2026-12-16,* three minutes: all
57 runs of sectors from the end of its program's loading are the same places in the same
order on both. An earlier count had one more on Tabula and it was put down to a read made
twice. It was the run's end: Tabula reaches the game twelve seconds sooner, so a run of
a set length gets one read further.

## What was tried to show a choice by the time

*Watched, 2026-12-16,* the Tekken 5 demo, whose reads part from Sony's at 78.6 s after its
program is loaded: both read `TK5DATA1.BIN` then, at other places.

- **Nothing before the program starts changes it under Sony's.** With a formatted card,
  with a card that had a history already, and with no card, the program was loaded at
  12.13, 12.17 and 11.37 s, and from there all 28 runs of sectors came at the same places
  and the same times to a thousandth of a second.
- **Sony's European 1.60 makes the American's choice:** the same 28, each 0.009 s later.
- **Tabula's are 0.047 s sooner by then,** and 0.114 s at the first.
- So the choice isn't made from anything before the program starts, and two BIOSes 0.009 s
  apart agree where one 0.047 s away doesn't. That fits a choice by the time and doesn't
  show it: nothing was found that moves the game's own time under Sony's without being
  another BIOS. The emulator's `--cut-steps`, which must change nothing, changed nothing.

## A game that keeps time by its own idling

*Watched, 2026-12-15,* in the emulator, with every message between the EE and the IOP
kept (`ps2emu --watch-sif`) and the kernel's calls counted (`--usage`).

Shadow of the Colossus reads a stream of sound from its large file, 72 sectors every
6.0 s, and asks the drive for the time of day every so often. **When the call for the
time comes while a read is under way, the game makes the read again.** In two minutes
that happened twice on Tabula, to the two reads of 29 that had the call inside them, and
never in 26 reads under Sony's.

**It comes because Tabula's kernel is quicker.** While it waits the game goes round a
loop of GetThreadId, WaitSema and SignalSema, 200,000 times a second, and asks for the
time after so many turns. Under Sony's that's every 6.0 s, in step with the reads and a
second behind each. Tabula's calls take less time ([ee-kernel/speed.md](ee-kernel/speed.md)),
the loop turns 14% more often, the time is asked every 5.3 s, and it moves 0.7 s nearer
the next read each time until it falls in one.

**Shown by slowing the kernel:** with 31 instructions of nothing put in WaitSema and in
SignalSema, and nothing else changed, the time was asked every 5.7 s, no call fell in a
read in the first minute, and no read was made again. That build wasn't kept.

**Left as it is.** The game reads the same sectors once more and goes on; nothing a
player would see or hear was found. It's the first program known to tell how long
Tabula's calls take. A call that's quicker than Sony's is as it should be, by the rule
in [ee-kernel/speed.md](ee-kernel/speed.md).

## The memory card after a run

*Watched, 2026-12-27,* beside BIOS 2.00: each run starts with a formatted card of its
own, and `scripts/game-test` compares the two afterwards. All ten games.

| Game | Pages changed on Tabula | Under Sony's |
|---|---|---|
| Gran Turismo 4 | 3,047 | 3,047 |
| The other nine | 22 | 26 |

- **The first program writes to the card at every game's start,** Sony's and Tabula's: a
  folder `BADATA-SYSTEM` with a `history` and an `icon.sys`. Sony's is 26 pages and
  Tabula's 22, since its `icon.sys` is its own and smaller ([osdsys.md](osdsys.md)). On
  2026-12-15 Tabula's wrote nothing.
- **Gran Turismo 4 saves on both,** through its own card modules from its disc: the same
  folder, the same five files, the same sizes. Three files are the same byte for byte.
  Two, the game's data and its garage, differ in nearly every byte: 236,848 of 237,760
  and 1,275,001 of 1,280,064.
- **That's the game's own doing, and it does the same under Sony's alone.** *Watched,
  2026-12-16:* under Sony's BIOS, with the first press of the run made one frame later,
  the same two files differ from Sony's own first run in as many bytes (236,788 and
  1,275,123), with the files made in the same second of the drive's clock. A second
  later, the same again. A run repeated with nothing changed leaves the same card byte
  for byte, on Tabula and under Sony's. So the game scrambles what it saves by something
  that turns on when things happen, finer than the clock's second, and two runs that
  don't keep the same time can't be compared by these files' bytes.
- The other nine write nothing of their own in the time they're run.

So a game's own modules do write a card on Tabula. Whether what's written is a good save
the bytes can't say: only loading it again can.

## A save loaded again

*Watched, 2026-12-16:* `scripts/save-test`, two games, about eight minutes. Gran Turismo 4
first.

The game looks at the card as it starts, with no press asked for, and does one of three
things, each a picture of its own:

- with no save, it asks whether to make one;
- with a save that's been damaged, it says "Game data is corrupted";
- with a good one, it says "Auto-load" and goes on to its opening.

Each BIOS saves a card by the game's steps. Then each starts the game with four cards:
the one it saved, the one the other saved, a formatted one, and Sony's with sixteen bytes
of the game's data changed. The picture twenty seconds after the game first reads its big
file says which of the three happened.

| Card | On Tabula | Under Sony's |
|---|---|---|
| saved on Tabula | goes on | goes on |
| saved under Sony's | goes on | goes on |
| formatted | asks | asks |
| damaged | says so | says so |

- **A save made on Tabula loads under Sony's BIOS, and one made under Sony's loads on
  Tabula.**
- **Sixteen changed bytes in 237,760 are caught,** so the game does check what it loads,
  and going on means the data passed.
- The question's and the damage's pictures are the same on Tabula as under Sony's.

**Sega Genesis Collection** saves its settings from its options, by four presses after
the five that reach its list of games (`scripts/save-test sonic`). As it starts it does
one of the same three things: with no save it says none is present, with a damaged one
that the data is corrupt, and with a good one it goes on to its opening.

- **Its four saved files are the same on Tabula as under Sony's, byte for byte:** 56,856
  bytes of settings, a record of the pad of 103,424, an icon and its `icon.sys`. Gran
  Turismo 4's can't be held that way, since it scrambles its data by timing; here the
  whole save is.
- Each BIOS goes on with either one's save, says none is present with the formatted
  card, and says it's corrupt with the damaged one, by the same pictures to the pixel.

What this doesn't reach: Gran Turismo 4's 1.28 MB garage file, which the game doesn't
read as it starts; a save made later in a game, over an older one; and the eight other
games. Going into
Gran Turismo Mode to use what was loaded wants sixteen pages of thanks pressed through
first, and no steps were written for it.

## What this doesn't show

- **What a game does that doesn't reach the disc.** The reads say two runs went to the
  same places in the same order; they don't say what was drawn or played. Many of a
  game's steps are waits of a set time, which come whatever the game does.
- **What moves in four games' pictures,** which was caught at two moments
  ([above](#the-pictures-where-theyre-still)).
- **Sound, a save loaded again, and anything past the first minutes.**

## A PAL game under a European BIOS

*Watched, 2026-12-16.* One of the ten is a PAL disc, the European demo of Tekken Tag
Tournament: its `SYSTEM.CNF` says `VMODE = PAL`. `scripts/game-test ttt --bios` with Sony's
European 1.60 (the SCPH-30004R's), against Tabula built with `make REGION=E`:

- All 3 steps came both ways, with the same time between them to five thousandths of a
  second; the game's modules printed the same 6 lines; the same 9 files were first read
  in the same order.
- **The picture is 640 by 512 both ways,** PAL's. It's that size under the American BIOS
  and on Tabula built for the Americas too: the game sets it itself.
- Nothing in the comparison changed with Tabula's region or with Sony's: an American
  Tabula against the European BIOS, and a European Tabula against the American, give the
  same counts.
- The cards differ as they do for the other games: by the play history's `icon.sys`. With
  `REGION=E` Tabula's folder has Sony's European name, `BEDATA-SYSTEM`
  ([osdsys.md](osdsys.md)).

**A trap found on the way:** a plain `make` after `make REGION=E` kept the European
version file. The build remembers the region now, as it does `NO_SECRMAN`.

## Open

- What Sony's reads at a restart of the IOP with an image: the sector in no file, and the
  image from part-way in.
- Whether the two Tekken demos and Disgaea choose what to show by the time: tried, and
  not shown either way.
- What Sony's BIOS 2.00 does to load a program: the watch above is 1.60's.
- What the census can't tell apart: the files the BIOS's own programs open on the way to
  a game, and a game's own.
- A save loaded again in the eight games but Gran Turismo 4 and Sega Genesis Collection,
  and in those two past the game's start.
- A second PAL game: the European demo of Tekken Tag Tournament is the only one.
