// EELOAD: the program the kernel runs to start another from a file, which is what LoadExecPS2
// comes to (docs/ee-kernel/loadexec.md). The kernel has already ended the old program and
// cleared memory. This restarts the IOP, asks it to put the file's program in memory, and
// asks the kernel to run it with the arguments given. A file that can't be loaded gives way
// to rom0:OSDSYS, as Sony's was watched to.
//
// It's a program like any other, in user mode, and talks to the IOP as a program's library
// does, by commands and one remote call (link.h), the call in PS2SDK's public layout
// (loadfile-common.h).

#include "link.h"

enum { LOAD_SERVICE = 0x80000006, LOAD_PROGRAM = 1 };

struct Program { // What the loading service's call is given, and answers in its first two
    u32 entry, gp;
    char name[252], part[252];
};

static struct Program program __attribute__((aligned(64)));

static int same(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a, ++b;
    }
    return *a == *b;
}

// The IOP is asked to start again, with the words Sony's loader was watched to send, and is
// waited for. Its flags are put down first, so the ones seen after are the new IOP's.
static void restart_iop(void) {
    static const char how[] = "rom0:UDNL rom0:EELOADCNF";
    u32* packet = AROUND_THE_CACHE(out);
    for (u32 i = 4; i < 26; ++i) {
        packet[i] = 0;
    }
    packet[4] = sizeof how; // Its length, with its end
    packet[5] = 0;          // The mode
    for (u32 i = 0; i < sizeof how; ++i) {
        ((char*)&packet[6])[i] = how[i];
    }
    sys(K_SifSetReg, IOP_FLAGS, LINK_UP | COMMANDS_UP | STARTED, 0, 0);
    send(RESET, 0, 22, 0, 0, 0);
    while (!(sys(K_SifGetReg, IOP_FLAGS, 0, 0, 0) & STARTED)) {
    }
}

// The file's program is put in memory by the IOP's loading service. Where it starts, or 0.
static u32 load(const char* name, u32* gp) {
    // Asked for until it's there: Sony's IOP says it's started before its list has reached
    // the loading service, as a program's library expects, which asks in a loop too. Tabula's
    // core has it by then, and the first asking is answered (docs/iop/restart.md). An IOP
    // with no such service at all is given up on after some seconds.
    u32 buffer, server = 0;
    for (u32 tries = 0; tries < 2000 && !(server = bind(LOAD_SERVICE, &buffer)); ++tries) {
        for (volatile u32 wait = 0; wait < 20000; ++wait) {
        }
    }
    if (!server) {
        return 0;
    }
    struct Program* asked = (struct Program*)((u32)&program | 0x20000000);
    asked->entry = asked->gp = 0;
    u32 at = 0;
    for (; at < sizeof asked->name - 1 && name[at]; ++at) {
        asked->name[at] = name[at];
    }
    for (; at < sizeof asked->name; ++at) {
        asked->name[at] = 0;
    }
    for (at = 0; at < sizeof asked->part; ++at) {
        asked->part[at] = at < 3 ? "all"[at] : 0;
    }
    const u32* result = call(server, buffer, LOAD_PROGRAM, &program, sizeof program, 8);
    *gp = result[1];
    return result[0];
}

void loader_main(struct Arguments* given) {
    restart_iop();
    start_link(1);
    // The words a program's library keeps in the kernel outlast a program, and the next one's
    // library trusts them: where the IOP takes packets, where the EE does, and that commands
    // were started. The IOP is a new one, so they're written for it, as Sony's loader was
    // watched to leave them (docs/ee-kernel/loadexec.md).
    sys(K_SifSetReg, 0x80000000, (u32)sys(K_SifGetReg, IOP_BUFFER, 0, 0, 0), 0, 0);
    sys(K_SifSetReg, 0x80000001, (u32)in, 0, 0);
    sys(K_SifSetReg, 0x80000002, 1, 0, 0);
    u32 gp = 0;
    const u32 entry = given->count > 0 ? load(given->text[0], &gp) : 0;
    if (entry) {
        sys(K_FlushCache, 0, 0, 0, 0);
        sys(K_FlushCache, 2, 0, 0, 0);
        sys(K_ExecPS2, entry, gp, (u32)given->count, (u32)given->text);
    }
    if (given->count > 0 && same(given->text[0], "rom0:OSDSYS")) {
        say("tabula: EELOAD stops: rom0:OSDSYS can't be loaded\n");
        for (;;) {
        }
    }
    sys(K_LoadExecPS2, (u32) "rom0:OSDSYS", 0, 0, 0);
    for (;;) {
    }
}
