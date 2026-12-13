# The memory card

**State, 2026-12-12:** the first of three stages is built. The core has a card server of
its own that answers PS2SDK's libmc's start and its question about a slot, by reading the
card. `scripts/card-test`, part of `make whole`, asks about nine cards and no card on
Tabula's image and gets Sony's answers, all 126 lines; each card is byte for byte what it
was afterwards, and nothing of MagicGate's is sent. Directories, files and writing aren't
there.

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

## How Tabula does it

`iop/card.c`, a server of the core's at 0x80000400, there once a program has asked for the
ROM's MCMAN or MCSERV to be loaded. Its calls, as watched: 0x70, the start, answers 0;
0x78 is the question; 0x0A answers 0 and any other -5, as Sony's did to the ones libmc
tries. A question's 0x30 bytes hold the port in their second word and, in their eighth, an
address in the program's memory: 64 bytes are sent there, the type and the free clusters
first, and the result goes back in the call's reply.

What it sends a card is what Project Emotion's card suite sends, which a console's card
answered, through the core's own SIO2 driver with the settings a console's driver was
measured to use:

1. Asks whether a card is there (0x11). No acknowledge: -11.
2. For a card not seen before: sets the terminator to 0x5A, as a console's driver leaves
   it (0x27); reads the first page (0x23 for the address, 0x43 four times for 128 bytes
   each, 0x81), each piece checked against the sum it comes with; and reads the table to
   count, 67 pages on the card here. The answer is -1.
3. For a card seen before, nothing more is read: the answer is 0, with what was counted.

A card is forgotten when its slot is found empty.

## The stages

1. **Asking what's there:** built, above.
2. **Reading:** directories and files.
3. **Writing,** and formatting.

## Open

- What the eleven transfers Sony's makes to an empty slot are for. Tabula makes one.
- A card of another kind, a PlayStation 1's: not watched. Tabula says nothing's there.
- A card taken out and another put in between two questions: the emulator can't do it yet.
- A question takes the core's one thread for servers while the card is read, about 400
  transfers the first time, so a file or a module asked for meanwhile waits.
- Sony's reads each page's error-correcting bytes and Tabula doesn't.
- The console's form: with Sony's MCMAN in use there, which SIO2 driver sits under it
  ([sio2man.md](sio2man.md)).
