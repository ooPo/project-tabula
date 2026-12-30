// Deci2Call, system call 124: the kernel's end of the development tool's link. A console as
// sold has nothing on the other end, and a game's library opens a socket there at its start
// all the same (docs/ee-kernel/deci2.md). What's answered is what Sony's kernel was watched
// to answer in Project Emotion's emulator (probes/deci2.c): sockets are numbered from 5, twelve
// can be open, a protocol can be open once, and nothing is ever sent, received or printed.

#include "kernel.h"

enum {
    OPEN = 1, CLOSE = 2, ASK_TO_SEND = 3, POLL = 4,
    FIRST = 5, SOCKETS = 12,
    NOT_OPEN = -2, OPEN_ALREADY = -3, NO_MORE = -4, NO_HOST = -10, NOT_KNOWN = -1,
};

static u32 protocols[SOCKETS]; // Of each socket that's open, and 0 for one that isn't

void end_deci2(void) { // A program's sockets end with it
    for (u32 i = 0; i < SOCKETS; ++i) {
        protocols[i] = 0;
    }
}

static s32 deci2_call(u32 what, const u32* given) {
    if (what == OPEN) {
        const u32 protocol = given[0] & 0xFFFF;
        s32 free = -1;
        for (s32 i = SOCKETS - 1; i >= 0; --i) {
            if (protocols[i] == (protocol | 0x10000)) {
                return OPEN_ALREADY;
            }
            if (!protocols[i]) {
                free = i;
            }
        }
        if (free < 0) {
            return NO_MORE;
        }
        protocols[free] = protocol | 0x10000;
        return FIRST + free;
    }
    if (what == CLOSE || what == ASK_TO_SEND || what == POLL) {
        const u32 socket = given[0] - FIRST;
        if (socket >= SOCKETS || !protocols[socket]) {
            return NOT_OPEN;
        }
        if (what != CLOSE) {
            return NO_HOST;
        }
        protocols[socket] = 0;
        return 1;
    }
    return NOT_KNOWN;
}

void set_deci2_calls(void) {
    static const struct Call calls[] = {
        {0x7C, ANSWERS, LONG, CALL(deci2_call), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
