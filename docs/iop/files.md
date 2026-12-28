# Files for a program

The IOP's file service: what a program on the EE reaches when it opens, reads, writes,
seeks and closes a file by name.

**State, 2026-12-28:** measured on a console, and built: Tabula's core gives all 34 of
the console's answers.

**Held by:** `make whole` and `make handover` (`scripts/probe file`), against the
console's answers in `tests/results/file.txt`.

*Measured* by `probes/file.c`, first on the SCPH-30001 (BIOS 1.10), 2026-12-12; the
record is the SCPH-70011's (BIOS 2.00) under ps2mcp 2.0.0, and the emulator under Sony's
gives the same. The probe asks through the C library's calls, which PS2SDK passes to the
service, 0x80000001. The file it reads is the ROM's directory, which every image has,
and nothing is written but to a file that can't be: the memory card isn't touched.

## What was found

- **A file the ROM hasn't got is -2, a device there isn't is -19,** a number that isn't
  open is -9 for close, read and seek, and a ROM file opened for writing is -13.
- A second open's number is one more than the first's, and each keeps its own place.
- **A read goes to any address:** 48 bytes read to an odd address are the same bytes,
  with what's before and after left alone. A read of 0 answers 0.
- A read ends at the file's end: 5 bytes of 16 asked for 5 before it, then 0.
- **A seek to anywhere outside the file lands on its end,** before its start as well as
  past it. A way of seeking that isn't 0, 1 or 2 is -22.
- A write to a ROM file returns 0.
- **Closing returns the file's number,** not 0. Closed again it's -9.

## What Tabula does

`iop/files.c`, under "The file service". The files there are the console, for writing,
as 0, 1 and 2; `rom0:`, the image's own files, for reading; `cdrom0:`, the disc's
([cdrom.md](cdrom.md)); a module's own devices ([devices.md](devices.md)); and in the
emulator `host:`, which is the emulator's. A write's first bytes come with the call and
the core fetches the rest from the EE; a read's whole 16s go straight to the EE's memory
and the bytes at either end go back beside the answer, for the program's library to put
in place.

## The terminal: what was watched

*Watched, not measured, 2026-12-28:* `probes/tty.c` under BIOS 2.00 in the emulator, 19
answers in `tests/results/tty.txt`, held by `make whole` and `make handover`. One game
of the census, Okami, opens `tty00:` once.

- **`tty00:` opens,** for writing, for reading and for both, and each open has a number
  of its own. So do `tty:`, `tty0:`, `tty01:` and `tty00:` with a name after it.
- **A write puts its bytes on the IOP's console and answers 0,** not how many it took.
- A read answers 0, and so does a seek to the start or the end.
- Closed, the number answers -9 to a close and to a write.

Tabula's core has it as a file of no bytes (`iop/files.c`), and gives all 19.

## Open

- The terminal on a console: `probes/tty.c` hasn't been asked of one.
- The service's other calls: the directory's, remove, and the rest PS2SDK's library has.
- A write to the console of more than the call carries, on a console.
