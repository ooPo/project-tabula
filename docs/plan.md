# Plan

Where the work stands. What Tabula is and its rules are in [design.md](design.md).

## Milestones

Agreed 2026-12-15. An earlier table numbered them differently; the designs in
[history/](history/README.md) use the earlier numbers.

| | What | Done when | State |
|---|---|---|---|
| 0 | The census: what games and probes ask of a BIOS | the extent is written down | Done, 2026-12-07: [census.md](census.md) |
| 1 | The EE's kernel, the loader and the least of an IOP, in the emulator | Project Emotion's hardware suites give the same with no ROM of Sony's | Done, 2026-12-12: 260 of 299 suites as the console, the same ones as under Sony's BIOS |
| 2 | The kernel on a console, for probing | probes run under it on the console and match the record, with ps2mcp brought back after each | Done, 2026-12-14: [console.md](console.md) |
| 3 | The IOP's core in the emulator | every module test passes, and games start with nothing of Sony's | Done, 2026-12-13: the ten games of the census all start |
| 4 | Games in the emulator | the census's ten games run as they do under Sony's BIOS, held to it by their steps of input, their modules' lines and their pictures | Done, 2026-12-28, Naomi's decision: all ten run so for two to twelve minutes beside BIOS 2.00 ([games.md](games.md)): the steps come, the modules' lines are the same, and the pictures are the same screen where they're still, which Naomi took as met on 2026-12-28 with three games' pictures having a part that moves, and Gran Turismo 4's a fourth since 2026-12-30. None is played through |
| 5 | The documentation complete for what 0 to 4 touched | every interface used has its page and its record | Done, 2026-12-28, Naomi's decision: the census, made again under BIOS 2.00, was held to the pages, the records and Tabula's tables ([below](#the-documentation-against-the-census-milestone-5)). Left open on their pages: memory pools, which no game here asks of Tabula; the two newest probes on a console; and 60 exports called from inside files of five discs, where the check can't see |

## After the first six

Agreed 2026-12-31, in this order.

| | What | Done when | State |
|---|---|---|---|
| 6 | **The kernel made simple** | the kernel knows nothing of ps2mcp's protocol, a kernel handed a console takes the same paths as the one timed in the emulator, and every check passes | Done, 2026-12-31. Out of the tree: the IOP's hand-over, shelved since 2026-12-15; the kernel's watch on ps2mcp's flags and its reboot call; the trace and the stage colours, with the two builds that had them. `PLAIN.ELF` is the one hand-over for a console, and a kernel stopped there still blinks its colour ([console.md](console.md)). The link's sending, timed for the first time, was longer than Sony's and is shorter ([speed.md](ee-kernel/speed.md)); the way-in page has nothing open. Held by every check and the ten games, and rehearsed through ps2mcp in the emulator. **Not yet on a console** |
| 7 | **A console's word on what's only watched** | each watched probe has a measured record or a written reason it can't be asked, `alarm` and `execkeep` are 2.00's records, and the kernel as it is now has been handed an SCPH-70011 | Done, 2026-12-31, but for `execkeep`, which can't be asked of a console under either kernel and stays the first console's. Twelve probes went to the SCPH-70011 under Sony's kernel, and what isn't asked has its reason on [console.md](console.md#what-a-console-isnt-asked-and-why) |
| 8 | **A second emulator** | the image boots and starts one of the census's games in an emulator that isn't Project Emotion, with each difference written down as Tabula's fault, that emulator's or Project Emotion's | Done, 2026-12-31: in PCSX2 the image boots to its first screen and two games start on it, with one fault of Tabula's found and mended ([second-emulator.md](second-emulator.md)). It judges Tabula and nothing else; nothing of the other's code is read |

Left off, by the same agreement: the alarm's last 3% (on [speed.md](ee-kernel/speed.md)'s
open list), memory pools, and the 60 exports the census can't see into.

**The watch went** (decided and done 2026-12-31). The kernel's watch on ps2mcp's flags
([console.md](console.md)) and its reboot call ([reboot.md](history/reboot.md)) were
there to bring ps2mcp's loader back from a program that couldn't be asked. ps2mcp 2.0
does that itself, and was tried under Tabula's kernel in the emulator with the watch and
without (`experiments/2026-12-31/nowatch`, watched under BIOS 2.00):

| A program that | With the watch | Without |
|---|---|---|
| spins, or sleeps for ever | stopped; a `reset` gives the loader in 5 s, Tabula's kernel still under it | the same |
| exits by itself | the loader again, Tabula's kernel under it | the same |
| starts itself again (`exec`) | as the first row | `stop` isn't taken; a `reset` starts the console from its ROM, by ps2mcp's module on the IOP |
| takes the kernel's vectors | a `reset` starts the console from its ROM | the same |
| nothing running, `reboot` asked | the ROM starts | the same |

So in the emulator the one thing lost is the loader back under the same kernel after a
program that started itself again: the console goes through its ROM, and Tabula's kernel
is handed it again.

**On a console it's likely the button,** which that table can't show and which was seen
too late to weigh, the day the watch went. ps2mcp's module gets the EE back by writing
over its vectors in memory; a console's EE runs them from its instruction cache, and on
2026-12-26 an SCPH-70011 under Sony's kernel never reached what was written after `exec`
([console.md](console.md)). The emulator has no such cache. Naomi kept the removal all
the same, 2026-12-31: **`exec` and `execkeep` aren't run on a console,** under either
kernel, and their records stay as they are, `exec`'s watched under Sony's 2.00 and
measured under Tabula's kernel there on 2026-12-29.

Not shown either: ps2mcp answering after the ROM, which the emulator, with no memory
card, doesn't do, and which an SCPH-70011 did on 2026-12-26; and a kernel stopped with
interrupts off, which needs the button either way.

## Toward BIOS 2.00

**Decided 2026-12-26:** Tabula is held to BIOS 2.00, the SCPH-70011's, and no longer to
1.10. That console has no modchip, starts ps2mcp from its memory card, and can be asked;
the SCPH-30001 can't be asked cleanly. The records and watched lines made under 1.10 and
1.60 stand as they are until each is made again, and say which BIOS gave them.

**How far apart the two are,** as found that day. In Project Emotion's emulator, with
Sony's 2.00 image where each check takes Sony's BIOS:

| What | Under 2.00 |
|---|---|
| The 21 kernel probes under Sony's own kernel | The counts 1.10 gives, but for as-started values |
| `make handover`'s 24 probes, Tabula's kernel handed the EE | All pass |
| The 22 module tests watched on Sony's own IOP | The lines kept from 1.10, every one |
| `scripts/pieces-test` | Passed |
| `scripts/card-test` | 755 of 757 pages, 126 of 126 lines |
| `tests/history/watch.py --check` | 38 of 38 lines |
| `scripts/save-test` | Each save loads on both |
| `scripts/game-test` for `sonic` and `ttt` | The same by steps and modules |
| `scripts/screens-test` | All but one of its checks, and that one the check's own (2 below) |

And on the SCPH-70011 itself ([console.md](console.md)): Tabula's kernel took the EE from
Sony's 2.00 and gave seventeen probes the answers it gave on the SCPH-30001, and Sony's
2.00 kernel gave seventeen records, which `make test` passes against, and six more since.

**What's to do,** in the order it'd be taken:

| | What | Held by | State |
|---|---|---|---|
| 1 | **The card's file attributes.** Sony's 2.00 writes a file's with one more bit set, 0x8497 where 1.10 writes 0x8417, and the folder's page with it | `scripts/card-test`, whose records are 2.00's now | Done, 2026-12-26: the newer protocol keeps the bit when a mode is set ([iop/card.md](iop/card.md)) |
| 2 | **The clock's Time Zone.** Beside 2.00 the check left four bytes of the settings other than Sony's | `scripts/screens-test --bios` with the 2.00 image | Done, 2026-12-26: it was the check's, not Tabula's. Sony's list of places differs between 1.60 and 2.00, so one press there isn't the same zone; the check now walks Tabula to the minutes Sony's left ([osdsys.md](osdsys.md)) |
| 3 | **Two alarms set.** The SCPH-70011 gave one call where the SCPH-30001 gave two | `scripts/probe alarm`, `probes/alarmorder.c` | Left, 2026-12-26: it's the library's alarm code on that console and not the kernel's, a second probe doesn't show it there or in the emulator, and Tabula's own alarms aren't touched by it. `alarm`'s record stays the first console's ([ee-kernel/alarms.md](ee-kernel/alarms.md)) |
| 4 | **The version Tabula says it is** ([romver.md](romver.md)) | `scripts/screens-test`, `scripts/game-test` | Done, 2026-12-26: `0200AC` and the source's date, Naomi's decision |
| 5 | **The records and the watched lines made again under 2.00,** and the checks' own BIOS moved to it | `make sony`, `make whole`, `make handover` | Done, 2026-12-26. Six more probe records are the SCPH-70011's; the watched records are 2.00's, the same lines as 1.10's but for the boot's, where 2.00 hands a program other settings' bits and keeps a disc's program from setting the clock ([osdsys.md](osdsys.md)). `make sony` ran the screens beside 1.10 too until 2026-12-27 |
| 6 | **`exec`, `execkeep` and `deci2`** aren't for a console under Sony's kernel: the first two cost its button. `deci2`'s and `exec`'s records are watched under 2.00 in the emulator, `exec`'s since 2026-12-26 for the Status 2.00 starts a program with ([ee-kernel/exec.md](ee-kernel/exec.md)); `execkeep`'s stays the SCPH-30001's | [console.md](console.md) | Stays |

What these don't show: the two games are held by their steps and modules, which wouldn't
show a small difference; and but for the probes all of it is the emulator's account of
Sony's 2.00, not the console's.

## What's checked, and how

| Command | What it holds |
|---|---|
| `make check` | The image boots in the emulator |
| `make test` | The kernel gives 35 probes the answers on record: 27 measured on a console, five watched, three of choices of Tabula's own |
| `make whole` | The same probes with the IOP's core under them, and the IOP's tests: the module tests, the disc, the start from the reset, a restart with an image, LoadExecPS2 |
| `make handover` | The probes under Sony's BIOS 2.00 with Tabula's kernel handed the EE, as on a console |
| `make startstate` | The start state |
| `scripts/game-test <game>` | A game on Tabula and under Sony's BIOS, side by side |
| `make sony` | Everything that needs a BIOS of Sony's, in one go: the pieces each standing in for Sony's module, the card's and the history's records made again, a save loaded on both, two games side by side. Its result and date are kept in `tests/sony-checked.txt` |
| `scripts/doc-check`, in `make check` | The pages against the tree: links, files and targets named, counts of records, and each page's opening ([README.md](README.md)) |

**How long they take.** `make sony`'s checks run at once, and each run of the emulator is
kept under everything it was given (`scripts/kept-run`): the emulator, the BIOS or
Tabula's image, the test's programs, cards and presses. A run is made again only when one
of those has changed. So the half of each check that runs under Sony's BIOS, which is the
slow half, is made once and then only after a change to the emulator or the test; a
change to Tabula makes Tabula's half again. While working on one thing,
`scripts/sony-check --only <text>` runs the checks whose names hold the text, and keeps no
result: every check is run once before a batch is pushed. `KEPT_RUNS=0` runs everything
afresh.

As measured on 2026-12-26, on sixteen processors: `make check` 1 s, `make test` 9 s,
`make handover` 28 s, `make startstate` 2 s, and `make whole` about a minute with its runs kept and about five after a change
to Tabula's image, which makes its half of every run again. A probe's run ends at its last
line; `make whole`'s seven longest checks run at once (`scripts/whole-check`, which takes
names to run a few); a run asked for twice at once is made once. So while working, the
check a change touches is run by itself, and the whole set once before a batch.

`make whole` includes the card's module and the play history. All run in Project Emotion's emulator. Nothing here runs on a console by itself: each try
there is asked for ([console.md](console.md)).

## The documentation against the census (milestone 5)

*Audited, 2026-12-28:* every row of [census.md](census.md), which is what the ten games
and the probes ask of a BIOS, was looked for on a page and in a probe or a module's test;
and every probe and test was looked for on a page. What a game asks and Tabula hasn't
got would have shown in the games' runs, and doesn't. The census was made again under
BIOS 2.00 afterwards, the same day: it had been counted under 1.60, though it said 1.10,
and beside that one 2.00's has the same 70 system calls, one export fewer of 503, and
the same files, with a later drive module in the ROM.

**Each export a game's module calls was then held to Tabula's tables**
(`experiments/2026-12-28/exports`): 4,179 rows of calls, taken by library and number whatever the version. Nine games
bring a core of their own and take Tabula's pieces for the rest; one runs on Tabula's
core. **No export that Tabula would answer is unwritten:** 306 are answered by a module
of the game's own disc, 58 by the core and 36 by the pieces, all written, and the
security piece's three. The 60 left are of eight libraries in five games whose callers
are kept inside another file of the disc, where neither they nor what answers them can
be found: sound, the card, SIO2MAN and USB among them. In those five games' runs on Tabula
no module wanted a function that isn't written ([games.md](games.md)).

*Written since, 2026-12-28:* [iop/boxes.md](iop/boxes.md), [iop/clib.md](iop/clib.md)
and [iop/files.md](iop/files.md), which the file service had only in the history; a
module's calls to the EE on [iop/sifcmd.md](iop/sifcmd.md); and LOADCORE's list, a
module loading another and one loaded from memory on [iop/modules.md](iop/modules.md).
GetOsdConfigParam2 was on [ee-kernel/start.md](ee-kernel/start.md) by its number, with
a record in `tests/boot`, and is named there now. The numbers programs replace are the
census's own table, which [ee-kernel/setsyscall.md](ee-kernel/setsyscall.md) points to.

**Nothing watched, and said so under a page's "Open":** memory pools (`thfpool`,
`thvpool`), which one game calls in a thread manager of its own, on
[iop/threads.md](iop/threads.md).

