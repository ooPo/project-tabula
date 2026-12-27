# The memory card

The memory card's module: what a program asks of a card and its files, what Sony's leaves on
the card, and Tabula's own.

**State, 2026-12-16:** Tabula's image has a card module of its own, the ROM's `MCMAN`, that
answers both of the ROM's protocols: it says what's in a slot, lists
folders, makes, reads, writes, renames and deletes files and folders, sets what their
entries say, and formats and unformats a card. `scripts/card-test`, part of `make whole`,
holds it to Sony's modules: what a program is told (126 lines about ten cards, 128 about
files, 994 about the rest of the calls by both protocols), and **the cards it leaves, which
are byte for byte the cards Sony's leaves** after the same calls, but for the seconds in the
times and, in three of ten cases, the backup block. Nothing of MagicGate's is sent.

**Held by:** `make whole` (`scripts/card-test`). Sony's side: `make sony`.

**It's for an emulator's card.** Writing has been watched in the emulator only: no write
has been made to a console's card, and none will be without Naomi's say. An image for a
console is built without the module.

**No census game uses it.** All ten bring card modules of their own on their discs. It's
for programs that ask for the ROM's: PS2SDK's `libmc` in either of its forms, and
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

## The newer protocol

A later ROM has a second set of modules, `XSIO2MAN`, `XMCMAN` and `XMCSERV`, and `libmc`
asks for them when it's started as `MC_TYPE_XMC`. *Watched, 2026-12-16:* `tests/card/files.c`
built for them and `tests/card/more.c`, under BIOS 1.10 and 1.60 in the emulator, which
answer alike. The server's number is the same, 0x80000400; the calls' numbers aren't:

| Newer | Older | Asks |
|---|---|---|
| 0xFE | 0x70 | the start |
| 0x01 | 0x78 | what's in a slot |
| 0x02 | 0x71 | open a file, or with flag 0x40 make a folder |
| 0x03 to 0x06 | 0x72, 0x75, 0x73, 0x74 | close, seek, read, write |
| 0x0A | 0x7A | flush a file |
| 0x0C | 0x7B | go to a folder |
| 0x0D | 0x76 | list a folder |
| 0x0E | 0x7C | set what an entry says |
| 0x0F | 0x79 | delete |
| 0x10 | 0x77 | format |
| 0x11 | 0x80 | unformat |
| 0x12 | none | how many more entries a folder has room for |

What else differs, each watched:

- **The start is answered with two more words,** 0x208 and 0x20B, and so is every call
  after it. The older protocol's answers have 0 there.
- **Each module answers the other's start with -5.** `libmc` tries 0x0A, 0x7A and 0xFE
  before it knows which it has: the older answers 0, -5, -5 and the newer -5, -5, 0.
- **What's in a slot comes back as 192 bytes,** not 64: the kind, what's free, and at
  0x90 whether it's formatted. Sony's leaves what its stack held in the rest; Tabula sends
  zeros.
- **A read goes by sixty-fours** where the older goes by sixteens, and the block beside
  the answer is 192 bytes, with room for 64 first bytes and 64 last. A read of under 64
  bytes goes back whole in the first of them. The cut is made on what the file has, not
  on what was asked.
- **A file made or written is marked when it's flushed or closed:** 0x0080 is added to its
  mode, so a file is 0x8497 where the older protocol leaves 0x8417. A file opened and
  closed without a write isn't marked, and nor is one whose write ran out of room.
- **An empty slot is -12** for everything but the question what's there, which is -11
  still. The older protocol answers -11 for all.
- **A card that isn't formatted is -2 once,** then 0, where the older answers -2 each
  time.

## The rest of the calls

*Watched, 2026-12-16:* `tests/card/more.c`, by both protocols.

- **Setting what an entry says** (`mcSetFileInfo`) sends the name and, in the program's
  memory, an entry as a listing gives one. Flags say what's taken from it: 1 when it was
  made, 2 when it was changed, 4 its mode. A mode keeps the three bits 0x8030 it had,
  that it's there and whether it's a file or a folder, and takes the rest as asked. By
  the newer protocol under BIOS 2.00 a file keeps its mark of having been closed, 0x0080,
  as well (*watched, 2026-12-26*): 1.10's and 1.60's took that bit as asked, so a mode set without it
  cleared it, and Tabula did the same until then. Whether 2.00 keeps the bit or sets it
  isn't told apart: no file the test sets a mode of is without it. The
  answer for a name that isn't there is 1, and for a folder on the way that isn't there 2:
  neither is below 0.
