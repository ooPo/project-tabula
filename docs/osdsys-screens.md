# OSDSYS: the screens Sony's shows with no disc

What Sony's first program shows when there's no disc to start, and what each screen asks
of the memory card, the drive and the ROM. Tabula's own screens are written from this
watch, and are in [osdsys.md](osdsys.md#the-screens).

**State, 2026-12-16:** watched under Sony's American 1.60, and then the same presses
under the European 1.60 and 2.00, the Japanese 1.00 and the American 1.10
([below](#the-european-and-japanese-images)). Of it Tabula has the first screen, the
browser, a delete, a format, a copy, the settings, and the clock with its four options.

**Held by:** `make sony` for a delete, a format, two copies and two settings changed, which
`scripts/screens-test --bios` has Sony's do again beside Tabula. The rest was watched by hand, from pictures, and no
check repeats it.

**Watched, not measured:** in Project Emotion's emulator, with a console's settings, with
presses made at set times (`ps2emu --step`), a picture every two seconds (`--screenshots`)
and every message between the EE and the IOP kept (`--watch-sif`). The pictures aren't
kept. The card's calls are the newer protocol's, by the numbers in
[iop/card.md](iop/card.md).

## The screens

**The first screen** comes 8 to 12 s after the reset: two lines, Browser and System
Configuration, with cross to enter and triangle for the version.

| Screen | Reached by | What it shows |
|---|---|---|
| Browser | cross | One box for each card that's there; "No data" with none |
| A card | cross on its box | The card's name and what's free, and an icon for each save, its title as the save's `icon.sys` gives it |
| A save | cross on its icon | Its title, date and size, and Copy and Delete |
| System Configuration | cross on the second line | A list that goes round: Clock Adjustment, Screen Size, Digital Out (Optical), Component Video Out, Language |
| A setting | cross on it | Its choices side by side, chosen by left and right and kept by cross. The clock's is one field at a time, changed by up and down |
| The clock's options | triangle on Clock Adjustment | Time Format, Date Format, Time Zone, Daylight Savings Time |
| Version Information | triangle on the first screen | Console, Browser, CD Player, PlayStation Driver |
| The driver's options | triangle on Version Information | Disc Speed and Texture Mapping, each Standard |

Circle goes back from each. A press held for a second repeats and goes round a list of
two, so a watch has to press for less: 0.15 s was used.

## What it asks at its start

Before its first screen, with a card that holds a game's save and a play history:

- **The card's newer protocol is started,** and each slot asked what's there.
- **Two programs are looked for on the card** and not found: `osd170.elf` and then
  `osdmain.elf`, in a folder `BAEXEC-SYSTEM`. Only slot 1 was looked in. What it does when
  one is there wasn't watched.
- **Two modules for a hard disk are loaded** from the ROM, `ATAD` and `HDDLOAD`; the
  second says it didn't stay.
- **Six files of the ROM are opened:** `FONTM`, `FNTIMAGE`, `SNDIMAGE`, `TEXIMAGE`,
  `ICOIMAGE` and `TZLIST`; and `ROMVER` twice, and `DVDID` of the second ROM.
- **The play history is read,** 462 bytes of it, which is its 21 records.
- **The settings are read from the drive:** the S calls 0x0E, 0x10 and 0x0F, and five
  others once each (0x1E, 0x18, 0x1A and the N call 0x0A among them).
- **The sound's server** (0x80000601) is called 96 times in the first run, most of them
  one call, 0x500D.

**While any screen shows,** each slot is asked what's there about four times a second,
turn by turn, and the drive is asked the time (S call 0x01) every so often.

## What the browser asks of the card

- **Entering a card:** one list of its root (`/*`), then each save's `icon.sys` and the
  icon file that names, opened, read and closed. For the history's folder only its
  `icon.sys` was read.
- **Entering a save:** one list of its folder.
- **Copy** with one card in: "No media available for copying to." Nothing was asked.
- **Delete** asks "Are you sure?" with No chosen first. With Yes:
  1. `icon.sys` is renamed to `___iconsys_tmp_d___` (the set call, 0x0E, with flag 0x10);
  2. the folder is listed again;
  3. each file is deleted, the renamed one last;
  4. the folder is deleted.

  So a delete that's cut short leaves a folder with no `icon.sys`, which a browser can
  tell from a save. The card went from 7,793 KB free to 7,992 KB.
- **An unformatted card** (every byte 0xFF) is shown as "Unformatted", and entering it
  asks "Format now?" with No chosen first. With Yes it's one call, 0x10, and the screen
  says "Formatting completed." The card it leaves is the formatted card the tests keep
  but for the root folder's two entries, which hold the time.

## What a copy asks of the cards

*Watched, 2026-12-17,* under the American 1.60, with a second card in the emulator's slot
2: the save Sony's own start of a game leaves, copied to a formatted card; the same with
the folder's and a file's modes changed beforehand; and twice over a save that was there
already, answered No and Yes.

- **Copy asks where to,** "Select media for copying to.", with the other card's name and
  what's free on it, and then "Are you sure?" with **Yes chosen first**. It ends with
  "Copy completed."
- **What it asks of the cards:**
  1. the save's folder is listed on the first card;
  2. a folder of the same name is made on the second;
  3. each file is opened on the first and made on the second, read whole in one read and
     written whole in one write, and both closed. `icon.sys` is written under the name
     `___iconsys_tmp_c___`;
  4. that file is renamed `icon.sys` (the set call, 0x0E, with flag 0x10);
  5. the new folder is given a mode (the set call with flag 4).

  So a copy cut short leaves a folder with no `icon.sys`, as a delete cut short does.
- **The folder gets the mode the save's folder has; the files don't get theirs.** A folder
  changed to 8427 was copied as 8427, and one of A027 as A027. A file changed to 8417 was
  copied as 8497, which is what the newer card protocol leaves on any file it writes.
- **The times are the copy's own,** not the save's.
- **With the save on the second card already** it asks "Do you wish to overwrite previous
  data?" with No chosen first. No writes nothing. Yes deletes the save there as a delete
  does, the rename first, and then copies as above.

## What the settings ask of the drive

- **Changing Screen Size from 4:3 to Full** wrote the settings back at once: the S calls
  0x0E, 0x11 and 0x0F, where the start's read was 0x0E, 0x10, 0x0F. In the emulator's
  file of the console's settings two bytes changed: one from 0x30 to 0x32, and one
  fifteen bytes on from 0xE0 to 0xE2, by the same 2, so likely a sum.
- **Each setting but the clock is a few bits of two bytes.** *Watched, 2026-12-17,* under
  the American 1.60: each of the four changed by presses of right or left, fourteen runs,
  and the emulator's file of the settings held to what it was. The bytes are the first two
  of the second block:

  | Setting | Where | Choices, by their numbers |
  |---|---|---|
  | Digital Out (Optical) | byte 0, bit 0 | 0 On, 1 Off |
  | Screen Size | byte 0, bits 1 and 2 | 0 is 4:3, 1 Full, 2 16:9 |
  | Component Video Out | byte 0, bit 3 | 0 RGB, 1 Y Cb/Pb Cr/Pr |
  | Language | byte 1, bits 0 to 4 | 1 English, 2 French, 3 Spanish, 4 German, 5 Italian, 6 Dutch, 7 Portuguese |

- **The clock's four options are bits of the next two bytes.** *Watched, 2026-12-17,* under
  the American 1.60, each changed in a run of its own, and the time zone stepped to
  thirteen others:

  | Option | Where | Choices, by their numbers |
  |---|---|---|
  | Time Zone | byte 2, bits 0 to 2, with byte 3 | minutes ahead of Greenwich, eleven bits with a sign: 60 for an hour ahead, 1808 for four behind |
  | Daylight Savings Time | byte 2, bit 3 | 0 Standard Time, 1 Daylight Savings (Summer Time) |
  | Time Format | byte 2, bit 4 | 0 the 24 hour clock, 1 the 12 hour |
  | Date Format | byte 2, bits 5 and 6 | 0 YYYY/MM/DD, 1 MM/DD/YYYY, 2 DD/MM/YYYY |

  Bit 7 of byte 2 was 1 throughout. A zone chosen also put a number in byte 5: which
  line of the list it is, since several lines have the same minutes. The settings Project
  Emotion's checks use have 270 minutes there, four and a half hours ahead.
- **The time comes from the minutes, the place's name from the number.** *Watched,
  2026-12-17,* under the American 1.60, with settings made by hand. With 60 minutes and
  the number left at 0, the time shown was an hour ahead of Greenwich and the Time Zone
  option still named the list's first place, with the four and a half hours that go with
  it written under. With 270 minutes and the number 1, the time was four and a half hours
  ahead and the option named the second place, with one hour under it. So the two aren't
  held together, and the time needs only the minutes.
- **A disc's program is handed three of the four by the kernel's second call for the
  settings** (0x6F), in the top four bits of the second byte it gives: 0x10 with daylight
  saving, 0x20 with the 12 hour clock, 0x40 and 0x80 for the date's two other formats,
  the bits in the order they have in the settings' own byte. The zone's minutes are in
  the first call's word. *Watched, 2026-12-17,* under the American 1.60, each set in a run
  of its own (`tests/boot/watched-options.txt` keeps one with all four set).
- **The time shown is the drive's, less nine hours, plus the zone, plus an hour with
  daylight saving.** The drive's clock at midnight on 2002/01/01 showed 19:30 the day
  before by those settings, 16:00 an hour ahead of Greenwich, 11:00 four behind, 6:00
  nine behind, and 20:30 with daylight saving. The 12 hour clock showed 7:30:40 PM; the
  24 hour clock showed an hour before ten with no zero before it.
- **Clock Adjustment** stops the time as it is on the way in, with its seconds at zero,
  and has six fields, the year to the seconds. Right goes to the next and from the
  seconds back to the year. Up on the year made 2001 2002; up on the month made 12 01 and
  left the year. Cross set the drive's clock and went back to the list, where the time
  went on from there; circle went back and the clock had gone on undisturbed.
- **The set is the drive's own seven bytes, in Japan's time.** The S call 0x02, and the
  drive's command 0x09 with seconds, minutes, hours, a zero, the day, the month and the
  year, in decimal digits, as its read (0x08) gives them. Set to 2002/01/31 19:30:00 with
  the zone four and a half hours ahead, it sent midnight on 1 February: `00 00 00 00 01
  82 02`. **The month had 0x80 added,** and it's the first program that adds it: a
  program that asked the S server to set February sent 0x02, and the server passed it on
  as it came (`tests/boot`).
- **Clock Adjustment under the other formats, and at its ends.** *Watched, 2026-12-17,*
  under the American 1.60, by the picture and by the bytes the drive was set with:
  - The date's three fields are in the format's order: with MM/DD/YYYY the first field
    was the month, and with DD/MM/YYYY the day, which went from 31 round to 01.
  - On the 12 hour clock the hour's field showed 7 with PM after the seconds; six presses
    of up took it through 12 AM to 1 AM, and the drive was set six hours on. So it has
    all 24 hours and no field for AM and PM.
  - With the day at 31, the month taken to February showed 28 at once, and 29 in 2000.
  - The year went down from 2001 to 2000 and to 1999, which with this zone is the drive's
    first moment, 2000/01/01 0:00:00 in Japan: shown 1999/12/31 19:30:00. Down again
    showed 2099/12/31 19:29:59, the drive's last second, and from there 2098 with the
    same time. Up from 2098 showed 2099/12/31 19:29:59, not 19:30:00; up again 1999/12/31
    19:30:00; and again 2000. So a time outside the drive's hundred years becomes the
    nearer end of them, and the year goes round from one end's year to the other's.
  - A direction held repeats: up held for twenty seconds took the year on by 87.
- **The second port's controller is taken as the first's.** *Watched, 2026-12-17,* under
  the American 1.60: down and cross on it chose and entered System Configuration, and
  presses of the two controllers mixed moved the one list.
- **The S server's two calls for the clock:** 0x01 sends nothing and gets a word of 1
  and then the drive's eight bytes, a zero and the seven; 0x02 sends eight bytes, of which
  the last seven go to the drive, and gets a word of 1, a zero and the seven back.

  Each list of choices goes round: left from 4:3 is 16:9, and left from English is
  Portuguese, so the American list has no Japanese. Bits 4 and 5 of byte 0 were 1
  throughout, and bit 5 of byte 1.
- **The settings are blocks of 15 bytes with a 16th that's their sum.** The byte that
  changed with each setting, fifteen on, changed by the same amount every time.
- **The four calls, as they went over the link:**

  | Call | Sent | Back |
  |---|---|---|
  | 0x0E, open | three bytes: 0 to read or 1 to write, 1, 2 | 1 and 0 |
  | 0x10, read | nothing | 1,032 bytes: 2, 0, then the two blocks' 15 bytes one after another |
  | 0x11, write | 1,024 bytes that start with the two blocks' 15 bytes | 2 and 0 |
  | 0x0F, close | nothing | 1 and 0 |

  The 1 and 2 of the open fit the drive's command for it, which takes an area and a count
  of blocks: the second of three areas, two blocks. Whether the 2 that comes back from a
  read and a write is that count wasn't tried with another.
- **A game is handed a word made of them.** A disc's program that asks the kernel for the
  settings (call 0x4B) got 0x21C12010 with the settings as they were, and with each
  setting changed the same bits changed in it: byte 0's low five bits are the word's low
  five, the language is bits 16 to 20, and the three low bits of byte 2 with byte 3 are its
  top eleven. Bits 13 to 15 were 1. The kernel's second pair of calls (0x6E and 0x6F) had
  zeros ([ee-kernel/start.md](ee-kernel/start.md)).

## The European and Japanese images

*Watched, 2026-12-16,* by the same seven sets of presses, with the same settings and the
same card, whose save and history an American image had made.

**The European 1.60 is the American 1.60 with another letter.** Every screen, every
wording, the calls at its start, at a delete, at a format and at a changed setting, and
the two bytes of the settings that changed: all the same. The one difference found is the
region's letter: it looks for its programs in `BEEXEC-SYSTEM` and its history in
`BEDATA-SYSTEM`. It showed the American history's folder as a save like any other.

**The Japanese 1.00 is an older program,** with the same screens in the same places:

| | American and European 1.60 | Japanese 1.00 |
|---|---|---|
| To enter, to go back | cross, circle | circle, cross |
| The card's protocol | the newer | the older |
| Modules it loads at its start | `ATAD`, `HDDLOAD` | `CLEARSPU`, `SIO2MAN`, `MCMAN`, `MCSERV`, `PADMAN`, `OSDSND` |
| A program looked for on the card | `osd170.elf`, then `osdmain.elf`, slot 1 | `osdsys.elf`, both slots, in `BIEXEC-SYSTEM` |
| The ROM's files it opens | `FONTM`, `FNTIMAGE`, `SNDIMAGE`, `TEXIMAGE`, `ICOIMAGE`, `TZLIST` | `OSOPEN`, `OSCLOCK`, `OSBROWS`, `OSFONTM`, `OSFONTS`, `MOPEN`, `MCLOCK`, `MBROWS`, `FONTM`, `FONTS` |
| A part of itself looked for on the card | none seen | `OSBROWS` in `BIEXEC-SYSTEM`, slot 2 then slot 1, by the file service |
| The history | read from slot 1 | opened in both slots |
| Entering a save | one list of its folder | the list, then each file opened, sought in and closed |
| A save's size, the same save | 199 KB | 196 Kbytes |
| Delete | `icon.sys` renamed, the rest deleted, it last | `icon.sys` deleted first, with no rename, then the rest |
| The clock | shown by a time zone: 19:30 the day before | shown as the drive gives it: 0:00 |
| The clock's options | triangle: four of them | none: triangle does nothing |
| Version Information | Console "Unknown", Browser 1.20, CD Player 1.20, PlayStation Driver 1.10 | Unit "SCPH-10000", and 1.00 for all three |
| The driver's two options | Standard | Compatible |
| A changed Screen Size, in the settings | a byte from 0x30 to 0x32 | the same byte from 0x30 to 0x12 |

Its wording differs here and there ("No available media to be copied.", "Unformatted. Do
you wish to format it?"). Its format is one call too, the older protocol's 0x77, and its
delete ends the same way: the folder last.

**So the rename before a delete is the later program's,** and the first one's delete, cut
short, leaves a save with no `icon.sys` and nothing to say it was being deleted.

**The settings byte:** both set bit 1 for Full. The 1.00 also cleared bit 5, which the
1.60s had left set and the 1.00 presumably has another use for or none; which isn't known.

**The European 2.00 is the 1.60's program, a little later.** It showed no picture in the
emulator until the emulator's drive answered two commands only a later console's has, with
zeros (Project Emotion's `docs/discoveries.md`, 2026-12-16); what it shows of the region
may lean on that. Every screen and every card call of the seven sets of presses is the
European 1.60's, and so are the two settings bytes. What differs:

| | European 1.60 | European 2.00 |
|---|---|---|
| The first screen comes | 8 to 12 s | 12 to 16 s |
| A program looked for on the card | `osd170.elf`, then `osdmain.elf` | `osd210.elf`, then `osdmain.elf` |
| Modules it loads at its start | `ATAD`, `HDDLOAD` | `XDEV9`, `XDEV9SERV` |
| The ROM's files it opens besides | | `OSDVER`, `PS1ID`, `PS1VERE` |
| Version Information | Browser 1.20, CD Player 1.20, PlayStation Driver 1.10 | Browser 1.40, CD Player 2.00, PlayStation Driver 1.11 |
| In the browser | | a small picture of a card at the top left |
| A time zone | named by a country | named by a city |
| Copy with one card | "No media available for copying to." | "No destination available for copying to." |

With the European Tekken Tag Tournament demo in the drive it starts the disc's program at
12.2 s and keeps a play history as the 1.60 does: `BEDATA-SYSTEM` with mode A027, its
`history` and `icon.sys` with 8497.

**The American 1.10 is the 1.60's program, a little earlier** (*watched, 2026-12-17,* under
a 1.10 image without a modchip's code, [discoveries.md](discoveries.md)). Every screen and
every card call of the seven sets of presses is the American 1.60's: the newer protocol,
the rename before a delete, the one-call format, and the same two settings bytes. What
differs:

| | American 1.10 | American 1.60 |
|---|---|---|
| A program looked for on the card | `osd120.elf` only | `osd170.elf`, then `osdmain.elf` |
| The ROM's files it opens | 73 of them, one for each font, sound, texture and icon, and `TZLIST` | six: the same things gathered into `FNTIMAGE`, `SNDIMAGE`, `TEXIMAGE` and `ICOIMAGE`, with `FONTM` and `TZLIST` |
| Version Information | Console by the drive's name for it, and 1.10 for all three | Browser 1.20, CD Player 1.20, PlayStation Driver 1.10 |
| A save's size | "Size 199 KB" | "199 KB" |
| The clock's first two options | Time Notation, Date Notation | Time Format, Date Format |

It loads `ATAD` and `HDDLOAD` at its start as the 1.60 does, and keeps a play history the
same way ([osdsys.md](osdsys.md)).

**So across the five images there are two programs:** the Japanese 1.00's, with the older
card protocol and no rename; and one that runs from 1.10 to 2.00 with the same screens and
the same card calls, changing in what it's called on the card, how the ROM's files are
gathered, and its wording.

## Open

- The European 2.00 with a later drive's real answers, not zeros.
- What bit 5 of that settings byte is, which the Japanese 1.00 cleared.
- What the Japanese 1.00 does with an `OSBROWS` or `osdsys.elf` on the card.
- What it says at a copy with no room for it, to a card that isn't formatted, or with no
  second card: seen only to change neither card.
- A disc in the drive: how the browser shows it, and what starts it.
- The rest of the settings' blocks: the first block, which was zeros, and the bits and
  bytes no setting here changed.
- The driver's two options: seen, not changed.
- What it does with `osd170.elf` or `osdmain.elf` on the card.
- A PlayStation card, a card of another size, and a save with a damaged `icon.sys`.
