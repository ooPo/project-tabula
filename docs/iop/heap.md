# The heap library: heaplib

The library a module makes a heap of its own with.

**State, 2026-12-13:** written, in the core (`iop/heaplib.c`). `scripts/module-test heap`,
part of `make whole`, gets Sony's 82 lines from Tabula's image. Nine of the census's ten
games call it, from their own thread managers, which keep their records in a heap of its.

**Held by:** `make whole` (`scripts/module-test heap`).

**Watched, not measured:** `tests/modules/heap/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10, and the same under 1.60. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's
public ones (`heaplib.h`). Where a heap keeps things is its own business: what was watched
is what's given, how far apart, and how the sizes move.

## What was watched

- **CreateHeap** (a size, a flag) takes that much of sysmem's memory, in whole blocks of
  256 bytes, and answers the heap, or nothing for a size of 0. 40 bytes of it are the
  heap's own: a heap of 1,024 has 984 free, one of 100 has 56.
- **AllocHeapMemory** gives a piece on 4 bytes, from the top of the heap down. A piece
  costs its size made up to 8 bytes, and 8 more: 100 bytes cost 112, and 1 byte or none
  costs 16. With no room it answers nothing.
- **A heap made with the flag's low bit grows:** with no room, it takes more of sysmem's
  memory, as much as the heap's own size in whole blocks, or more for a piece that needs
  more, and the piece is given. 32 bytes of each such taking are the heap's own.
- **FreeHeapMemory** answers 0; -1 for a piece that's free already, an address that isn't
  a piece's, or nothing; and -4 for a heap that isn't one. A piece of the size just freed
  is given the same place.
- **HeapTotalFreeSize** falls by a piece's whole cost and rises by it again.
- **DeleteHeap** gives all of it back to sysmem.

## Not as Sony's, or not known

- Which free place a piece is given when several have room was watched only as far as the
  above: from the top, and a freed place again.
- Under Sony's, sysmem's free memory fell by 256 bytes more than the heap's takings
  account for, once, in a run of some twenty takings. Taken to be sysmem's own records and
  not the heap's; the test stays under that.
- Calls 11 and 15, which no game of the census makes.
