// EELOAD: the program the kernel runs to start another from a file, which is what LoadExecPS2
// comes to (docs/ee-kernel/loadexec.md). The kernel has already ended the old program and
// cleared memory. This restarts the IOP, asks it to put the file's program in memory, and
// asks the kernel to run it with the arguments given. A file that can't be loaded gives way
// to rom0:OSDSYS, as Sony's was watched to.
//
// It's a program like any other, in user mode, and talks to the IOP as a program's library
// does, by commands and one remote call, in PS2SDK's public layouts (sifcmd.h,
// sifrpc-common.h, loadfile-common.h). It has no interrupt handler: an answer is waited for
// by watching the channel it comes in on stop. Its buffers are written and read by the
// addresses that go around the cache, since they're the DMA controller's to fill and send.

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;

enum {
    K_LoadExecPS2 = 0x06, K_ExecPS2 = 0x07, K_FlushCache = 0x64, K_SifDmaStat = 0x76,
    K_SifSetDma = 0x77, K_SifSetDChain = 0x78, K_SifSetReg = 0x79, K_SifGetReg = 0x7A,

    IOP_BUFFER = 2, IOP_FLAGS = 4, // The link's registers, by the kernel's numbers
    LINK_UP = 0x10000, COMMANDS_UP = 0x20000, STARTED = 0x40000,

    START = 0x80000002, SET_NUMBER = 0x80000001, RESET = 0x80000003,
    CALL_END = 0x80000008, BIND = 0x80000009, CALL = 0x8000000A,
    LOAD_SERVICE = 0x80000006, LOAD_PROGRAM = 1,
    INTERRUPT_AND_END = 0x44, // A transfer's attributes: the IOP is told, and its chain ends
    WORDS = 32,
};

#define D5_CHCR (*(volatile u32*)0x1000C000) // The channel from the IOP, which is going or not
#define SERIAL (*(volatile u8*)0x1000F180)

struct Arguments { // As the kernel fills it in for a program's start-up code
    s32 count;
    char* text[16];
    char kept[256];
};

struct Transfer {
    u32 from, to;
    s32 size;
    u32 attributes;
};

struct Program { // What the loading service's call is given, and answers in its first two
    u32 entry, gp;
    char name[252], part[252];
};

static s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d) {
    register s32 v1 __asm__("$3") = number;
    register u32 a0 __asm__("$4") = a;
    register u32 a1 __asm__("$5") = b;
    register u32 a2 __asm__("$6") = c;
    register u32 a3 __asm__("$7") = d;
    register s32 v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0), "r"(a1), "r"(a2), "r"(a3) : "memory");
    return v0;
}

static u32 out[WORDS] __attribute__((aligned(64)));
static u32 in[WORDS] __attribute__((aligned(64)));
static u32 got[WORDS] __attribute__((aligned(64))); // Not on a line with `in`, which is read around the cache
static struct Program program __attribute__((aligned(64)));
static u32 answer[16] __attribute__((aligned(64)));

#define AROUND_THE_CACHE(what) ((__typeof__(&(what)[0]))((u32)(what) | 0x20000000))

static void say(const char* text) {
    while (*text) {
        SERIAL = (u8)*text++;
    }
}

static int same(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a, ++b;
    }
    return *a == *b;
}

// A command of `words` after its header, already in `out`, with `bytes` of memory sent ahead
// of it to `to` in the IOP's memory when there are any. It has gone when this returns.
static void send(u32 id, u32 option, u32 words, const void* memory, u32 to, u32 bytes) {
    u32* packet = AROUND_THE_CACHE(out);
    struct Transfer transfers[2];
    u32 count = 0;
    packet[0] = (16 + words * 4) | bytes << 8;
    packet[1] = to;
    packet[2] = id;
    packet[3] = option;
    if (bytes) {
        transfers[count++] = (struct Transfer){(u32)memory, to, (s32)bytes, 0};
    }
    transfers[count++] = (struct Transfer){(u32)out, (u32)sys(K_SifGetReg, IOP_BUFFER, 0, 0, 0),
                                           (s32)(16 + words * 4), INTERRUPT_AND_END};
    s32 sent;
    do {
        sent = sys(K_SifSetDma, (u32)transfers, count, 0, 0);
    } while (sent == 0);
    while (sys(K_SifDmaStat, (u32)sent, 0, 0, 0) >= 0) {
    }
}

// The next command from the IOP with this id: the channel stops when one is in.
static const u32* receive(u32 id) {
    for (;;) {
        while (D5_CHCR & 0x100) {
        }
        const u32* packet = AROUND_THE_CACHE(in);
        for (u32 i = 0; i < WORDS; ++i) {
            got[i] = packet[i];
        }
        sys(K_SifSetDChain, 0, 0, 0, 0);
        if (got[2] == id) {
            return got;
        }
    }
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

// Commands, then remote calls: the IOP is told where this takes commands, and says when it
// has calls ready by setting the EE's number 0.
static void start_link(void) {
    u32* packet = AROUND_THE_CACHE(out);
    sys(K_SifSetDChain, 0, 0, 0, 0);
    packet[4] = (u32)in;
    send(START, 0, 1, 0, 0, 0);
    packet[4] = 0;
    send(START, 1, 1, 0, 0, 0);
    receive(SET_NUMBER);
}

// The file's program is put in memory by the IOP's loading service. Where it starts, or 0.
static u32 load(const char* name, u32* gp) {
    u32* packet = AROUND_THE_CACHE(out);
    for (u32 i = 4; i < 14; ++i) {
        packet[i] = 0;
    }
    packet[5] = (u32)out;
    packet[7] = (u32)&program; // The client's, which only comes back
    packet[8] = LOAD_SERVICE;
    send(BIND, 0, 5, 0, 0, 0);
    const u32* bound = receive(CALL_END);
    const u32 server = bound[9], buffer = bound[10];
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
    u32* result = AROUND_THE_CACHE(answer);
    result[0] = result[1] = 0;
    packet[4] = packet[6] = 0;
    packet[5] = (u32)out;
    packet[7] = (u32)&program;
    packet[8] = LOAD_PROGRAM;
    packet[9] = sizeof program;
    packet[10] = (u32)answer;
    packet[11] = 8;
    packet[12] = 1; // An answer is wanted
    packet[13] = server;
    send(CALL, 0, 10, &program, buffer, sizeof program);
    receive(CALL_END);
    *gp = result[1];
    return result[0];
}

void loader_main(struct Arguments* given) {
    restart_iop();
    start_link();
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
