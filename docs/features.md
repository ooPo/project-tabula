# What a BIOS does, and where Tabula is with each

**State, 2026-12-29.** One row for each thing a PlayStation 2's BIOS does for the programs
it starts and the person in front of it. [plan.md](plan.md) has the milestones and the
open list; this is the same ground by feature.

**Held by:** nothing of its own: each row names the check that holds it, and its page
says more.

**This is the one place the state of the whole is kept:** the README and the plan point
here.

**"Done" means done for what's been asked:** by the ten games of the
[census](census.md) and by the probes, each held to a record of what Sony's does. It
doesn't mean everything any program could ask. What nobody has asked for stops with a
line that says what was asked.

| Feature | State | Held by | |
|---|---|---|---|
| The reset and the start | Done | `make check`, `make startstate` | The EE's kernel and the IOP's core are loaded from the image, and a program finds a start state that's written down ([start-state.md](start-state.md)) |
| The EE's kernel: threads, semaphores, interrupts, alarms, the system calls | Done for what's asked | `make test` | Every probe gets the answers on record, most of them measured on a console ([ee-kernel/](ee-kernel/)) |
| How long the kernel's calls take | Close to Sony's | Nothing: timed by hand | Of 27 calls and pairs timed beside BIOS 2.00, four take longer than Sony's, none by more than 6%, and three take about half as long ([ee-kernel/speed.md](ee-kernel/speed.md)) |
| Loading a program: EELOAD, LoadExecPS2, ExecPS2 | Done | `make whole` | A disc's program is loaded as fast as Sony's loads it, or faster ([ee-kernel/loadexec.md](ee-kernel/loadexec.md)) |
| The IOP's core: loading modules, their threads, the libraries they call | Done for what's asked | `make whole` | Every module test passes ([iop/](iop/)) |
| The IOP started again with a game's own modules | Done | `make whole`, `make sony` | Nine of the ten games do it; thirteen module files in the ROM stand where Sony's would ([iop/restart.md](iop/restart.md), [iop/pieces.md](iop/pieces.md)) |
| The link between the two processors: commands and remote calls | Done | `make whole` | |
| The disc drive, and files read from a disc | Done | `make whole` | Games' reads are held to Sony's one by one ([iop/cdrom.md](iop/cdrom.md), [games.md](games.md)) |
| The controllers' port | Done | `make whole` | Games take steps of input through it |
| A module's handlers for exceptions | Done | `make whole`, `make sony` | ([iop/excepman.md](iop/excepman.md)) |
| The memory card: what's there, reading, writing, renaming, deleting, formatting | Done, for an emulator's card | `make whole`, `make sony` | Both of the ROM's protocols. Leaves the cards Sony's leaves, byte for byte but for the seconds in the times and, after some calls, the backup block ([iop/card.md](iop/card.md)) |
| The memory card's authentication (MagicGate) | Never | `make whole`: nothing of it is sent | Tabula has no cryptography of the card's; on a console Sony's own modules keep doing it ([iop/secrman.md](iop/secrman.md)) |
| The first program: starting a disc's program | Done | `make whole` | ([osdsys.md](osdsys.md)) |
| The first program: the play history kept on the card | Done, for an emulator's card | `make whole`, `make sony` | By the rules watched of Sony's; the folder's `icon.sys` is Tabula's own ([osdsys.md](osdsys.md)) |
| The first program: the disc's logo, and the check of the disc | Not built |  | Tabula starts whatever a disc names |
| The first program: the browser of the memory cards, a save deleted or copied, a card formatted | Done, for an emulator's card | `make whole`, `make sony` | Screens of Tabula's own, in plain letters; leaves the cards Sony's leaves but for the seconds in the times ([osdsys.md](osdsys.md#the-screens)) |
| The first program: the console's settings read, handed to a game, and changed | Done | `make whole`, `make sony` | Screen Size, Digital Out, Component Video Out and Language, in the bits Sony's keeps them in ([osdsys.md](osdsys.md#the-settings)) |
| The first program: what version this is | Done | `make whole` | From the ROM's `ROMVER`, in Tabula's own words ([osdsys.md](osdsys.md#the-screens)) |
| The first program: the clock | Done; the time zone is chosen by its minutes, not from a list of places | `make whole`, `make sony` | Shown by the time zone, daylight saving and the formats as Sony's shows it, set with the bytes Sony's sends, and its four options kept in the bits Sony's keeps them in and handed to a game as Sony's hands them ([osdsys.md](osdsys.md#the-screens)) |
| PlayStation discs | Not built |  | Only a PlayStation 2 disc's `BOOT2` is read |
| The DVD player | Not built |  | |
| Sound, network and USB modules | Not built |  | Games bring their own, and none of the ten asks the ROM for one |
| The kernel on a console | Done, for probing | `make handover`; on the console, by hand | 17 probes got the console's own answers on an SCPH-30001 and on an SCPH-70011, with the console's IOP kept; the kernel's way in has been written again since and that one hasn't been on a console ([console.md](console.md)) |
| The IOP's core on a console | Shelved |  | It has run on no console ([history/](history/README.md)) |

## How far the games are held to Sony's

Each of the ten starts and runs for two to twelve minutes on Tabula and under Sony's BIOS
2.00 side by side ([games.md](games.md)), last on 2026-12-29 with the kernel as it is. On all ten every step of input comes on both,
the disc's files are first read in the same order, and the games' modules print the same
lines.

- Where the screen is still, five show the same picture to the pixel, two the same
  screen with a few squares different, and three the same screen with a part of it
  moving.

- Five read their discs the same way but for Sony's own reads when the IOP is started
  again.
- Three show something else after about a minute. That's likely chosen by the time, and
  not shown to be.
- Two make a read twice. One is explained: Tabula's kernel calls are quicker than Sony's.
- Two save, Gran Turismo 4 and Sega Genesis Collection, and what each saves on either
  loads on the other. The second's files are the same byte for byte on both. The other
  eight games' saves haven't been tried.
- None was played through.

## What all of it rests on

- Two consoles for everything measured: an SCPH-70011 with BIOS 2.00, which Tabula is
  held to and whose answers most of the records are, and an SCPH-30001 with BIOS 1.10,
  where everything was first asked.
- BIOS 2.00 in Project Emotion's emulator for the games and for everything watched.
- Ten games: nine NTSC, and one PAL, the European demo of Tekken Tag Tournament, whose
  disc says so. All ten are run under an American BIOS; the PAL one was also run under a
  European BIOS, with Tabula built for Europe, and came out the same ([games.md](games.md)).
