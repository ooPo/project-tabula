# SetSyscall: a program's own function under a system call's number

What Sony's kernel does when a program gives it a function for a number. PS2SDK's start-up
code does this in every program, so Tabula's kernel has to take it before anything of
PS2SDK's runs on it ([census.md](../census.md) has the numbers replaced).

**State, 2026-12-07:** measured on the console, and built: Tabula's kernel gives the answers
on record.

**Held by:** `make test` (`scripts/probe setsyscall --tabula`), against the console's
answers in `tests/results/`.

*Measured, 2026-12-07,* on an SCPH-30001 (BIOS 1.10) under ps2mcp, by `probes/setsyscall.c`,
whose 22 answers are the record in `tests/results/setsyscall.txt`. Project Emotion's emulator
running BIOS 1.60 gives all 22. `scripts/probe setsyscall` runs it again. **Since 2026-12-26 the record is the SCPH-70011's** (BIOS 2.00) under ps2mcp 2.0.0, which gave the same answers. The probe replaces
253 and 254 and doesn't put them back, so it's a probe that changes the console until its
next reset.

SetSyscall is 0x74: the number in `$a0` and the function in `$a1`.

## What was found

- **SetSyscall returns nothing of its own:** `$v0` comes back as it went in. After a call
  that returned 0x1234 it "returned" 0x1234, and in a build that printed between calls it
  returned what the print had.
- **The function is called as a C function is.** It gets the caller's `$a0` to `$a3` as they
  were, returns with `jr $ra`, and what it leaves in `$v0` is what the caller's `syscall`
  returns.
- **It's called in kernel mode, on a stack of the kernel's,** and returns into the kernel.
  Of Status's low bits and EIE (0x1001F) it sees 0x10000: kernel mode, EXL clear, IE clear,
  EIE set.
- **The negative form of the number reaches the same function,** with different Status
  bits: 0x10013, the user-mode bits, EXL and IE set, as the exception left them. So the
  form made with interrupts off is the same call without the kernel's change of Status
  around it.
- Replacing one number leaves the others, and a number can be replaced again.

## What Tabula does

All of the above, in `ee/syscall.c`: `scripts/probe setsyscall --tabula` asks Tabula's kernel the
same questions, and it gives the console's answers but for the numbers that depend on what
ran before. [kernel.md](kernel.md) has how the kernel is built and what in it was chosen
without a console's answer.

## Open

- Which numbers can be replaced: the table's extent, and what SetSyscall does past it. A
  game here replaces 300.
- What the other registers hold in the function, `$v1` and `$gp` among them, and which the
  function may change.
- What the numbers nothing has replaced do when called.
