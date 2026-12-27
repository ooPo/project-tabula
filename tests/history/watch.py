#!/usr/bin/env python3
"""Watches what a BIOS of Sony's does to the play history it keeps on a memory card, in
Project Emotion's emulator (docs/osdsys.md). Never for a console.

    tests/history/watch.py            prints what's watched; tests/history/watched.txt is its record
    tests/history/watch.py --check    the same, held to the record
    tests/history/watch.py --tabula   on Tabula's image, held to that record

A game's disc is started on cards whose history file was filled in beforehand, and the file
is read afterwards. The first card is a formatted one the BIOS wrote its history to itself;
the others are that card with the file's 462 bytes replaced, and the page's error-correcting
bytes worked out again. The names put in are made up. Nothing of a game's is kept: a card
holds only the BIOS's own two files.

On Tabula's image the disc is one of nobody's, made here, and the lines are held to the
record but for what Sony's chooses by a number of its own: which empty entry a new game
gets, where any empty one passes, and which bit is added at 63 starts, where any clear one
does. Part of `make whole`.
"""
import argparse
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import tomllib

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import shared  # noqa: E402
sys.path.insert(0, str(ROOT / "tests/card"))
import cards  # noqa: E402

SECOND, WHOLE, PAGE, SLOTS, ENTRY = shared.SECOND, 528, 512, 21, 22
SECONDS = 30  # The file is written before the game's own program starts


