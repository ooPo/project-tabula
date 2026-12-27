"""What the checks' scripts share: where things are, and how a run's lines are held to a
record. A script in this folder imports it as `shared`.

Project Emotion's emulator runs everything here, and its bios folder has the image of the
BIOS Tabula is held to (docs/plan.md): both are named in this file and nowhere else in the
scripts. The Makefile names the image once more, for `make iophandover`.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
EMOTION = ROOT.parent / "project-emotion"
SECOND = 294_912_000  # The EE's clock: what the emulator's count of cycles is in
HELD = "SCPH-70011_BIOS_USA_200.BIN"  # BIOS 2.00, an SCPH-70011's


def emulator(emotion=EMOTION):
    """Project Emotion's emulator, as built for release."""
    return pathlib.Path(emotion) / "build/release/src/ps2emu"


def held(emotion=EMOTION):
    """The image of the BIOS Tabula is held to. No other is taken in its place: a record
    would then say what another BIOS does."""
    return pathlib.Path(emotion) / "bios" / HELD


def as_watched(wanted, lines, same=lambda a, b: a == b, theirs="watched", ours="here", what="lines",
               show=12):
    """Holds a run's lines to a record's, line by line. It prints the first of the pairs that
    differ, and the two counts when they aren't the same; it gives how many of the record's
    lines came as they are, and whether all did and no others."""
    differ = [(a, b) for a, b in zip(wanted, lines) if not same(a, b)]
    width = max(len(theirs), len(ours)) + 1
    for a, b in differ[:show]:
        print(f"  {theirs + ':':<{width}} {a}\n  {ours + ':':<{width}} {b}")
    if len(lines) != len(wanted):
        print(f"  {len(lines)} {what} {ours}, {len(wanted)} {theirs}")
    count = len(wanted) - len(differ) - max(0, len(wanted) - len(lines))
    return count, bool(wanted) and not differ and len(lines) == len(wanted)
