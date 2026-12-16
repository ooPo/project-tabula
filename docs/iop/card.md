# The memory card

The memory card's module: what a program asks of a card and its files, what Sony's leaves on
the card, and Tabula's own.

**State, 2026-12-15:** Tabula's image has a card module of its own, the ROM's `MCMAN`, that
says what's in a slot, lists folders, and makes, reads, writes and deletes files and
folders. `scripts/card-test`, part of `make whole`, holds it to Sony's modules three ways:
what a program is told (126 lines about ten cards, 128 about files), and **the card it
leaves, which is byte for byte the card Sony's leaves** after the same 60 or so calls, but
for the seconds in the times. Nothing of MagicGate's is sent.

**Held by:** `make whole` (`scripts/card-test`). Sony's side: `make sony`.

**It's for an emulator's card.** Writing has been watched in the emulator only: no write
has been made to a console's card, and none will be without Naomi's say. An image for a
console is built without the module.

**No census game uses it.** All ten bring card modules of their own on their discs. It's
for programs that ask for the ROM's: PS2SDK's `libmc` in its first form, as here, and
Tabula's own OSDSYS, which keeps the play history with it ([../osdsys.md](../osdsys.md)).

What's settled already ([design.md](../design.md)): Tabula writes no cryptography. On a
console, Sony's own modules in the ROM go on authenticating cards. In an emulator there's no
fallback and none is needed: the emulated card answers without being authenticated, so
Tabula's own module can read it directly. **This page is about that module, for the image
that stands alone.**

## What was watched

*Watched,* not measured: `tests/card/watch.c`, in Project Emotion's
emulator under the console's BIOS 1.10, with its logs of the link and of SIO2's registers.
The program loads the ROM's SIO2MAN, MCMAN and MCSERV, starts PS2SDK's libmc and asks what's
in each slot, twice, as Project Emotion's loader for its IOP suites does. It was run with no
card and with a card that Sony's MCMAN had formatted in the emulator, with nothing on it.

**What the program is told:**

| | Result | Type | Free | Format |
|---|---|---|---|---|
| No card, every time | -11 | 0 | 0 | 0 |
| A card, the first time it's asked about | -1 | 2 | 8,000 | 1 |
| The card, asked again | 0 | 2 | 8,000 | 1 |

**What crosses the link:** libmc binds a server numbered 0x80000400 and makes remote calls
to it, with 0x30 bytes each: four as it starts, numbered 0x0A, 0x7A, 0xFE and 0x70, and one
numbered 0x78 for each question. The answer to a question comes back two ways: the result
in the call's reply, and the type, the free space and the format written straight to an
address in the program's memory that the question gave.

**What goes to the card,** through SIO2's ports 2 and 3, which are the cards':

- *No card:* eleven transfers for each question, none answered.
- *A card, first asked about:* 98 transfers. One of 4 bytes and two of 5; then
  **twenty-three of MagicGate's authentication**, commands 0xF3, 0xF7 and 0xF0, which the
  emulator's card only acknowledges; one of 13 bytes; and **71 transfers of seven commands
  each,** which are reads of the card's pages.
- *The card, asked again:* two transfers.

So Sony's answer to "what's free" is worked out by reading the card: its first page, which
says how it's laid out, and the table that says which of its clusters are taken.

**The emulator's card answers without the authentication.** It keeps no state that says it
was done. A console's card doesn't answer until it is, which Project Emotion measured.

## What follows from it

- **An honest answer needs the card's layout.** Type 2 can come from asking the card what
  it is. "Format 1" and "8,000 free" can't: they're the card's first page understood, and
  its table counted. I'd said a first stage could stop short of the files' layout; it can
  stop short of directories and files, but not of the first page and the table.
- **Tabula's module never sends 0xF0, 0xF3 or 0xF7.** In the emulator the card doesn't need
  them, and on a console the module isn't used.
- **SIO2's transfers by DMA aren't needed for it.** Sony's MCMAN uses them; a module of
  Tabula's own can send a page's commands through the port's bytes, as Project Emotion's
  card suite does. They stay open in [sio2man.md](sio2man.md) for other people's drivers.

