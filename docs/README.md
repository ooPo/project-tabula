# How these pages are kept

A page here says what Sony's BIOS does, how that was come by, and what Tabula does. These
are the rules that keep one from going on saying what's no longer so, and
`scripts/doc-check`, part of `make check`, holds the ones a program can.

## Each fact has one home

- **The state of the whole** is in [features.md](features.md). The README and the plan
  point there and don't say it again.
- **What a part does, and its own state,** is on its page.
- **What's open** is on its page, under "Open". [plan.md](plan.md) is the way to those
  lists and has none of its own.
- **A count** that a record or the tree has, such as how many lines a test prints, is
  written where it matters and held by the check. Elsewhere a page says "all" and links.
- **What was found on the way** is in [discoveries.md](discoveries.md), a log: an entry
  isn't changed after, and may name things that have since moved.
- **A design that's finished or set aside** is in [history/](history/README.md), as it
  was written.

## Each page opens the same way

1. **What it covers,** in its first paragraph.
2. **`State, <date>:`** what's so of it, and since when.
3. **`Held by:`** the command that fails when the page stops being true, or "nothing" and
   why. **A page isn't "done" by saying so:** a part with no check says it has none.

The pages that aren't about one part don't: this one, the README, the plan, the design,
the glossary, the discoveries and the census, which a script writes.

## What the check holds

- A link leads to a page that's there.
- A file, a script or a `make` target named in backticks is there.
- A count of a record's lines, written just before the record's name, is the record's.
- The counts the README and the plan write out are the tree's.
- A page has its opening.
- A page with an "Open" list is in the plan's.

It also says, without failing, when sources have changed since the checks that need a
BIOS of Sony's were last run. Those can't be part of `make whole`, so they're one command,
`make sony`, which keeps its date and result in `tests/sony-checked.txt`.

## What it can't hold

Whether a sentence is true. A page's state is as good as the check its opening names: when
a part changes, its check is run and its page read, in the same commit.
