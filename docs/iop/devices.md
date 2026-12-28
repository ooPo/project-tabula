# Devices a module adds

A module's own device for files, as `host:` or a driver's, and the calls that reach it.

**State, 2026-12-13:** a module can add a device to the core's files and take it off
(ioman's AddDrv and DelDrv), and open, read, write, seek and close go to its functions.
`scripts/module-test device`, part of `make whole`, gets Sony's 42 lines from Tabula's
image. This is what lets a game's own CDVDMAN bring its `cdrom:`.

**Held by:** `make whole` (`scripts/module-test device`).

**Watched, not measured:** `tests/modules/device/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10, and the same under 1.60. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. The layouts are PS2SDK's
public ones (`ioman.h`): a device is a name, a type, a version, a description and its
functions; each open file has a note with how it was opened, a unit, its device, and a
word that's the device's to keep.

## What was watched

- **AddDrv** calls the device's `init` with the device. If that answers under 0, AddDrv
  answers -1 and the device isn't added. Otherwise 0. **Added again it's added again:**
  `init` is called a second time, and after one DelDrv the name still opens.
- **A path** is the device's name, digits or none, a colon, and the rest. `open` is given
  the note, **the rest of the path after the colon, untouched,** and the flags; the note
  has the flags as its mode and **the digits as its unit:** `watched3:` gave 3,
  `watched12:` 12, `watched:` 0. The name in capitals, or with no colon, answers -19.
- **The device's word in the note is left** from the last file that had the number.
- **open** answers the lowest free number from 2. **If the device's `open` answers under
  0, that's the answer** and the number stays free.
- **read, write and lseek** pass the caller's arguments on and answer what the device's
  function does, whatever it is.
- **close** calls the device's, and **answers the file's number,** not what the device's
  answered. A read of the number after answers -9.
- **DelDrv** calls `deinit` and answers 0, and -1 for a name that isn't there. **A file
  open on the device stays open:** its read still went to the device's function.

## What Tabula does

`iop/files.c` keeps up to 16 devices. A path is tried against them first, the last added
first, and then against the core's own `rom0:`, `cdrom0:` and `host:`: so a module's
`cdrom` takes the place of the core's.

**Not as Sony's, or not known:** which of two devices of one name Sony's finds wasn't
watched. The rest of ioman's calls (ioctl, the directory's, format) aren't passed on yet.
A read of a closed number that was a disc's file of the core's own answers 0, as the
watch of the disc had it ([cdrom.md](cdrom.md)), and of any other -9; why Sony's differ
isn't known.
