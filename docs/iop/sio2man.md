# SIO2MAN: the port the pads and the cards are on

The driver for the port the controllers and the memory cards are on.

**State, 2026-12-27:** the core has a driver of its own for SIO2, under the name and
numbers of Sony's SIO2MAN: taking the port for a pad's transfer, the transfer, by the
port's own bytes or by DMA, and the calls that read the port's registers. The watching
module prints on Tabula's image what it printed under Sony's, all 51 lines
(`scripts/module-test sio2`, part of `make whole`), and the port's registers are read and
written the same, in the same order.

**Held by:** `make whole` (`scripts/module-test sio2`).

**It carries bytes and nothing more.** What the bytes mean belongs to whoever sends them: a
pad's driver, or a card's. Nothing here is a card's or MagicGate's.

**Nothing here was measured on a console** ([modules.md](modules.md) says why). It's
*watched:* `tests/modules/sio2/module.c`, in Project Emotion's emulator under the console's
own BIOS 1.10 and under 1.60, which gave the same first 35 lines, and under 2.00, whose 51
are the record (`tests/modules/sio2/watched.txt`), and the emulator's log of every read and write of the
port's registers while it ran (`--trace-io`). The pad that answers is the emulator's, which
Project Emotion holds to a console's pad; the port's settings are the ones it measured a
console's pad driver to use, 0xFFC00505 and 0x00020014. The calls' names, numbers and the
transfer's structure are PS2SDK's public ones (`sio2man.h`).

## What was watched

**Loading it.** A program asks for `rom0:SIO2MAN` to be loaded, and gets a module's number;
asking again gets one too. The first load writes 0x3BC to the port's control register, at
0x1F808268, and the second writes nothing. *Watched, 2026-12-27,* under BIOS 2.00: the
first load then lets the port's two DMA channels through, 11 and 12, in four steps, each a
read of 0x1F801570 and a write: bit 18 cleared, bit 22 cleared, bit 19 set, bit 23 set.

**A transfer** is given the settings of all four ports, sixteen commands, the bytes to
send and a place for the bytes that come back. This is what the driver does with it, in
order:

1. Reads the control register and writes it back, 0x3BC.
2. Writes each port's two settings, at 0x1F808240 and 0x1F808244 and every 8 after.
3. Writes all sixteen commands, at 0x1F808200 and every 4 after, the empty ones as 0.
4. Writes the bytes to send, one at a time, to 0x1F808260.
5. Reads the control register and writes it with its lowest bit set, 0x3BD: the start.
6. The port's interrupt comes, line 17. What's up in 0x1F808280 is read and written back.
7. Reads the three status registers, 0x1F80826C, 0x1F808270 and 0x1F808274, into the
   transfer's structure.
8. Reads the bytes that came back, one at a time, from 0x1F808264: as many as the transfer
   asked for, and what's past them in the caller's memory is left alone.

`sio2_transfer` returns 1. A transfer of two commands is one transfer: both commands
written, the bytes of both sent one after the other, and the bytes of both read back.

**A transfer by DMA** (*watched, 2026-12-27,* under BIOS 2.00) is given, for each way, a
place, a size of block in words and a count of blocks: each command's bytes are at the
start of a block going out, and its reply is at the start of the same block coming back.
A memory card's driver sends so, in blocks of 36 words. After the commands are written
(step 3), and in step 4's place when no bytes go by the port:

- Channel 11, out to the device: the place to 0x1F801540, the count at bit 16 with the
  size under it to 0x1F801544, then 0x201 to 0x1F801548, which is read back and written
  again with bit 24 set.
- Channel 12, back from it: the same at 0x1F801550, 0x1F801554 and 0x1F801558, with
  0x40000200.

Then the start, the interrupt and the status as before. Three blocks of 8 words to a pad
gave the pad's answer at the start of each, and left what's past the blocks alone.

**The registers' calls** read the registers as they stand: the control register reads
0x3BC, and the settings and the commands of the last transfer stay there after it.

**Who waits for whom:**

- `sio2_pad_transfer_init` takes the port. A second thread that asks while the first has
  it waits (state 4; the kind of wait was an event flag's, which is Sony's own business).
- **The port isn't free the moment a transfer is made.** A thread at priority 8 that made
  a transfer went on, and a thread above it that was waiting for the port got it only
  when the first slept.
- **The driver's own work ranks as a thread at priority 10:** a thread at 9 went on after
  its transfer before a waiting thread above it had the port, and one at 10, 11, 12, 40 or
  120 didn't: the waiting thread had the port first.

## How Tabula does it

`iop/sio2.c`. The driver has a thread at priority 10. `sio2_transfer` hands the transfer to
that thread and waits; the thread does the eight steps, sleeping at the sixth until the
interrupt wakes it, wakes the asker, and only then lets the port go and wakes whoever waits
for it. That order is what gives the ranks above.

The driver's waits aren't sleeps: the core has a wait of its own (`core_wait`, `core_wake`
in `iop/thread.c`), so a wakeup a module sends one of its threads is never used up inside
the driver. A thread in one reads as waiting for an event flag.

The driver is in the core, not a file of the ROM. Asking for `rom0:SIO2MAN` to be loaded
starts it, once, and is answered with a module's number. Its calls are there whether it was
asked for or not, and the first that needs the driver starts it.

## Open

- `sio2_mc_transfer_init`, and the calls that write a register or send and take one byte.
- What a transfer does when the port never answers: Sony's waits for the interrupt, and so
  does Tabula's, for ever.
- A later ROM's XSIO2MAN, which has other numbers.
- **How long a transfer takes** isn't the driver's: it's the port's and the pad's, and
  Project Emotion's suites of the pad hold the emulator's to a console's.
