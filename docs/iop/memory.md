# The IOP's memory for modules: sysmem

The memory the IOP lends modules, in blocks.

**State, 2026-12-13:** the core lends memory in blocks of 256 bytes, at plain addresses,
from the bottom, from the top or at an address, as Sony's was watched to.
`scripts/module-test memory`, part of `make whole`, gets Sony's 20 lines from Tabula's
image. The heap's service for the EE, the core's own stacks and the modules it loads are
lent the same way.

**Held by:** `make whole` (`scripts/module-test memory`).

**Watched, not measured:** `tests/modules/memory/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's public ones
(`sysmem.h`).

## What was watched

- **Addresses are plain ones,** under 0x80000000: the memory a module is lent, the
  module's own code and its stack. Not the kernel's 0x80000000 and up.
- **AllocSysMemory from the bottom** (0) answers an address on 256 bytes. Asked for 100
  bytes and then 0x300, the second lay 256 above the first, and free memory was less by
  1024: **what's asked for is rounded up to 256, and nothing is kept between blocks.**
- **From the top** (1) the address is above those, on 256, and the next is 256 below it.
- **At an address** (2) that's free it answers that address, and 0 for one that's taken.
- **0** for no bytes, for more than there is, and for a way that isn't 0, 1 or 2.
- **FreeSysMemory** answers 0, and -1 a second time, for an address inside a block, and
  for 0. A block freed is given again to the next that asks for its size.
- With all given back, free memory is what it was.
- **QueryBlockTopAddress (9) and QueryBlockSize (10)** say which block an address is in.
  For one that's lent, the block's start and its size, from any address inside it. For
  one in free memory, the free stretch's start and size, **each with its top bit set.**
  For an address past the end of memory, or one in the kernel's form, 0xFFFFFFFF from
  both.
- **Kprintf (14),** the kernel's own printing, with nothing set by KprintfSet (15) to
  take it: no line came on the console the emulator shows, and it answered 0, under BIOS
  1.10 and 1.60. Four of the census's games have modules that call the ROM's. Tabula's prints
  nothing and answers 0, and its KprintfSet keeps nothing.
- **As LOADCORE starts** (`scripts/core-watch --case LOADCORE`, both BIOSes), SYSMEM's
  library has sixteen calls at version 1.1. Of 2 MB, one block is taken, from 0 to
  0x1500, and all the rest is one free stretch, 0x1FEA00 bytes from 0x1600: LOADCORE's own
  memory isn't taken for it. The 256 bytes between aren't in either.

## What Tabula does

`iop/heap.c` keeps what's lent as a list of stretches of blocks, in the order they lie,
up to 256 of them, and nothing in the memory itself. From the bottom the first free
stretch that's big enough is used, from the top the last.

**SYSMEM as a module file** (`iop/modules/sysmem.c`, [pieces.md](pieces.md)) is the same
`iop/heap.c` with all of memory to lend from 0, for a game whose image has LOADCORE and no
SYSMEM. Its start takes what it lies in itself, from 0 to the end of its own file's
memory, and answers that end, which is where the starter puts LOADCORE. Calls 11 to 13,
which PS2SDK's header has no names for, stop the IOP with a line; none came in any run,
and the census has no game that asks.

**Not as Sony's, or not known:** how much Sony's keeps for itself, so where the first
block lies and how much is free differ. What an address that isn't on 256 does at way 2
wasn't watched; here it's the block it lies in.
