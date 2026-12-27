// The note REBOOT's piece leaves the core when a restart is asked of it (modules/reboot.c):
// the request's text, under the core's own note (boot.c, notes.h). The piece runs
// under a game's own core, which nothing of Tabula's can read a disc from; so it notes the
// text and resets, and the core, once it's up, restarts with the image the text names.

#pragma once

#include "notes.h"

struct Again {
    unsigned magic;
    char text[100];
};
#define AGAIN ((struct Again*)AGAIN_AT)
NOTE_FITS(struct Again, AGAIN_AT, NOTE_AT);
enum { ASKED_AGAIN = 0x4E494147 };