- **Three files may be open at once** (*watched, 2026-12-26,* by both protocols). A
  fourth open answers -7, and it's answered before the file is looked for: a name that
  isn't there gets -7 too, and a file that was to be made anew over one that's there is
  left as it was. Tabula answered -3 and had made the file anew first, until then.
- **A folder made on a full card answers -3 and its entry isn't written,** even where an
  entry was free for it: a deleted file's entry stays as the delete left it, and a delete
  of the folder then answers -4. Tabula wrote the entry first until 2026-12-26, which left
  a folder listed that pointed at the root's cluster.
- **Renaming is that call with flag 0x10,** and the new name in the entry sent. Only the
  newer protocol does it: -4 if the name is taken, 0 if it was a deleted file's. **The
  older answers 0 and renames nothing.**
- **A folder's free entries** (the newer protocol's only) are the entries its clusters
  have room for, less those in use: a folder isn't made longer to answer. -4 for one that
  isn't there.
- **A write with too little room is -3,** and the file is closed by it: the next write and
  the close are -5. Sony's writes in pieces of 8,192 bytes. The piece that runs out is
  written as far as the card has clusters, and those clusters stay the file's, but the
  piece isn't counted in the file's length. So with 28 clusters free, a write of 70,000
  bytes leaves a file of 24,576 bytes with 27 clusters and nothing free. Making a file
  or a folder on a card with nothing free is -3 too.
- **Unformatting erases every block:** each byte of the card is 0xFF after it, the first
  page's too.
- **Formatting erases every block and writes the first six:** the first page, the cluster
  that lists the table's clusters, the table, and the first folder's two entries, with the
  time. The older protocol's first page says format 1.1.0.0 and the newer's 1.2.0.0, and
  nothing else differs. The backup block is left a copy of the first block. Afterwards the
  card is known: the question what's there is answered 0, not -1.
- **The newer protocol formats and unformats only a card it has been asked about** since
  the card changed: right after an unformat, another unformat or a format is -14, until
  the question what's there has been asked. The older has no such rule.

## How Tabula does it