## What's free

**Naomi's decision, 2026-12-12:** the layout of a card's files is taken from public
documentation of the card's file system, the layout only and no code, as PS2SDK's public
headers are taken for the calls. Each field Tabula reads was also seen in a card formatted
in the emulator, and the answers are held to a watch.

The first page of a formatted card starts with the text `Sony PS2 Memory Card Format `. The
fields read from it: the page's size at 0x28 and a cluster's pages at 0x2A, 512 and 2 on
the card formatted here; at 0x50, the clusters that list the table's clusters; and at
0x170, a limit, 8,001 here. The table has a word for each cluster, and 0x7FFFFFFF says
free.

*Watched:* **what's free is the table's entries under that limit that say free.** Cards
were made from the formatted one with chosen entries marked taken (`tests/card/cards.py`),
and Sony's modules asked:

| Entries marked taken | Free, as Sony's says |
|---|---|
| None | 8,000 |
| The first | 7,999 |
| The first 100 | 7,900 |
| The first 5,000 | 3,000 |
| 7,990 | 7,999 |
| 8,001 | 8,000 |
| 8,003 to 8,134 | 8,000 |

The table itself has 8,134 free entries on the formatted card: the 134 past the limit
aren't counted.

A page comes with error-correcting bytes, three for each 128 of its 512. Tabula doesn't
read them. The cards made for the watch need them right, or Sony's corrects what was
changed back: the rule for them, from the same documentation, gives every page of the
formatted card the bytes it has.

**A card never formatted** is answered -2 each time, with type 2 and nothing free.

## A card's files, as Sony's leaves them

*Watched, 2026-12-15:* `tests/card/files.c` under BIOS 1.10 in the emulator, with the
link's messages kept (`ps2emu --watch-sif`) and the card read afterwards. The layout's
names are the public documentation's; each field here was seen in that card.

**The table of clusters** has a word for each cluster of 1,024 bytes. A cluster in use has
the top bit set and the number of the next in its file, or is 0xFFFFFFFF, the last.

- **A new cluster is the lowest free one.**
- **A cluster given back keeps its word, less the top bit.** So a freed file's clusters
  still say their order, and **free is "the top bit is clear"**, not "the word is
  0x7FFFFFFF": after a delete Sony's counted such clusters as free. Tabula's first stage
  had the second rule, which was right only for a card nothing had been deleted from.

**A folder** is a file of entries, 512 bytes each: a mode, a length, when it was made, its
first cluster, when it was changed, and its name.

- A folder's length, in entries, is kept in its entry in the folder above; the first
  folder's is in its own first entry.
- A new folder's first entry says where its own entry is: the folder above's first
  cluster and the place in it. Its second is a copy of the first entry of the folder
  above, as that was, with no length.
- **A new entry goes in the first place whose entry isn't there,** or after the last. A
  folder grows by a cluster for every second entry, before the new file or folder takes
  its own.
- **A deleted entry stays as it was but for the bit that says it's there.** A folder is
  deleted only when nothing in it is there (-6 otherwise).
- A folder made or deleted in, or a file written, changes the time on the entry that
  holds its length. The times are the drive's clock, as it reads.
- **A file that's there, opened to be made, is deleted and made anew** in the same place,
  with a new time.

**A write goes a block at a time:** sixteen pages are erased together. The block as it
will be is written to the card's backup block, then the block itself is erased and
written, every page with its error-correcting bytes. A cluster written for the first time
has both its pages written, so the page nothing was put in has those bytes too, and what
was in a reused cluster past the file's end stays there.

## What a program's library asks

`libmc` binds server 0x80000400. Each call's result is the reply's first word.

| Call | Asks | Sent with it |
|---|---|---|
| 0x70 | the start | |
| 0x71 | open a file, or with flag 0x40 make a folder | 0x414 bytes: the slot, flags, and the name |
| 0x72 to 0x75 | close, read, write, seek | 0x30 bytes: the file's number, a size, an offset and where from, the program's memory |
| 0x76 | list a folder, by a name with `*` or `?`; with a flag, go on from the last | 0x414 bytes; each entry comes back as 64 bytes |
| 0x78 | what's in a slot | 0x30 bytes |
| 0x79 | delete | 0x414 bytes |
| 0x7B | go to a folder: names without a `/` first are in it | 0x414 bytes; the path comes back |