**Given records since, 2026-12-28:** the terminal, `tty00:` (`probes/tty.c`, on
[iop/files.md](iop/files.md)), which Tabula's core hadn't got and has now; and the forms
for a handler of the interrupts' and channels' calls and of ReferThreadStatus
(`probes/iforms.c`, on [ee-kernel/interrupts.md](ee-kernel/interrupts.md)), which
Tabula's kernel answered as Sony's already. On 2026-12-29 the second was given
iWakeupThread of a thread that isn't asleep and iCancelWakeupThread, which Tabula's
kernel hadn't got and has now ([ee-kernel/threads.md](ee-kernel/threads.md)). Both are
watched under BIOS 2.00 in the emulator and not yet asked of a console.

**Not Tabula's to document:** the libraries games bring themselves and call (sound,
network, USB, their own card and pad drivers), fifteen of the census's.

## Open

**What's open is on each page, under its own "Open", and nowhere else.** This is the way
to them, with what each is about. `scripts/doc-check` holds that every page with such a
list is here.

**Games:**

- [games.md](games.md#open): where each game first parts from Sony's and why, saves, more
  PAL games.
- [second-emulator.md](second-emulator.md#open): the other eight games in PCSX2, and a check that holds it.
- [osdsys.md](osdsys.md#open): the logo, and what isn't known of the play history.
- [osdsys-screens.md](osdsys-screens.md#open): what of Sony's screens isn't watched yet.
- [iop/card.md](iop/card.md#open): a console's card, the backup block's order, cards of other sizes.
- [iop/pieces.md](iop/pieces.md): SIFINIT, Sony's REBOOT, the pieces on a console.
- [features.md](features.md): what a BIOS does that isn't built at all.

**The kernel:**

- [ee-kernel/calls.md](ee-kernel/calls.md#open): every call number and the two of
  Sony's left out. The aim is every one that can be watched safely.
- [ee-kernel/kernel.md](ee-kernel/kernel.md#not-there-yet) and
  [ee-kernel/speed.md](ee-kernel/speed.md#open): the forms for a handler that aren't
  written, and what hasn't been timed.
- Each family of calls has what wasn't asked of the console:
  [threads](ee-kernel/threads.md#open), [semaphores](ee-kernel/semaphores.md#open),
  [interrupts](ee-kernel/interrupts.md#open), [alarms](ee-kernel/alarms.md#open),
  [SetSyscall](ee-kernel/setsyscall.md#open), [ExecPS2](ee-kernel/exec.md#open),
  [LoadExecPS2](ee-kernel/loadexec.md#open), [the display](ee-kernel/display.md#open),
  [the link](ee-kernel/sif.md#open), [a program's start](ee-kernel/start.md#open),
  [its exception handlers](ee-kernel/vhandlers.md#open),
  [nine small calls](ee-kernel/small.md#open),
  [the hardware as left](ee-kernel/hardware.md#open) and
  [the GS's first page](ee-kernel/gs-page.md#open).
- [ee-kernel/way-in.md](ee-kernel/way-in.md#open): a design to agree, for what a call
  promises and how the calls are sorted.

**The IOP's core:**

- [iop/modules.md](iop/modules.md#open), [iop/threads.md](iop/threads.md#open),
  [iop/boxes.md](iop/boxes.md#open), [iop/clib.md](iop/clib.md#open),
  [iop/files.md](iop/files.md#open),
  [iop/sifcmd.md](iop/sifcmd.md#open), [iop/sio2man.md](iop/sio2man.md#open) and
  [iop/cdvdman.md](iop/cdvdman.md#open): what no module has asked yet.

**On a console:**

- [console.md](console.md#open): a probe never measured, one that stopped once, other
  consoles.
- [start-state.md](start-state.md#open): the reset on real hardware, and what each loader
  leaves.
- [romver.md](romver.md#open): what programs do with the version.

**Shelved with the console's IOP** ([history/](history/README.md)): the IOP's
instruction cache at a hand-over, a game's restart of the IOP watched on a console, and
the decisions those designs left with Naomi.
