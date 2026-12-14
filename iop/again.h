// The note REBOOT's piece leaves the core when a restart is asked of it (modules/reboot.c):
// the request's text, in the last bytes under the core's own note (boot.c). The piece runs
// under a game's own core, which nothing of Tabula's can read a disc from; so it notes the
// text and resets, and the core, once it's up, restarts with the image the text names.

#pragma once

struct Again {
    unsigned magic;
    char text[100];
};
#define AGAIN ((struct Again*)0x8001FF00)
enum { ASKED_AGAIN = 0x4E494147 };
