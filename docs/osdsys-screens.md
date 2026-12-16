# OSDSYS: the screens Sony's shows with no disc

What Sony's first program shows when there's no disc to start, and what each screen asks
of the memory card, the drive and the ROM. Tabula's first program has none of these
screens ([osdsys.md](osdsys.md)); this is the watch that comes before any is written.

**State, 2026-12-16:** watched under Sony's BIOS 1.60 only. Nothing of it is built.

**Held by:** nothing. It was watched by hand, from pictures, and no check repeats it.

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

## What the settings ask of the drive

- **Changing Screen Size from 4:3 to Full** wrote the settings back at once: the S calls
  0x0E, 0x11 and 0x0F, where the start's read was 0x0E, 0x10, 0x0F. In the emulator's
  file of the console's settings two bytes changed: one from 0x30 to 0x32, and one
  fifteen bytes on from 0xE0 to 0xE2, by the same 2, so likely a sum.
- **Setting the clock** is the S call 0x02. The emulator's clock doesn't take a set, so
  the screen showed the old date again afterwards.

## Open

- The same under BIOS 1.10, the console's, which doesn't get this far in the emulator
  with these settings; and under the European and Japanese images.
- A second card: what Copy asks.
- A disc in the drive: how the browser shows it, and what starts it.
- What the settings' block holds, bit by bit: only Screen Size was changed.
- The four clock options, the language, and the driver's two options: seen, not changed.
- What it does with `osd170.elf` or `osdmain.elf` on the card.
- A PlayStation card, a card of another size, and a save with a damaged `icon.sys`.
- What Tabula's own screens should look like: a decision not made.
