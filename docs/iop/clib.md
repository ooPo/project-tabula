# The IOP's C library

The C library a module on the IOP is given: `sysclib`'s functions for memory, text and
numbers, and `stdio`'s `printf`.

**State, 2026-12-28:** the core has `printf` and twenty of `sysclib`'s functions, each
doing what Sony's was watched to do. `scripts/module-test clib` gets Sony's 72 lines from
Tabula's image and `scripts/module-test calls` has the printing among its 99. All ten
games of the census call both libraries, nine of them in a SYSCLIB of their own.

**Held by:** `make whole` (`scripts/module-test clib`, `scripts/module-test calls`).

**Watched, not measured:** `tests/modules/clib/module.c` and `tests/modules/calls/module.c`
in Project Emotion's emulator, under BIOS 2.00. Names and numbers are PS2SDK's public
ones (`sysclib.h`, `stdio.h`). The test makes its calls through pointers, so that the
compiler can't answer any of them itself.

## What was watched

**Printing.** `printf` returns how many characters it made, and `sprintf` does too. The
formats are C's for `%d %u %x %X %s %c`, with a width, `-` and `0`.

**Memory.** `memmove` returns its first argument and is right where the two overlap,
either way; moving nothing changes nothing. `bzero` clears as many bytes as it's asked
and no more.

**Text.**

- `strrchr` gives the last of a character, nothing when there's none, and the text's end
  when asked for the character 0.
- `strtok` passes over the ends before a part, cuts the text at the end after it, and
  goes on from there when it's next called with no text. The ends may be different each
  call. After the last part it gives nothing, and again nothing. A text of only ends
  gives nothing, and one with no end is given whole.

**Numbers, where Sony's isn't C's.** `strtol` and `strtoul` pass over space before a
number, which is the characters 9 to 13 and the space, and then:

- **A `+` isn't taken:** `+7` is 0 and nothing is passed. `strtol` takes one `-`;
  `strtoul` takes none, and stops before it.
- **A base of 0 is 10,** or 16 after `0x` or `0X`: `017` is 17, not 15.
- **A number too big wraps round** and isn't held at the most: `2147483648` is
  -2,147,483,648 by `strtol`, `4294967296` is 0, and `99999999999` is 1,215,752,191.
- With no number there the place it stopped is where it began, but for `-` alone and for
  space, which are passed. `0x` alone is 0 with both characters passed.
- The place where it stopped needn't be asked for.

**Characters.** `_tolower` adds 32 to a capital letter and to nothing else.
`look_ctype_table` gives what a character is, in bits: 1 a capital, 2 a small letter, 4
a digit, 8 space, 0x10 punctuation, 0x20 a control, 0x40 a letter that's a hexadecimal
digit; a space is 0x18.

**Jumps.** `setjmp` returns 0, and what `longjmp` was given when it's jumped back to:
42, -3, **and 0 for 0,** where C's gives 1. A register a function must keep is as it was
when `setjmp` was called.

## What Tabula does

`iop/library.c`, behind the tables in `iop/exports.S`. Written: `printf`; `setjmp`,
`longjmp`, `_tolower`, `look_ctype_table`, `memcmp`, `memcpy`, `memmove`, `memset`,
`bzero`, `sprintf`, `strcat`, `strcmp`, `strcpy`, `strlen`, `strncmp`, `strncpy`,
`strrchr`, `strtok`, `strtol` and `strtoul`. The numbers and the jumps do as above, not
as C's.

**Not written:** the rest of `sysclib`. The census has five of them called under Sony's
in a game's run: `prnt` (18), `strchr` (21), `index` (25), `strstr` (34) and `wmemset`
(41). **Each of those calls is answered by the game's own SYSCLIB,** which nine of the
ten bring in their image of modules with a core of their own ([pieces.md](pieces.md)),
and not by Tabula's (`experiments/2026-12-28/exports`). The tenth, Tekken Tag
Tournament's demo, runs on Tabula's core and calls only what's written.

## Open

- The functions not written: a program that brings no modules of its own and loads one
  that calls them would stop. None of the census does.
- `strcat`, `strcmp`, `memcmp` and the rest that were written from what C's do, and
  never watched where Sony's might differ.
- A format's precision, and the lengths `l` and `h`.
