# The IOP's memory for modules: sysmem

**State, 2026-12-13:** the core lends memory in blocks of 256 bytes, at plain addresses,
from the bottom, from the top or at an address, as Sony's was watched to.
`scripts/module-test memory`, part of `make whole`, gets Sony's 16 lines from Tabula's
image. The heap's service for the EE, the core's own stacks and the modules it loads are
lent the same way.

**Watched, not measured:** `tests/modules/memory/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Names and numbers are PS2SDK's public ones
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

## What Tabula does

`iop/heap.c` keeps what's lent as a list of stretches of blocks, in the order they lie,
up to 256 of them, and nothing in the memory itself. From the bottom the first free
stretch that's big enough is used, from the top the last.

**Not as Sony's, or not known:** how much Sony's keeps for itself, so where the first
block lies and how much is free differ. What an address that isn't on 256 does at way 2
wasn't watched; here it's the block it lies in.