`iop/modules/mcman.c`, a module file in the ROM under the name `MCMAN`, loaded when a
program asks for `rom0:MCMAN` or `rom0:XMCMAN`. **It's one file for both protocols:** the
core loads it for either name, and started under the second it turns the newer calls'
numbers into the older's and answers as the newer modules do. The ROM has no file named
`XMCMAN`: a second copy made the image too big to be carried in under a console's
programs, so a game's own loader that looked for that file wouldn't find it. It imports what it needs from the core's
libraries: SIO2's transfers, the link's sends and fetches, a thread, and the drive's S
command for the clock (command 8, not one of MagicGate's). **It's a module and not part
of the core because the core has no room:** the core has to stay under the address where the EE's commands arrive, 0x00019600
(`iop/core.ld`), and was within 3 KB of it. Asking for `rom0:MCSERV` or `rom0:XMCSERV`
starts nothing more, and `rom0:XSIO2MAN` starts the core's SIO2 as `rom0:SIO2MAN` does.

- **Asking what's there** is as before: whether a card answers (0x11), then for a card
  not seen, its terminator set (0x27), its first page read and its table counted. -1 the
  first time, 0 after; -11 for none; -2 for one never formatted.
- **Blocks are held.** A page that's wanted brings in its block of sixteen, and up to
  four blocks are kept: a file's, its folder's and two of the table's, since a long file's
  entries run from one of the table's blocks into the next. Changes are made in what's
  kept, and at the end of each call every changed block goes to the card, the furthest
  in first, so the table's goes last. The table's own clusters are kept by number from
  when the card is first seen, and the search for a free cluster starts where the last
  one ended, or at the lowest given back.
- **How long it takes** was measured on 2026-12-27 in the emulator
  (`experiments/2026-12-27/cardtime`): files of 64 KB, 256 KB and 1 MB written and the
  last read back, on a formatted card and on one with 5,000 clusters taken. Sony's takes
  28, 59 and 219 fields to write and 87 to read, on either card. Tabula's took 132, 550
  and 1,576 to write on the formatted card and 901, 3,587 and 18,765 on the used one,
  five minutes for the megabyte: every new cluster was searched for from the table's
  start, and each entry looked at cost a look in the table's listing, which pushed the
  file's block out of the three held. It takes 81, 305 and 1,205 to write and 170 to
  read with those two put right, on either card, and sends what Sony's sends, 84,000
  commands and 7.0 MB against Sony's 83,000 and 7.0 MB. Two more things were found in
  it. The three bytes that correct a piece's errors were worked out bit by bit for each of
  the sixteen thousand pieces a megabyte is written in, and come from a table made once
  now. And each command was a transfer of its own, where Sony's puts six in one on average
  and sends its bytes by DMA: commands are queued now and sent when the next wouldn't fit
  in 256 bytes, which makes four transfers of a page. **It takes 39, 150 and 594 fields
  to write and 145 to read now,** in 50,000 transfers against Sony's 13,600.
- **These are the emulator's times, and all of it is the IOP's own work:** the emulator
  gives every transfer the same short time whatever its length, so nothing here says how
  long a card takes on a console.
- **Reading a page** is 0x23 for the address, 0x43 four times for 128 bytes each, and
  0x81, in four transfers. **Writing one** is 0x22, 0x42 four times and once more for the
  sixteen bytes beside it, and 0x81, in four transfers too. **Erasing a block** is 0x21, 0x82 and 0x12. The lengths are the
  ones Sony's was watched to queue; the numbers for writing and erasing are the ones the
  emulator's card takes, since Sony's sends its bytes by DMA and the watch doesn't see
  them.
- **A format writes the one layout that was watched,** an 8 megabyte card's, which is what
  the emulator's card is. The card isn't asked its size.
- **Nothing is sent of 0xF0, 0xF3 or 0xF7,** and the test holds that.

## The stages

1. **Asking what's there:** built, 2026-12-12.
2. **Reading,** and 3. **writing:** built, 2026-12-15, in an emulator.
4. **Formatting, and the newer protocol:** built, 2026-12-16, in an emulator.

## Open

- **A console's card.** Nothing here has written to one, and a console's card wants
  MagicGate's authentication first, which Tabula won't write. On a console Sony's own
  modules stay in use.
- **A page in one transfer.** Its commands are 549 bytes to read and 571 to write, and a
  transfer holds 256 without DMA: that's the size the port's queue is said to have, which
  nothing here has measured. With the limit lifted, which the emulator allows, a megabyte
  took 424 fields to write and 100 to read, against 594 and 145 with it and Sony's 219 and
  87. It wants the core's SIO2 to send by DMA ([sio2man.md](sio2man.md)), which hasn't
  been watched.
- **Sony's second backup block,** which it writes and erases around each block's write so
  that a write cut short can be finished: Tabula doesn't use it, and doesn't look for an
  unfinished write when it first reads a card. The card left is the same either way.
- **The backup block after some calls.** It's a copy of the block written last. After a
  folder is made, and after a write that runs out of room, Sony's last is the block of the
  folder's entry and Tabula's is another: Tabula writes the blocks furthest in first.
  `scripts/card-test` leaves the backup block out of the cards of `tests/card/more.c`.
- A card of another size than 8 megabytes, formatted: not watched, and Tabula writes the
  8 megabyte layout whatever the card.
- Where a write's pieces of 8,192 bytes start was watched for a write from a file's start
  only. Tabula counts them from where each write starts.
- `..` in a path, renaming a file to its own name, and the newer protocol's format of a
  card never asked about since the program started: not watched.
- A later ROM's `XSIO2MAN` has functions under other numbers than `SIO2MAN`
  ([sio2man.md](sio2man.md)), and its `XPADMAN` and `XMTAPMAN` aren't written. Tabula's
  card module doesn't need them; a program's own modules might.
- A card's files asked about before the slot was ever asked about: Tabula reads the card
  then, and a later question about the slot is answered 0, not -1.
- The times assume the drive's clock is the time to keep. Sony's gave the clock's own
  reading in the emulator; whether it adjusts for a time zone that's set isn't known.
- What the eleven transfers Sony's makes to an empty slot are for. Tabula makes one.
- A card of another kind, a PlayStation 1's: not watched. Tabula says nothing's there.
- A card taken out and another put in between two questions: the emulator can't do it yet.
- Sony's reads each page's error-correcting bytes and Tabula doesn't: it writes them.