def history(card):
    """The history file's bytes and the pages they're in: the file's own, and a copy if the
    backup block still has one. Found by the layout docs/iop/card.md has."""
    page = lambda n: card[n * WHOLE:n * WHOLE + PAGE]
    cluster = lambda n: page(n * 2) + page(n * 2 + 1)
    first, root, lists = (struct.unpack_from("<I", page(0), at)[0] for at in (0x34, 0x3C, 0x50))
    listed = struct.unpack("<256I", cluster(lists))

    def chain(number):
        found = [number]
        while True:
            entry = struct.unpack_from("<I", cluster(listed[number // 256]), number % 256 * 4)[0]
            if entry == 0xFFFFFFFF or not entry & 0x80000000:
                return found
            number = entry & 0x7FFFFFFF
            found.append(number)

    def entries(number, count):
        chained = chain(number)
        for i in range(count):
            entry = page((first + chained[i // 2]) * 2 + i % 2)
            mode, length, at = struct.unpack_from("<H2xI8xI", entry, 0)
            if mode & 0x8000:
                yield entry[0x40:0x60].split(b"\0")[0].decode("latin1"), mode, length, at

    for name, mode, length, at in entries(root, struct.unpack_from("<I", page((first + root) * 2), 4)[0]):
        if name.endswith("DATA-SYSTEM") and mode & 0x20:
            for inner, _, size, where in entries(at, length):
                if inner == "history":
                    held = bytes(page((first + where) * 2)[:size])
                    return held, [n for n in range(len(card) // WHOLE) if card[n * WHOLE:n * WHOLE + size] == held]
    return b"", []


def shown(card):
    held = history(card)[0]
    filled = [f"{at // ENTRY}: {held[at:at + 16].split(bytes(1))[0].decode()} {held[at + 16:at + ENTRY].hex()}"
              for at in range(0, len(held), ENTRY) if any(held[at:at + ENTRY])]
    return filled


def date(year, month, day):
    return struct.pack("<H", (year - 2000) << 9 | month << 5 | day)


def other(slot, count=5, when=date(2001, 12, 10)):
    return f"XXXX_{slot:03d}.00".encode().ljust(16, b"\0") + bytes([count, 1, 0, 0]) + when


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--emotion", type=pathlib.Path, default=shared.EMOTION)
    parser.add_argument("--bios", type=pathlib.Path, help="Sony's BIOS: Project Emotion's 2.00 without this")
    parser.add_argument("--tabula", action="store_true", help="on Tabula's image, held to the record")
    parser.add_argument("--check", action="store_true", help="under Sony's: held to the record, not printed")
    parser.add_argument("--lines", action="store_true", help="with --tabula: print its lines too")
    parser.add_argument("--game", default="gt4", help="the game of Project Emotion's scripts/games.toml to start")
    options = parser.parse_args()
    emotion = options.emotion.resolve()
    sony = (options.bios or shared.held(emotion)).resolve()
    said = []

    with tempfile.TemporaryDirectory() as scratch:
        scratch = pathlib.Path(scratch)
        if options.tabula:
            (scratch / "files").mkdir()
            (scratch / "files/SYSTEM.CNF").write_bytes(b"BOOT2 = cdrom0:\\TEST_000.01;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n")
            (scratch / "files/TEST_000.01").write_bytes(b"not a program: the history is kept before it's loaded\n")
            disc = scratch / "disc.iso"
            subprocess.run([ROOT / "tools/mkiso", scratch / "files", disc], check=True, stdout=subprocess.DEVNULL)
            machine, seconds = ["--bios", ROOT / "build/tabula.bin", "--iop-console-port"], 6
        else:
            game = tomllib.loads((emotion / "scripts/games.toml").read_text())[options.game]
            disc = emotion / "roms/discs" / game["disc"]
            machine, seconds = ["--bios", sony], SECONDS

        def start(card):
            # Under Sony's, with a copy of the console's settings that's this run's own: the
            # emulator writes the file back as it ends, and runs that shared the one file
            # could find it empty as another wrote it (docs/discoveries.md)
            own = []
            if not options.tabula:
                settings = card.with_suffix(".cfg")
                shutil.copy(emotion / "build/checks/console.cfg", settings)
                own = ["--config", settings]
            return subprocess.Popen(
                [ROOT / "scripts/kept-run", shared.emulator(emotion), *machine, *own, "--memcard", card, "--disc", disc,
                 "--software-gs", str(seconds * SECOND)],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=emotion)

        base = scratch / "base.ps2"
        base.write_bytes((emotion / "build/bench/formatted.ps2").read_bytes())
        start(base).wait()
        made = base.read_bytes()
        first = shown(made)
        if len(first) != 1:
            sys.exit(f"watch: a formatted card's history after one start isn't one entry: {first}")
        own_name = first[0].split()[1]
        said.append(f"a formatted card: {first[0].replace(own_name, '<the game>')}")
        _, pages = history(made)

        def filled(entries):
            card = bytearray(made)
            new = b"".join(entries.get(slot, bytes(ENTRY)) for slot in range(SLOTS))
            for number in pages:
                at = number * WHOLE
                card[at:at + len(new)] = new
                card[at + PAGE:at + PAGE + 12] = cards.page_ecc(bytes(card[at:at + PAGE]))
            return bytes(card)

        def own(count, rest=b"\x01\0\0", when=date(2001, 12, 1)):
            return own_name.encode().ljust(16, b"\0") + bytes([count]) + rest + when

        full = lambda **changed: {slot: changed.get(f"s{slot}", other(slot)) for slot in range(SLOTS)}
        cases = {}
        # Which empty slot a new game gets
        taken = [15, 1, 3, 18, 7, 12, 9, 2, 17, 16]
        for count in range(1, len(taken) + 1):
            cases[f"slots {sorted(taken[:count])} taken"] = {slot: other(slot) for slot in taken[:count]}
        for slots in ([0], [1], [15, 3], [s for s in range(SLOTS) if s != 5]):
            cases[f"slots {slots} taken"] = {slot: other(slot) for slot in slots}
        # Which entry gives way on a full card
        cases["full, all alike"] = full()
        cases["full, slot 20 started least"] = full(s20=other(20, 1))
        cases["full, slot 20 oldest"] = full(s20=other(20, 5, date(2001, 12, 1)))
        cases["full, slot 3 started least and slot 8 oldest"] = full(s3=other(3, 1), s8=other(8, 5, date(2001, 12, 1)))
        cases["full, slot 8 started least and slot 3 oldest"] = full(s8=other(8, 1), s3=other(3, 5, date(2001, 12, 1)))
        # What becomes of the game's own entry
        for count in (10, 62, 63, 64, 126, 127, 128, 200):
            cases[f"its own entry, started {count} times"] = {4: own(count)}
        for count, rest in ((10, "000000"), (10, "030000"), (10, "010200"), (10, "010005"), (63, "030100"),
                            (63, "010600"), (63, "7f0000"), (63, "ff0700")):
            cases[f"its own entry, started {count} times, then {rest}"] = {4: own(count, bytes.fromhex(rest))}
        cases["its own entry, of the same day"] = {4: own(10, when=date(2002, 1, 1))}
        cases["its own entry, of the day after"] = {4: own(10, when=date(2002, 1, 2))}

        names, runs = list(cases), {}
        for at in range(0, len(names), 4):
            for number, name in enumerate(names[at:at + 4], at):
                card = scratch / f"{number}.ps2"
                card.write_bytes(filled(cases[name]))
                runs[name] = start(card), card
            for name in names[at:at + 4]:
                runs[name][0].wait()
        for name in names:
            after = shown(runs[name][1].read_bytes())
            before = shown(filled(cases[name]))
            new = [line.replace(own_name, "<the game>") for line in after if line not in before]
            gone = [line.split()[1] for line in before if line not in after and own_name not in line]
            said.append(f"{name}: {', '.join(new) or 'nothing new'}" + (f"; gone: {', '.join(gone)}" if gone else ""))

    if (not options.tabula and not options.check) or options.lines:
        print("\n".join(said))
    if options.check and not options.tabula:
        wanted = (ROOT / "tests/history/watched.txt").read_text().splitlines()
        same = sum(1 for a, b in zip(wanted, said) if a == b)
        print(f"history: {same} of {len(wanted)} lines as watched")
        sys.exit(0 if same == len(wanted) == len(said) else 1)
    if not options.tabula:
        return
    # Held to the record, but for the two things chosen by a number
    wanted = (ROOT / "tests/history/watched.txt").read_text().splitlines()
    cases = {"a formatted card": {}, **cases}
    differ = []
    for watched, here in zip(wanted, said):
        name = watched.split(": ")[0]
        a, b = watched.split(": ", 1)[1].split(), here.split(": ", 1)[1].split()
        if watched == here:
            continue
        before = cases[name]
        if len(a) == len(b) == 4 and a[1:3] == b[1:3] and "gone" not in here:
            slot = int(b[0].rstrip(":"))
            if a[3] == b[3] and own_name.encode() not in b"".join(before.values()) and slot not in before:
                continue  # Another of the empty entries
            if own_name.encode() in b"".join(before.values()) and a[0] == b[0] and before[slot][16] == 63:
                bits, bit = before[slot][17], int(b[3][4:6], 16)
                if (bit < 7 and not bits >> bit & 1 and b[3][:2] == "40" and int(b[3][2:4], 16) == bits | 1 << bit and
                        a[3][6:] == b[3][6:]):
                    continue  # Another of the clear bits
        differ.append((watched, here))
    for watched, here in differ[:12]:
        print(f"  watched: {watched}\n  here:    {here}")
    if len(said) != len(wanted):
        print(f"  {len(said)} lines here, {len(wanted)} watched")
    print(f"history: {len(wanted) - len(differ) - max(0, len(wanted) - len(said))} of {len(wanted)} lines as watched")
    sys.exit(1 if differ or len(said) != len(wanted) else 0)


if __name__ == "__main__":
    main()
