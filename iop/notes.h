// What's kept in the last 512 bytes under 0x00020000 of the IOP's RAM: above the core, which
// ends under 0x0001F000 (core.ld), and under what the core lends (heap.c). A restart writes
// the core afresh and leaves these, so they're how one start tells the next something, and
// how REBOOT's piece, which isn't the core, tells the core.
//
//   0x8001FF00  240 bytes  the request REBOOT's piece noted, struct Again (again.h)
//   0x8001FFF0   12 bytes  the image a restart named, struct Note (boot.c)
//   0x8001FFFC    4 bytes  whether the start was asked for with the list for games (boot.c)
//
// Each is defined where it's explained, at its address from here, with a check that it ends
// before the next begins.

#pragma once

#define AGAIN_AT 0x8001FF00
#define NOTE_AT 0x8001FFF0
#define FOR_A_GAME_AT 0x8001FFFC

#define NOTE_FITS(type, at, next) \
    _Static_assert(sizeof(type) <= (next) - (at), #type " runs into the next note")
