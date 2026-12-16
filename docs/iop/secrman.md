# SECRMAN's name, in the emulator only

Why Tabula has the card-authentication library's name and none of its work.

**State, 2026-12-13:** agreed by Naomi that day as decision 3 of
[milestone-3.md](../history/milestone-3.md). Tabula's image has a library under `secrman`'s name
with three calls. **It computes nothing and sends nothing.**

**Held by:** `make whole`: the image boots with the name there, and `scripts/card-test`
holds that nothing of MagicGate's is sent.

A game's own card manager asks `secrman` whether a card is a real one before it uses it,
and Sony's answers by MagicGate, which Tabula doesn't write: no cryptography, no keys, and
none of the card's authentication commands ([card.md](card.md)). Without a library of that
name the game's card manager can't be loaded at all, and the game asks for it again and
again.

`iop/secrman.c`: calls 4 and 5 are given the card manager's two functions for talking to
a card and keep neither; call 6, whether a card is real, answers 1. An emulated card asks
for no more. The names and numbers are PS2SDK's public ones (`secrman.h`). Nothing of it
was watched under Sony's: that would be watching MagicGate.

**On a console Sony's own module stays.** Tabula's IOP core has only ever been the
emulator's; a core built for a console is to be built with `NO_SECRMAN`, which leaves the
library out, so a card there is authenticated by Sony's module or not at all.

`make NO_SECRMAN=1` builds that image: no file under SECRMAN's name in the ROM, and no
library of the name in the core, whose list still has the name and starts nothing for it.
The name's bytes aren't in the core at all. `build/flags` remembers which way the last
build went, so changing it builds the core and the image again. In the emulator
that image boots and passes `make whole`, 2026-12-14; no game was run on it, and none
that has a card manager of its own would get past loading it.
