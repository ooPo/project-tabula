# `cdrom0:`: a disc's files by name

A disc's files found by name and read, for a program and for the loader.

**State, 2026-12-13:** the core finds a disc's files by name and reads them, through its own
driver for the drive ([cdvdman.md](cdvdman.md)). `scripts/disc-test`, part of `make whole`,
asks for files 63 ways on Tabula's image and gets what Sony's BIOS gave, every line. It's
what `OSDSYS` needs to read a disc's `SYSTEM.CNF`, and what the loader needs to bring a
disc's program and its module image into memory, before any module of the game's own is
there to do it.

**Held by:** `make whole` (`scripts/disc-test`).

**Nothing here was measured on a console.** It's *watched:* `tests/disc/watch.c`, an EE
program that asks through the file service as PS2SDK's library does, run in Project
Emotion's emulator under the console's own BIOS 1.10 (`tests/disc/watched.txt`) and under
1.60 and 2.00, which gave the same 63 lines.

**The disc is nobody's.** `tools/mkiso` makes an ISO 9660 image (ECMA-119, the public
standard) from a folder that `scripts/disc-test` fills: a text of 31 bytes, a file of
100,000, and two files in folders, one two deep.

## What was watched

**Names.** A path is the device, a backslash, and names parted by backslashes.

- The device's number isn't looked at: `cdrom:`, `cdrom0:` and `cdrom1:` found the same file.
- Names are taken letter for letter: lower case found nothing.
- A file's name with no version is given `;1`. `;2` found nothing.
- A forward slash isn't a parting, first or between folders, and a name with no slash
  before it found nothing. Two backslashes together are one.
- A folder, the root, and nothing at all can't be opened.
- **Everything not found answers -1,** whichever part was missing, and not the -2 the ROM's
  files answer.
- **How it's opened isn't looked at.** A file opened for writing opens, and reads. One
  opened to be created, that isn't there, answers -1.

**Reading and moving.**

- A read past the end gets what's left, and 0 after it. To a buffer that no word starts in,
  and across sectors' edges, the bytes are the file's.
- A seek answers the new place. From the start and from where it is, any place is taken:
  past the end, and before the start (-5 was answered as -5), and a read there gets 0.
- **A seek from the end goes the other way:** asked for -4 from the end of a file of 31, it
  answered 35, and a read there got nothing. Tabula's does the same. A program that wants
  the last bytes of a file can't get them that way under Sony's.
- A way of seeking that isn't one of the three answers -22.
- **A write is taken, and its bytes come out on the console:** `WXYZ`, written to an open
  file of the disc, was printed and 4 was answered. Tabula's does the same.
- After its close, number 2 is the console again, and a read of it gets 0.
- Fourteen files can be open at once, numbers 2 to 15, and the next answers -24. That's the
  file service's limit, not the disc's.

**What the drive is sent for it** (*watched,* 2026-12-15, the emulator's log of the
drive's registers under BIOS 1.10 while the test ran, its disc a CD):

- Every read is command 6 with sixteen tries and the speed's byte 0x85, a CD's for the
  speed a module names with 1 ([cdvdman.md](cdvdman.md)).
- **A read of whole sectors goes eight at a time:** 48 KB was six reads of eight.
- **The folders aren't read again for each open.** The volume's sector, 16, was read once
  in the whole test, and 48 reads went to the drive where Tabula, reading the volume and
  the folders afresh for every name, sent 210, each of one sector.
- **A program for the EE is read from its file's start to its end, eight sectors to a
  read,** under BIOS 1.60 starting a game, whatever the program's parts are. Tabula reads
  the parts that are loaded.

## How it's built

`iop/disc.c` reads the volume descriptor at sector 16 for the root folder, and walks a
folder's records for each name of the path; a file is then its first sector and its size.
Whole sectors go straight to the caller's memory when a word starts there, eight at a time
with sixteen tries as watched, and the rest through one sector's buffer. `iop/files.c` gives a disc's file a number among the
ROM's, and passes reads on.

The last sector read of the volume's or a folder's is kept, so a run of opens in one folder
doesn't send the drive back over it. That's less than Sony's keeps, and it's kept across a
change of disc, which nothing here has met. The loader of a program for the EE
(`iop/module.c`) reads its file 16 KB at a time from the start, as watched.

**Why it matters:** time. A game's program on a CD took 1.43 s to load on Tabula, in the
emulator, when Tabula read it a sector at a time at a DVD's speed setting, went back to
the file's start for each part's header and copied each byte again to send it to the EE.
It takes 0.35 s now, to Sony's 0.42 s for the whole file
(`scripts/game-test tekken5 --files`, [../games.md](../games.md)).

## Not known

- **A disc the drive takes for a DVD.** The test's first image was made 600,000 sectors
  long so that the emulator's drive would take it for one, as the drive's own test does, and
  Sony's BIOS 1.10 found no file on it, by any name. Whether that's the BIOS wanting more of
  a DVD than a length, or the emulator's drive, wasn't looked into: games on DVDs start
  under it. The test's disc is as long as its files, which is a CD. **Tabula's own look-up
  hasn't been run on a DVD.**
- **What a console answers.** The probe is an ordinary program and could be run there with
  a disc of anyone's, asking only for names; the checksums in it are of the test's disc.
- Files in more than one piece, discs with two layers, and folders longer than the standard's
  plain form aren't handled, and weren't met.
