# CDVDMAN: the disc drive, read

The driver for the disc drive, and the calls a module makes of it to read a disc.

**State, 2026-12-12:** the core has a driver of its own for the disc drive, under the name
and numbers of Sony's CDVDMAN, with the eleven calls that read a disc. The watching module
prints on Tabula's image what it printed under Sony's, all 37 lines
(`scripts/module-test cdvd`, part of `make whole`), and the drive's registers and the DMA's
are read and written the same, in the same order: 639 reads and writes.

**Held by:** `make whole` (`scripts/module-test cdvd`).

**It sends none of the drive's S commands:** not the clock's, not the settings', and none of
MagicGate's. It sends six N commands, the ones below.

**Nothing here was measured on a console** ([modules.md](modules.md) says why). It's
*watched:* `tests/modules/cdvd/module.c`, in Project Emotion's emulator under the console's
own BIOS 1.10 and under 1.60, which gave the same 37 lines
(`tests/modules/cdvd/watched.txt`), and the emulator's log of every read and write of the
drive's registers while it ran (`--trace-io`). Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. The drive that answers is the emulator's,
which Project Emotion holds to a console's drive. The calls' names, numbers and structures
are PS2SDK's public ones (`cdvdman.h`, `libcdvd-common.h`).

**The disc is nobody's.** `scripts/module-test` makes it from `disc.txt`: 600,000 sectors,
more than a CD holds, so the drive takes it for a DVD, with nothing in them but for the few
the watch reads, each of which says which sector it is.

## What was watched

The drive's registers are bytes at 0x1F402000. The ones the driver touches: 0x04, an N
command's number, which starts it; 0x05, read for whether the drive takes a command (the
top two bits read 01) and written with a command's parameters, a byte at a time; 0x06, the
last command's error; 0x08, why the drive interrupts; 0x0A, the status; 0x0F, the disc's
type.

**The calls that only ask:**

- sceCdGetDiskType reads 0x0F, and sceCdStatus 0x0A, each time.
- sceCdGetError reads nothing: it's what the driver kept from the last command's end.
- sceCdDiskReady reads 0x05 and answers 2, ready, or 6. The form that waits reads it twice.
- sceCdSync reads nothing. Asked at once it answers 1 until a command has ended and 0
  after. **It answered 1 before any command was sent.** The form that waits returns 0, and
  **it doesn't sleep:** a thread below the caller, ready to run, hadn't run by its end.

**A command** (sceCdStandby, sceCdStop, sceCdPause, sceCdSeek): 0x05 is read; if the drive
is ready, the parameters are written to 0x05, the command's number to 0x04 and read back,
and the call returns 1 at once. If it isn't ready, nothing is written and the call returns
0: a seek while a read was on its way did. The numbers: standby 2, stop 3, pause 4, and
seek 5 with the sector in four bytes, low first.

**The end of a command** is the drive's interrupt, line 2: 0x06 is read, the error, and
0x08 is read and written back.

**sceCdRead,** in order:

1. Reads the disc's type, 0x0F.
2. Writes 0x80 to 0x06.
3. Sets the DMA's third channel: its control to 0, its address to the caller's buffer,
   its blocks to 16 for each sector of 32 words each, its control to 0x41000200, which is
   read back.
4. Reads 0x05, and writes eleven parameters: the sector and the count, four bytes each, the
   tries, a byte for the speed, and 0.
5. Writes 6 to 0x04, and returns 1.

The read is over at the drive's interrupt. The sectors are in the caller's buffer, and what's
past them is left alone. A read of no sectors is sent as one. A read past the disc's end
is sent too, returns 1 and ends with no error, and what it leaves in the buffer isn't a
sector of the disc's.

**The speed's byte** depends on the disc. The tries are passed as they are.

| Asked for | With a DVD (the disc's type reads 0x14) | With a CD (0x12) |
|---|---|---|
| 0 | 0x03 | 0x05 |
| 1 | 0x83 | 0x85 |
| 2 | 0x01 | 0x01 |
| 3 | 0x02 | 0x02 |
| 4 | 0x03 | 0x03 |
| 5 | 0x03 | 0x04 |
| 10 | 0x40 | 0x40 |
| 6, 11, 20, 255 | 0x83 | 0x85 |

The CD's column was watched on 2026-12-15, under BIOS 1.10 and 1.60, with the same test
and a disc of 330,000 sectors, which the emulator's drive takes for a CD. The command is 6
for both.

**sceCdGetToc** does as a read does, with 0x84 written to 0x06, 129 blocks of 4 words,
2,064 bytes, one parameter of 0, and command 9. It returns 1 with the contents there.

**A second read while one is on its way** returned 0, and after it the form of sceCdSync
that waits never returned: by the registers, the driver had set the DMA up again before it
asked whether the drive was ready. The watch doesn't ask it.

## How Tabula does it

`iop/cdvd.c`: the calls write what Sony's were seen to write, in the same order. Two things
are its own. A read or a contents asked for while a command is on its way returns 0 before
anything is written, so the read on its way ends as it should. And the driver turns the
DMA's third channel on when the core starts, which under Sony's something had done before
the watch began.

## Open

- **A CD's other sector sizes,** 2,328 and 2,340 bytes. The record is of a DVD; a CD was
  watched for the speed's byte alone, above.
- **No disc, and the tray.** The watch always had a disc in.
- sceCdInit, sceCdBreak, sceCdCallback, and the calls that send S commands: the clock, the
  settings, the tray. The streaming calls.
- What an error looks like: every command here ended with none.
- The EE's side, CDVDFSV's remote calls, which a game's library makes.
