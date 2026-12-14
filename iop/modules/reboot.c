// REBOOT as a module of its own (docs/iop/pieces.md): under a game's own core, what answers
// the EE's request to restart the IOP, command 0x80000003 of whichever SIFCMD is there. The
// request's text is left as a note for the core (../again.h) and the IOP goes to the ROM's
// start, as the core does itself (../main.c). The core reads the image the text names:
// nothing here can read a disc.

#include "piece.h"
#include "../again.h"

enum { RESTART = 0x80000003 };

void add_command_handler(u32 command, void (*handler)(void*, void*), void* given); // sifcmd's 10
void reset(void);

// The packet has the text's length in its fifth word and the text from its seventh, as the
// link was watched to carry it (docs/iop/restart.md). Called from the link's interrupt.
static void restart_asked(void* packet, void* given) {
    (void)given;
    const u32* words = packet;
    const u32 length = words[4] < sizeof AGAIN->text ? words[4] : sizeof AGAIN->text - 1;
    interrupts_off();
    for (u32 i = 0; i < length; ++i) {
        AGAIN->text[i] = ((const char*)&words[6])[i];
    }
    AGAIN->text[length] = 0;
    AGAIN->magic = ASKED_AGAIN;
    I_MASK = 0;
    REGISTER(0xBF8010B8) = 0; // The drive's channel
    REGISTER(0xBF801528) = 0; // The link's two
    REGISTER(0xBF801538) = 0;
    reset();
}

s32 _start(void) {
    add_command_handler(RESTART, restart_asked, 0);
    return 0;
}
