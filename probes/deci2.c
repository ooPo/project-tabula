// What Deci2Call answers on a console as sold: system call 124, the kernel's end of the
// development tool's link, which every game of the census calls (docs/census.md). A game's
// library opens a "socket" for a protocol at its start, to print through, and nothing is on
// the other end. Asked here: what opening, closing, asking to send and polling answer, and
// whether the handler given is ever called. The call's two arguments are a number for what's
// asked and where its own arguments are, as PS2SDK's public kernel.h has it, and the numbers
// and what's passed for each are the ones the census's first game was seen to pass.
//
// Receiving and sending, 5 and 6, aren't asked: asked here outside a handler, of an open
// socket and of one never opened, they stopped Sony's kernel in the emulator, and the probe
// never finished (docs/discoveries.md).
//
// **Not for a console yet:** it's a kernel call made by number with arguments nothing here
// has measured, so its record is Sony's kernel run in Project Emotion's emulator
// (scripts/probe says so), until a console is asked on purpose.

#include "probe.h"

enum {
    K_Deci2Call = 0x7C, OPEN = 1, CLOSE = 2, ASK_TO_SEND = 3, POLL = 4, PRINT = 0x10,
};

static int called;
static u8 buffer[256] __attribute__((aligned(64)));

static void handler(int event, int param, void* opt) {
    (void)event, (void)param, (void)opt;
    ++called;
}

int main(void) {
    u32 open[4] = {0x210, (u32)buffer, (u32)handler, 0};
    const s32 first = SYS2(K_Deci2Call, OPEN, open);
    note("open", first);
    note("open-again", SYS2(K_Deci2Call, OPEN, open));
    u32 other[4] = {0x120, (u32)buffer, (u32)handler, 0};
    note("open-another-protocol", SYS2(K_Deci2Call, OPEN, other));
    u32 socket[4] = {(u32)first, 'H', 0, 0};
    note("ask-to-send", SYS2(K_Deci2Call, ASK_TO_SEND, socket));
    note("poll", SYS2(K_Deci2Call, POLL, socket));
    note("handler-called", called);
    note("close", SYS2(K_Deci2Call, CLOSE, socket));
    note("close-again", SYS2(K_Deci2Call, CLOSE, socket));
    u32 never[4] = {77, 'H', 0, 0};
    note("ask-to-send-never-opened", SYS2(K_Deci2Call, ASK_TO_SEND, never));
    note("poll-never-opened", SYS2(K_Deci2Call, POLL, never));
    note("close-never-opened", SYS2(K_Deci2Call, CLOSE, never));
    static u32 more[12][4]; // How many can be open: one is, of the two opened above
    int opened = 1;
    s32 last = 1;
    for (int i = 0; i < 12 && last > 0; ++i) {
        more[i][0] = 0x300 + (u32)i, more[i][1] = (u32)buffer, more[i][2] = (u32)handler;
        last = SYS2(K_Deci2Call, OPEN, more[i]);
        if (last > 0) {
            ++opened;
        }
    }
    note("open-at-once", opened);
    note("one-too-many", last > 0 ? 0 : last);
    u32 print[4] = {(u32) "", 0, 0, 0};
    note("print-nothing", SYS2(K_Deci2Call, PRINT, print));
    note("a-number-not-known", SYS2(K_Deci2Call, 0x33, open));
    note("handler-called-by-the-end", called);
    report("deci2");
    SleepThread();
    return 0;
}