- **A read's bytes come back two ways.** Whole sixteens go straight to the program's
  memory. The bytes before the memory's first sixteen and after its last go back in a
  small block beside the answer, with their sizes and places. A read that ends at the
  file's end sends the last sixteens rounded up and no bytes after.
- **A write's bytes are fetched** from the program's memory, with the bytes before its
  first sixteen sent in the call itself.
- Opening for reading is flag 1, for writing 2, to make 0x200. **A read on a file not
  opened for reading is -5.** A write on one not opened for writing was let through, the
  once it was tried; that isn't in the record.
- Results watched: -4 for a name that isn't there, and for a folder made that is; -5 for
  a number that isn't an open file's; -6 for a folder deleted with something in it.
- The first folder's listing leaves out its `.` and `..`. Another's has them: `.` as the
  folder's own entry, and `..` as the entry of the folder above.

## How Tabula does it

`iop/modules/mcman.c`, a module file in the ROM under the name `MCMAN`, loaded when a
program asks for `rom0:MCMAN` as any module is. It imports what it needs from the core's
libraries: SIO2's transfers, the link's sends and fetches, a thread, and the drive's S
command for the clock (command 8, not one of MagicGate's). **It's a module and not part
of the core because the core has no room:** the core has to stay under the address where the EE's commands arrive, 0x00019600
(`iop/core.ld`), and was within 3 KB of it. Asking for `rom0:MCSERV`
starts nothing more.

- **Asking what's there** is as before: whether a card answers (0x11), then for a card
  not seen, its terminator set (0x27), its first page read and its table counted. -1 the
  first time, 0 after; -11 for none; -2 for one never formatted.
- **Blocks are held.** A page that's wanted brings in its block of sixteen, and up to
  three blocks are kept: the table's, a folder's and a file's. Changes are made in what's
  kept, and at the end of each call every changed block goes to the card, the furthest
  in first, so the table's goes last.
- **Reading a page** is 0x23 for the address, 0x43 four times for 128 bytes each, and
  0x81. **Writing one** is 0x22, 0x42 four times and once more for the sixteen bytes
  beside it, and 0x81. **Erasing a block** is 0x21, 0x82 and 0x12. The lengths are the
  ones Sony's was watched to queue; the numbers for writing and erasing are the ones the
  emulator's card takes, since Sony's sends its bytes by DMA and the watch doesn't see
  them.
- **Nothing is sent of 0xF0, 0xF3 or 0xF7,** and the test holds that.

## The stages

1. **Asking what's there:** built, 2026-12-12.
2. **Reading,** and 3. **writing:** built, 2026-12-15, in an emulator.
4. Formatting: not built.

## Open

- **A console's card.** Nothing here has written to one, and a console's card wants
  MagicGate's authentication first, which Tabula won't write. On a console Sony's own
  modules stay in use.
- **Sony's second backup block,** which it writes and erases around each block's write so
  that a write cut short can be finished: Tabula doesn't use it, and doesn't look for an
  unfinished write when it first reads a card. The card left is the same either way.
- Formatting and unformatting a card, a card that's full, renaming, a file's own
  information set, `..` in a path, and more than two files open at once: not watched, not
  built. A full card and no free file number are answered -3, a guess.
- A card's files asked about before the slot was ever asked about: Tabula reads the card
  then, and a later question about the slot is answered 0, not -1.
- The times assume the drive's clock is the time to keep. Sony's gave the clock's own
  reading in the emulator; whether it adjusts for a time zone that's set isn't known.
- What the eleven transfers Sony's makes to an empty slot are for. Tabula makes one.
- A card of another kind, a PlayStation 1's: not watched. Tabula says nothing's there.
- A card taken out and another put in between two questions: the emulator can't do it yet.
- Sony's reads each page's error-correcting bytes and Tabula doesn't: it writes them.
- The newer protocol, `XMCMAN` and `XMCSERV`, which most later programs ask for: not
  watched.
