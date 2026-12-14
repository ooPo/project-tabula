// A library under SECRMAN's name, for the emulator only (docs/iop/secrman.md). A game's own
// card manager asks it whether a card is a real one, which Sony's answers by MagicGate.
// This answers yes to every card, with nothing computed and nothing sent: Tabula writes no
// cryptography. An emulated card asks for no more. On a console Sony's own module stays,
// and a core built for one must be built with NO_SECRMAN, which leaves this out.

#ifdef TABULA_PIECE // Built as SECRMAN, a module of its own (modules/secrman.c)
#include "modules/piece.h"
#else
#include "core.h"
#endif

#ifndef NO_SECRMAN

// The card manager's two functions for talking to a card: given, and never called.
static void lib_secr_keep(void* function) {
    (void)function;
}

static s32 lib_secr_card_is_real(s32 port, s32 slot, s32 number) {
    (void)port;
    (void)slot;
    (void)number;
    return 1;
}

static const u32 secrman_exports[] = {
    0x41C00000, 0, 0x0104,
    0x72636573, 0x006E616D, // "secrman"
    (u32)lib_secr_keep, (u32)lib_secr_keep, (u32)lib_secr_keep, (u32)lib_secr_keep, // The four every library has
    (u32)lib_secr_keep, (u32)lib_secr_keep, (u32)lib_secr_card_is_real, // 4 to 6
    0,
};

void set_secrman(void) {
    add_library(secrman_exports);
}

#else

void set_secrman(void) {
}

#endif
