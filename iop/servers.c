// The core's own servers of remote calls: loading, memory, files, the card and the drive's
// two. They're clients of SIFCMD's library like any module's, by whichever SIFCMD is there:
// the core's own, or one a restart's image brought (docs/iop/restart.md). So nothing here
// touches the link.
//
// One thread serves them all, at the priority Sony's was seen to start a module at, so a
// module's threads that only poll don't keep a program's calls from being answered. A second
// waits for a restart to be asked for: the request is a command, 0x80000003, that this
// registers a handler for, which is REBOOT's place in the boot list.

#include "core.h"
#include "linkcalls.h"

enum {
    ADD_HANDLER = 10, REGISTER = 17, SET_QUEUE = 19, SERVE = 22, FETCH_MEMORY = 23, // SIFCMD's calls
};

static struct Queue queue;
static s32 restarter;
static char restart_text[96];

static u32 sifcmd(u32 number) {
    static const u32 name[2] = {0x63666973, 0x0000646D}; // "sifcmd"
    const u32* table = library_named(name);
    if (!table) {
        stop("the core's servers have no SIFCMD to be on");
    }
    return table[5 + number];
}

void add_server(struct Server* server) {
    ((void (*)(struct Served*, u32, void*, void*, void*, void*, struct Queue*))sifcmd(REGISTER))(
        &server->served, server->id, (void*)server->function, server->buffer, 0, 0, &queue);
}

void fetch_from_ee(u32 from, void* to, u32 bytes) {
    static u32 about[16]; // SIFCMD's, to keep what it asked in
    ((s32 (*)(void*, u32, void*, u32, s32))sifcmd(FETCH_MEMORY))(about, from, to, bytes, 0);
}

static void serve(void) {
    ((void (*)(struct Queue*))sifcmd(SERVE))(&queue);
}

// The request's text is kept and the thread that restarts woken: reading an image is a
// thread's work, not a handler's.
static void restart_asked(void* packet, void* given) {
    (void)given;
    const u32* words = packet;
    const u32 length = words[4] < sizeof restart_text ? words[4] : sizeof restart_text - 1;
    for (u32 i = 0; i < length; ++i) {
        restart_text[i] = ((const char*)&words[6])[i];
    }
    restart_text[length] = 0;
    lib_wakeup_thread(restarter);
}

static void restarts(void) {
    lib_sleep_thread();
    restart_with(restart_text);
}

void start_servers(void) {
    const struct Asked asked = {0x02000000, 0, (u32)serve, 0x1000, 8};
    const s32 service = make_thread(&asked, 0);
    const struct Asked other = {0x02000000, 0, (u32)restarts, 0x1000, 8};
    restarter = make_thread(&other, 0);
    if (service < 0 || restarter < 0) {
        stop("no thread for the core's servers");
    }
    ((void (*)(struct Queue*, s32))sifcmd(SET_QUEUE))(&queue, service);
    lib_start_thread(service, 0);
    lib_start_thread(restarter, 0);
    ((void (*)(u32, void (*)(void*, void*), void*))sifcmd(ADD_HANDLER))(RESTART, restart_asked, 0);
}
