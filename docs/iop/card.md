# The memory card: a design, not built

**State, 2026-12-12:** nothing of this is written. It's what was watched of Sony's card
modules answering a program's first questions, what that says a card module of Tabula's own
has to do, and the stages proposed. One question is Naomi's before any code: where the
layout of a card's files is taken from.

What's settled already ([design.md](../design.md)): Tabula writes no cryptography. On a
console, Sony's own modules in the ROM go on authenticating cards. In an emulator there's no
fallback and none is needed: the emulated card answers without being authenticated, so
Tabula's own module can read it directly. **This page is about that module, for the image
that stands alone.**

## What was watched

*Watched,* not measured: `experiments/2026-12-12/card/watch.c`, in Project Emotion's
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

## The stages proposed

1. **Asking what's there.** A server at 0x80000400 that answers libmc's start and its
   question about a slot: no card (-11), or a card, with its type, whether it's formatted
   and how much is free, the first answer -1 and later ones 0. It reads the card and never
   writes its pages. It sets the card's terminator as Project Emotion measured a console's
   MCMAN to leave it. This is what gets Project Emotion's loader past its card step.
2. **Reading:** directories and files.
3. **Writing,** and formatting.

Stage 1 is held to a watch as the others are: the experiment's lines above, under Sony's and
under Tabula's, with no card, a formatted card, and a card that isn't formatted.

## For Naomi: where the layout comes from

The module has to know where a card's first page keeps its sizes and where its table of
clusters is. Two ways to know:

- **A. From public documentation of the card's file system,** as PS2SDK's public headers
  are taken for the calls' names and structures. The layout has been written up in public
  for twenty years. It didn't come from Sony, and Tabula would take the layout only, no
  code.
- **B. Worked out here:** from cards that Sony's MCMAN formats in the emulator, which hold
  nothing but the format itself, and from watching which pages it reads to answer. Slower,
  and what a field means would be an inference each time; but nothing would be taken on
  anyone's word.

My recommendation is A for the layout, checked by B: each field Tabula reads is also seen
in a card formatted in the emulator, and the watch holds the answers.

## Open

- What libmc's four starting calls are answered with, word for word, and what the question's
  0x30 bytes hold: in the logs, to be written out in stage 1.
- What the eleven transfers to an empty slot are for, and whether Tabula needs more than
  one to know nothing is there.
- A card that isn't formatted, and a card of another kind (a PlayStation 1's): not watched
  yet.
- The console's form: with Sony's MCMAN in use there, which SIO2 driver sits under it
  ([sio2man.md](sio2man.md)).
