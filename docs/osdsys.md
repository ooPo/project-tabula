# OSDSYS: starting a disc's program

The first program the kernel starts: on Tabula it starts the program a disc names, and keeps
the play history on the memory card. With no disc to start it shows screens of its own: the
memory cards and their saves.

**State, 2026-12-17:** Tabula's OSDSYS starts the program a disc names. With none, in an
image for the emulator, it shows a first screen, a browser of the memory cards, where a
save can be deleted or copied and a card formatted, the console's settings, and what
version this is
([below](#the-screens)). It reads those settings as it starts and hands them to the kernel
for a game to ask for. The logo isn't built. `scripts/boot-test`, part of `make whole`, starts
Tabula's image from the reset with a disc of nobody's in the drive, and the disc's program
finds what it found under Sony's BIOS 1.60: one argument, its own name as the disc's
`SYSTEM.CNF` gives it; thread 1; and its own disc's files.

**Held by:** `make whole` (`scripts/boot-test`, `tests/history/watch.py --tabula`,
`scripts/screens-test`). Sony's side of the history and of the screens: `make sony`.

**Watched, not measured:** in Project Emotion's emulator. Sony's 1.60 was given a console's
settings, since without them it stops at its first screen, as the console's own 1.10 did.

## What it does

1. Waits for the IOP to say it has started, and starts the link as a program's library does
   (`eeload/link.h`, which EELOAD uses too: no interrupt handler, nothing of PS2SDK's).
   Then it reads the console's settings from the drive and hands the kernel the word a
   game asks for ([below](#the-settings)).
2. Opens `cdrom0:\SYSTEM.CNF;1` through the IOP's file service, reads up to 1,008 bytes, and
   closes it ([iop/cdrom.md](iop/cdrom.md)).
3. Finds the line `BOOT2 = ` and takes what follows as the program's name.
4. In an image with the cards' module, keeps the play history on the memory card
   (below).
5. Calls LoadExecPS2 with that name and no arguments
   ([ee-kernel/loadexec.md](ee-kernel/loadexec.md)): the IOP is started again, and the
   program is loaded from the disc and started.

With no disc, no such file, or no such line, it says so on the EE's serial port and shows
[its screens](#the-screens), or sleeps in an image that hasn't them.

## Where it differs from Sony's

- **Sony's shows a logo first,** from a program of the ROM's that reads the disc's first
  sectors, and loads the disc's program after it. Tabula has no logo, and nothing checks the
  disc.
- **Sony's checks the name against the drive's key for the disc** (Project Emotion's
  emulator makes that key from the name). Tabula asks the drive nothing of the kind, and
  starts whatever a disc names. It sends none of the drive's S commands.
- **Only `BOOT2` is read.** A PlayStation disc's `BOOT`, and the `VER` and `VMODE` lines,
  aren't.
- **Sony's makes the settings and the card's checks first,** and goes to its screens with
  no disc. Tabula reads the settings, makes no check of the card, and its screens are
  its own ([below](#the-screens)).
- **Sony's history folder has an `icon.sys` that isn't Tabula's to copy:** see below.

## The play history Sony's keeps

*Watched, 2026-12-16:* `tests/history/watch.py`, BIOS 1.60 in Project Emotion's emulator,
its 38 lines kept in `tests/history/watched.txt`. A game is started on cards whose history
was filled in beforehand with made-up names, and the file is read afterwards.

Before a disc's program starts, Sony's first program makes a folder on the card in slot
1, `BADATA-SYSTEM` on this console (the second letter is the region's: see below), with two files: an `icon.sys` of 1,776 bytes, the same
each time, titled "Your System Configuration", and **`history`, 462 bytes: 21 entries of
22.** That's 26 pages of the card written at every start.

| Bytes | What |
|---|---|
| 16 | the name of the disc's program, as `SCUS_973.28`, with zeroes after |
| 1 | how many times it's been started |
| 1 | 1 in a new entry |
| 1 | 0 in a new entry |
| 1 | 0, and left as it was |
| 2 | the day of the last start: the year less 2000 in the top seven bits, then four of the month, then five of the day. One day's value was seen, so the packing is the reading that fits it |

- **A game not in the file gets an empty entry, chosen by a number:** of the empty
  entries in order, the one at that number's remainder by how many there are. The ten
  census games each went to entry 15 of a formatted card, so the name has no part in it.
  One number fits all fifteen placements watched, from 21 empty entries down to 11, and
  one. **It was the same number at every start,** which in an emulator says only that
  every start is alike: on a console it's taken to be drawn anew.
- **On a full file the entry started the fewest times gives way;** of those, the one with
  the oldest day; of those, the first. The count comes before the day: each was tried
  against the other.
- **A game already in the file** keeps its entry. Its count goes up by one and its day
  becomes today's, even when the day kept was later. A count stops at 127, and one above
  that is brought down to it.
- **At 63 starts and only then the two bytes after the count change:** the first gains a
  bit and the second is that bit's number. From `01 00` came `11 04`, from `03 01` came
  `13 04`, and the count went to 64. From `7f 00` came `7f 07` and from `ff 07` the same,
  with the count left at 63. How the bit is chosen isn't known: it was bit 4 both times
  one was set.
- **The folder's second letter is the region's.** *Watched, 2026-12-16,* with one disc
  under four more of Sony's: the European 1.60 makes `BEDATA-SYSTEM`, and the Japanese
  1.00 `BIDATA-SYSTEM`, with the same two files. The Japanese 1.00's files have mode 8417,
  the older card protocol's; its folder is A027 like the others.
- BIOS 1.10 and the European 2.00 keep one as the 1.60s do: `BADATA-SYSTEM` and
  `BEDATA-SYSTEM`, mode A027, their files 8497. Neither had started a disc in the emulator
  at first, for reasons that were the emulator's and the image's
  ([osdsys-screens.md](osdsys-screens.md), [discoveries.md](discoveries.md)).

What reads the file isn't shown here. No census game asks for it.

## The history as Tabula keeps it

`osdsys/history.c`, since 2026-12-16. `tests/history/watch.py --tabula`, part of
`make whole`, starts Tabula's image on the same 38 cards and holds the file to Sony's
record: 22 lines are the same, and 16 differ only in which empty entry or which clear bit
was drawn, which the check lets be any.

Before the disc's program is started, OSDSYS loads the ROM's `SIO2MAN` and `MCMAN`
([iop/card.md](iop/card.md)), reads `/BADATA-SYSTEM/history` if it's there, changes it by
the rules above, and writes it back. With no card, or one not formatted, it does nothing.

- **It's for an emulator's card, and guarded twice.** The card module is Tabula's own and
  isn't in an image made for a console, and without it OSDSYS is built with none of this.
  And where the IOP was running before Tabula's kernel was, as when a console's EE is
  handed over, it does nothing: there `rom0:XMCMAN` would be a card module of Sony's.
- **The number that draws an entry** is the processor's count of its own cycles. Sony's
  source of it isn't known.
- **The day** is read from the time the card module stamps the file with as it's made
  anew, which is the drive's clock: OSDSYS has no call for the clock itself yet.
- **The folder's name goes by the image's region,** `BADATA-SYSTEM`, `BEDATA-SYSTEM` or
  `BIDATA-SYSTEM`, as `REGION` is A, E or J when it's built ([romver.md](romver.md)).
- **The folder and files have the modes Sony's leaves,** A027 and 8497: OSDSYS asks for
  the newer card modules, `rom0:XMCMAN`, as Sony's does, and sets the folder's mode
  ([iop/card.md](iop/card.md)).
- **`icon.sys` is Tabula's own,** 964 bytes in the layout public documentation gives: the
  title Sony's has and nothing else. Sony's is 1,776 bytes, and its contents are Sony's.
- It adds about a second before a game's program is loaded.

## The screens

`osdsys/screens.c`, since 2026-12-17: what's shown when there's no disc to start. The
places are the ones Sony's has ([osdsys-screens.md](osdsys-screens.md)), and so is
everything that touches a card. The look is Tabula's own.

| Screen | Reached by | What it shows |
|---|---|---|
| The first | no disc to start | Browser and System Configuration |
| Browser | cross on its line | A line for each slot: what's free on its card, "Unformatted", or none |
| A card | cross on its line | Its saves, each by the title its `icon.sys` gives it |
| A save | cross on its line | Its title, its folder's name, when it was last changed, its size, and Copy and Delete |
| Copy | cross on it | The other slot's card and what's free on it, and "Are you sure?" |
| A card not formatted | cross on its line | "Unformatted. Format now?" |
| System Configuration | cross on the second line | A list that goes round: Clock Adjustment with the time under it, which goes on counting, then Screen Size, Digital Out (Optical), Component Video Out, Language, each with what it's set to |
| Clock Adjustment | cross on its line | The time as it was on the way in, its seconds at zero, in six fields from the year to the seconds |
| The clock's options | triangle on Clock Adjustment's line | Time Format, Date Format, Time Zone and Daylight Savings Time, each with what it's set to; cross on one gives its choices, or the time zone's minutes |
| A setting | cross on its line | Its choices side by side, chosen by left and right, which go round; a language one at a time |
| Version Information | triangle on the first screen | That this is Tabula, and what the ROM's `ROMVER` says: the version, the region, the date of the source, and the Sony BIOS it behaves as ([romver.md](romver.md)) |

| | |
|---|---|
| ![The first screen](pictures/first.png) | ![The browser: a line for each slot](pictures/browser.png) |
| ![A card's saves](pictures/card.png) | ![A save](pictures/save.png) |
| ![A copy's question](pictures/copy.png) | ![A delete's question](pictures/delete.png) |
| ![System Configuration](pictures/settings.png) | ![Clock Adjustment](pictures/clock.png) |
| ![A setting: the language](pictures/setting.png) | ![Version Information](pictures/version.png) |
| ![The clock's options](pictures/options.png) | ![The time zone](pictures/zone.png) |

The pictures are taken by `scripts/screens-pictures` in Project Emotion's emulator, and
taken again when a screen changes. The saves in them are made up:
`tests/screens/saves.c` writes them on a formatted card through Tabula's own card module,
so that nothing shown is anyone else's. The date on the version's screen is the day the
image was built.

- **Cross enters and circle goes back, in every region.** Sony's Japanese 1.00 has them
  the other way about.
- **A save is deleted as the later of Sony's programs deletes one** (1.10 to 2.00): its
  `icon.sys` is renamed `___iconsys_tmp_d___`, the folder is listed, each file is deleted
  with the renamed one last, and then the folder. So a delete cut short leaves a folder
  that can be told from a save.
- **A format is one call** of the card module's, as Sony's is.
- **A save is copied as Sony's copies one:** the folder is made on the other card, each
  file is copied, `icon.sys` under the name `___iconsys_tmp_c___` and last, that file is
  given its own name, and the folder is given the mode the save's folder has. Over a save
  that's there already, that save is deleted first, as a delete does it.
- **No is chosen first where something would be lost,** as in Sony's: at a delete's "Are
  you sure?", at "Format now?", and at a copy's "Overwrite the data there?". At a copy's
  "Are you sure?" Yes is first, as in Sony's. Circle is No.
- **A setting kept by cross is written to the drive at once,** in the bits Sony's was
  watched to change for it, and one left by circle isn't. `scripts/screens-test` changes
  each and holds the settings' bytes to that; beside Sony's 1.10 and 1.60 it has both
  change Screen Size and the language, and the settings' file is the same after either.
- **The clock is shown and set as Sony's shows and sets it.** The drive keeps it in
  Japan's time. What's shown is that moved to the settings' time zone, an hour on with
  daylight saving, and written as the two formats say, so Tabula and Sony's say the same
  time on one console. In Clock Adjustment left and right go from field to field and
  round, up and down change the one field, which goes round and carries nothing to the
  next, cross sets the drive's clock and circle leaves it. The seven bytes the drive is
  set with are the ones Sony's 1.60 sent for the same presses, the month's top bit set
  among them; `scripts/screens-test` holds them to that, and beside Sony's 1.10 and 1.60
  gives both the same presses.
- **The clock's four options are kept where Sony's keeps them, and a game is handed them
  as under Sony's.** Each of the three with choices changes the bits Sony's 1.60 changed
  for it, and the time zone the eleven bits of its minutes; beside Sony's 1.10 and 1.60
  `scripts/screens-test` has both set each option, and the settings' file is the same
  after either, but for the place's number. The time format, the date format and daylight
  saving reach a disc's program by the kernel's second call for the settings, in the top
  four bits of its second byte, and the time zone in the first call's word:
  `scripts/boot-test` runs its program a second time with all four set otherwise, and
  holds Tabula to what Sony's handed it then (`tests/boot/watched-options.txt`). **The
  records are BIOS 2.00's since 2026-12-26,** which hands a program three things other
  than 1.60 did: the word's bits 13 to 15 are 2 and not 1; the second call's first, third
  and fourth bytes are 2, 2 and 1 and not 0; and **a disc's program can't set the drive's
  clock.** Under 2.00 the set call of the drive's server answers a word of 0 and the
  clock reads as before, once the IOP has been started with the ROM's list for games,
  rom0:EELOADCNF, as it is for a disc's program. A program started without that restart,
  or after a restart that names no list, sets it as under 1.60 (*watched* with
  `tests/boot/program.c` and two copies that restart the IOP first). Tabula's core notes
  a restart with that list and refuses the set after it (`iop/boot.c`, `iop/cdvdfsv.c`);
  its own screens run before, and set the clock.
- **Clock Adjustment's fields and ends are Sony's too.** The date's three fields come in
  the order the date's format has them, and on the 12 hour clock the hour is shown so,
  with AM or PM after, and still goes through all 24. A day past its month's last becomes
  the last. The drive keeps a hundred years from 2000 in Japan's time: a time before them
  becomes their first moment and one after them their last, and the year goes round
  between the two years those are shown in, 1999 to 2099 for a zone behind Japan's.
  `scripts/screens-test` holds eight more walks to the bytes Sony's 1.60 sent, and gives
  them to Sony's 1.10 and 1.60 beside Tabula.
- **A direction held repeats,** after half a second and then some four times a second, as a
  year held in Sony's ran on. The rate was counted over twenty seconds, not timed press
  by press.
- **Either port's controller works the screens,** the two mixed, as Sony's 1.60 was watched
  to take the second port's. Tabula's controller module answers for both in one call.
- **A slot is asked what's there four times a second, the two turn about,** so each
  twice a second, where Sony's asks each about four times. The controller isn't read
  while a card is asked, and with both asked together a press shorter than a fifth of a
  second could fall into the gap whole and be lost ([discoveries.md](discoveries.md)). A screen
  follows a card put in or taken out.
- **The card it leaves is the card Sony's leaves.** `scripts/screens-test --bios`, part of
  `make sony`, has Sony's start of a game leave its save on a card, and then has each of
  the two delete that save from a copy by the same choices, copy it to a formatted card
  in the second slot, and copy it over itself there; and has each format a card never
  formatted. Under BIOS 1.10 and 1.60 the cards differ only in the seconds of the times
  entries were made and changed at.

What's Tabula's own:

- **A copy goes to the other slot's card without asking which,** there being two slots.
  Sony's asks. A file is copied 64 KB at a time, where Sony's reads and writes it whole;
  the card is the same after either. With no room on the other card, no card there or
  one not formatted, it says so in its own words and changes neither card, and Sony's
  1.60 given the same presses changed neither. A copy over a save counts the room the
  save there gives up, before it's deleted: one too large for the card is refused with
  the save there untouched.

- **The look:** letters on one colour, in a picture of 640 dots by 448 (512 in a European
  image) that's kept in memory and sent to the GS whole when it changes. There are no
  icons, no sounds and no movement. Nothing of Sony's is drawn, since nothing of Sony's is
  in the image: not its fonts, its pictures or its sounds.
- **The letters** (`osdsys/font.h`, drawn in `osdsys/font.py`): 5 dots by 8, for the
  characters from a space to a tilde.
- **A save's title is read from its `icon.sys`** in the layout public documentation
  gives: 68 bytes of two-byte letters at 0xC0, and at 6 where the second line starts. The
  Latin letters, the digits and some marks are shown; any other letter, a Japanese title's
  among them, is a question mark for now. A folder with no `icon.sys` is shown by its name.
  The save's icon isn't read at all.
- **A save's size** is counted in the card's 1 KB clusters, its files' and its folder's
  entries'. What Sony's shows for a save wasn't held against it.
- **The controller is read by a module of Tabula's own,** `OSDPAD` in the ROM
  (`iop/modules/pad.c`): one remote call, of a server whose number is Tabula's own, that
  asks a port's controller which buttons are down. It isn't the ROM's `PADMAN`, which
  Tabula hasn't got: games bring their own ([iop/sio2man.md](iop/sio2man.md)). The first port's
  controller is the one read, in the digital mode it starts in.
- **Each screen says its name on the EE's serial port** as it's drawn, which is how the
  test follows a walk.

## The settings

`osdsys/settings.c`, since 2026-12-17. As it starts, before it looks for a disc, Tabula's
first program asks the drive's server for the console's settings by the four calls Sony's
makes ([osdsys-screens.md](osdsys-screens.md#what-the-settings-ask-of-the-drive), which
has the bits too), and Tabula's core sends the drive its four commands for them
(`iop/cdvdfsv.c`).

- **The kernel is handed the word a game asks for** (SetOsdConfigParam, 0x4A), made of
  the settings as Sony's was seen to make it. `scripts/boot-test` has a disc's program
  print the word, and Tabula's is Sony's with the settings as they were and with three of
  them changed.
- **A console whose settings were never made** has a language of 0 there, which would be
  Japanese. Tabula takes that as English until a language is chosen. Sony's asks for the
  settings to be made first; Tabula doesn't.
- **Nothing of the settings changes what Tabula's own screens do:** they're in English
  whatever the language, and the picture is the same whatever the screen's shape or the
  video's kind. The settings are for the games.
- **The time zone is its minutes from Greenwich, not a place.** Sony's has a list of
  places, each with its minutes, and keeps both the minutes and the place's number in the
  list. The list is Sony's, so Tabula has none: left and right change the zone by a
  quarter hour, up and down by an hour, from twelve hours behind to fourteen ahead, and
  the place's number is left as it was. Sony's 1.60, given settings whose minutes and
  number disagreed, showed the time by the minutes and the place's name by the number.
  So after Tabula changes the zone both show the same time, and Sony's may name a place
  that isn't in that zone until a place is chosen there.
  **The list isn't the same in every BIOS** (*watched, 2026-12-26*): from settings of four
  and a half hours ahead with place 0, one press right leaves an hour ahead under 1.60, and
  five hours ahead with place 57 under 2.00. So `scripts/screens-test` lets Sony's go first
  and walks Tabula to the minutes Sony's left: what's held is that the two then leave the
  same settings, but for the place's number.
- **The other three of the clock's options have Tabula's words for their choices:**
  "24 hour clock" and "12 hour clock", the three orders of a date written out, and
  "Standard Time" and "Summer Time".
- **Only the bits a setting was watched to change are changed.** The rest of the two
  blocks goes back as it was read.
- It isn't done where the IOP was running before Tabula's kernel was: the drive's server
  there is Sony's.

Like the play history, the screens are **for the emulator:** they need the card module,
so an image for a console has none of them, and they aren't shown where the IOP was running
before Tabula's kernel was. The display's numbers are the ones a program's library sets
for a television; they haven't been seen on a screen.

## Open

- The disc's logo and the check of the disc: not built ([features.md](features.md)).
- **Polish, put off until Tabula is to be a console's everyday BIOS** (decided
  2026-12-17): neither helps a game run nor shows anything of the hardware.
  - *A save's icon.* It's a model with a texture that moves, kept in the save, so the
    browser would need to draw models: more than the rest of the screens together, and
    against the look as it's agreed, which has no icons.
  - *Titles in Japanese letters.* Tabula's letters are its own and Latin only. Kana could
    be drawn, some 170 of them, and most titles would still be half question marks; kanji
    are some 3,000 more, which means a font of someone else's in the repository, its
    licence to agree first. Until then such a title is question marks, and the folder's
    name is shown as ever.
- Clock Adjustment: what Sony's does with a day past its month's last, how it lays the
  fields out under the other formats, what years it takes, and what the month's top bit
  is to the drive. A console's drive hasn't been set by Tabula, nor asked what month it
  gives back.
- The screens on a console: they need a card module that speaks to a real card, and a
  look at the picture on a television.
- A PlayStation disc's `BOOT`, and the `VER` and `VMODE` lines: not read.
- In the play history: how Sony's draws an entry and a bit; whether the day follows a time
  zone.
