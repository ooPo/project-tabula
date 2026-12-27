#!/usr/bin/env python3
"""Runs time.c under Sony's BIOS and on Tabula's image, on a formatted card and on one with
its first 5,000 clusters taken, and prints what each said with what was sent to the card:
the transfers started, and the commands and bytes they were set up with (SIO2's registers in
the emulator's trace). Emulator only: what it printed is in results.txt."""
import collections
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "scripts"), str(ROOT / "tests/card")]
import cards  # noqa: E402
import shared  # noqa: E402

out = ROOT / "build/cardtime"
out.mkdir(parents=True, exist_ok=True)
subprocess.run([ROOT / "scripts/ps2dev", "sh", "-c",
                "mips64r5900el-ps2-elf-gcc -O2 -G0 -Wall -D_EE -I$PS2SDK/ee/include -I$PS2SDK/common/include "
                "-T$PS2SDK/ee/startup/linkfile -L$PS2SDK/ee/lib -Wl,-zmax-page-size=128 "
                "experiments/2026-12-27/cardtime/time.c -o build/cardtime/time.elf -lmc -lkernel"], cwd=ROOT, check=True)
formatted = (shared.EMOTION / "build/bench/formatted.ps2").read_bytes()
for bios in (shared.held(), ROOT / "build/tabula.bin"):
    for name, card in (("formatted", formatted), ("5,000 taken", cards.taken(formatted, range(1, 5001)))):
        slot = out / "card.ps2"
        slot.write_bytes(card)
        run = subprocess.run([shared.emulator(), "--bios", bios, "--software-gs", "--iop-console-port", "--trace-io",
                              "--stop-on", "all finished", "--memcard", slot, "--elf", out / "time.elf",
                              str(400 * shared.SECOND)], capture_output=True, text=True, errors="replace", cwd=shared.EMOTION)
        log = (run.stdout + run.stderr).splitlines()
        lengths, pending, transfers = collections.Counter(), [], 0
        for line in log:
            written = re.search(r"write32 0x1f8082([0-9a-f]{2}) = 0x([0-9a-f]+)\s*$", line)
            if not written:
                continue
            register, value = int(written.group(1), 16), int(written.group(2), 16)
            if register < 0x40:  # A command's set-up: its length is at bit 8
                pending = [] if register == 0 else pending
                pending += [value >> 8 & 0x1FF] if value else []
            elif register == 0x68 and value & 1:  # The transfer starts
                transfers += 1
                lengths.update(pending)
                pending = []
        print(f"{bios.name}, {name}: {transfers} transfers, {sum(lengths.values())} commands, "
              f"{sum(length * count for length, count in lengths.items())} bytes")
        for line in log:
            if "console: time: " in line and "all finished" not in line:
                print("  " + line.split("console: time: ", 1)[1])
