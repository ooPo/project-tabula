# The vertical blank's library: vblank

How a module has a function called at each vertical blank.

**State, 2026-12-13:** a module can have a function called at the start of the blank or at
its end, and wait for either. `scripts/module-test vblank`, part of `make whole`, gets
Sony's 22 lines from Tabula's image. A game's pad manager asks for it.

**Held by:** `make whole` (`scripts/module-test vblank`).

**Watched, not measured:** `tests/modules/vblank/module.c` in Project Emotion's emulator,
under the console's own BIOS 1.10. Made again under BIOS 2.00, 2026-12-26, it gave the same lines, and they're the record. Names and numbers are PS2SDK's public ones (`vblank.h`).

## What was watched

- **RegisterVblankHandler** (which, a priority, a function, a word for it) answers 0, and
  -104 for a function that's registered there already. **Which is the start for 0 and the
  end for anything else:** a function registered with 2 was called at the end.
- The function is called about sixty times a second, with its word, in an interrupt. The
  end came under three thousandths of a second after its start.
- **Two at the start are called in the order of their priorities, the lower number first,**
  whichever was registered first.
- **A function that answers 0 is taken off:** it ran once more and not again, and releasing
  it after answered -105. The one after it went on being called.
- **ReleaseVblankHandler** answers 0, and -105 for one that isn't there.
- **The waits** answer nothing. From one start to the next took 15 to 18 thousandths of a
  second; from a start to the end under 3. Just after a start, the wait for the blank
  came back at once and the wait for no blank in under 3.

## What Tabula does

`iop/vblank.c`. The start has interrupt line 0 and the end line 11, each with a handler of
the core's that calls the registered functions in order and then sets a bit of an event
flag that the waits wait on.

**As a module of its own** ([pieces.md](pieces.md)) its start also sets bit 0x200 of the
system's flag (GetSystemStatusFlag). That was watched by its absence: inside Sony's BIOS
with Sony's VBLANK away, the flag read 0x908 where it reads 0xB08.

**Not as Sony's, or not known:** two functions of one priority are called in the order
they were registered, which wasn't watched. Eight can be registered for each.
