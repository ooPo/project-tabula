// The IOP's end of the link to the EE: the registers both read, the two DMA channels, and
// what a program's library sends over them, commands and remote calls. The packets' layouts
// are PS2SDK's public ones (sifcmd.h, sifrpc-common.h), and what Sony's modules send back was
// watched with scripts/wire (docs/sif-and-iop.md).
//
// A command from the EE arrives in `incoming`, whose address the EE reads from the link, and
// an interrupt copies it into a line of them. The core's one flow takes them from the line in
// turn (sif_work). Anything sent to the EE waits for what was sent before it to have gone.

#include "core.h"

#define SMCOM REGISTER(0xBD000010)
#define SMFLG REGISTER(0xBD000030)
#define SIF_CONTROL REGISTER(0xBD000040)
#define OUT_BCR (*(volatile u16*)0xBF801524)
#define OUT_CHCR REGISTER(0xBF801528)
#define OUT_TADR REGISTER(0xBF80152C)
#define IN_BCR (*(volatile u16*)0xBF801534)
#define IN_CHCR REGISTER(0xBF801538)
#define DICR REGISTER(0xBF8010F4)
#define DPCR2 REGISTER(0xBF801570)
#define DICR2 REGISTER(0xBF801574)
#define DMACEN REGISTER(0xBF801578)

enum {
    // The registers' values are as Sony's IOP was watched writing them (docs/sif-and-iop.md)
    CHANNELS_ON = 0x00008800,      // DPCR2: the link's two channels
    INTERRUPTS_ON = 0x00800000,    // DICR: the DMA controller's interrupts at all
    IN_INTERRUPT = 0x00080400,     // DICR2: the way in's, when a tag asks for one
    IN_FLAG = 1u << 27,            // DICR2: it has happened, and writing the bit puts it down
    IN_GO = 0x41000300,            // The tags come with the data
    OUT_GO = 0x01000701,           // The tags are in memory, each with the EE's tag after it
    GOING = 0x01000000,
    BLOCK = 0x20,
    CONTROL_IN = 0x40,
    CONTROL_OUT = 0x20,
    TAG_END = 0x80000000,
    EE_TAG_DATA = 0x10000000,    // The EE puts what follows at the tag's address
    EE_TAG_COMMAND = 0x90000000, // The same, and then its channel stops and its handler runs
    LINK_UP = 0x10000, COMMANDS_UP = 0x20000, STARTED = 0x40000, // SMFLG's bits

    CHANGE_ADDRESS = 0x80000000, // The EE's buffer for commands is elsewhere now
    SET_NUMBER = 0x80000001,
    START = 0x80000002,
    CALL_END = 0x80000008,
    BIND = 0x80000009,
    CALL = 0x8000000A,
    FETCH = 0x8000000C, // Memory is asked for from the other side
    LINE = 16,
};

static u32 incoming[PACKET_WORDS] __attribute__((aligned(16)));
static u32 line[LINE][PACKET_WORDS];
static volatile u32 arrived, taken;

static u32 ee_buffer;   // Where the EE takes commands
static u32 numbers[32]; // What SET_NUMBER sets
static struct Server* servers;
static volatile u32 fetched;

// --- In

static void let_in(void) {
    SIF_CONTROL = CONTROL_IN;
    IN_BCR = BLOCK;
    IN_CHCR = IN_GO;
}

void sif_interrupt(void) {
    if (!(DICR2 & IN_FLAG)) {
        return;
    }
    DICR2 = (DICR2 & 0x00FFFFFF) | IN_FLAG;
    if (arrived - taken == LINE) {
        stop("more commands than the line holds");
    }
    copy(line[arrived % LINE], incoming, sizeof incoming);
    ++arrived;
    let_in();
}

// --- Out: a chain of at most one piece of memory and a command, each an IOP's tag (where it
// is, with the end marked, and its size in words) and the EE's (its size in quadwords and
// what kind, and where it goes).

struct Out {
    u32 from, words, ee_tag, ee_to;
};
static struct Out out[2];
static u32 out_packet[PACKET_WORDS] __attribute__((aligned(16)));

static void wait_out(void) {
    while (OUT_CHCR & GOING) {
    }
}

static void start_out(struct Out* last) {
    last->from |= TAG_END;
    // The channel reads the tags and what they point at from memory, which the compiler
    // can't know: everything is to be written before the registers are.
    __asm__ volatile("" : : : "memory");
    OUT_TADR = (u32)out & 0x00FFFFFF;
    OUT_BCR = BLOCK;
    SIF_CONTROL = CONTROL_OUT;
    OUT_CHCR = OUT_GO;
}

static struct Out piece(const void* from, u32 to, u32 bytes, u32 kind) {
    const u32 quadwords = (bytes + 15) / 16;
    return (struct Out){(u32)from & 0x00FFFFFF, quadwords * 4, kind | quadwords, to & 0x1FFFFFFF};
}

void send_to_ee(const void* from, u32 to, u32 bytes) {
    if (bytes == 0) {
        return;
    }
    wait_out();
    out[0] = piece(from, to, bytes, EE_TAG_DATA);
    start_out(&out[0]);
    wait_out();
}

// A command of `count` words after its header, with `bytes` of memory sent ahead of it to
// `to` when there are any.
static void command(u32 id, u32 option, const u32* words, u32 count, const void* data, u32 to,
                    u32 bytes) {
    wait_out();
    const u32 size = 16 + count * 4;
    out_packet[0] = size | (bytes << 8);
    out_packet[1] = to;
    out_packet[2] = id;
    out_packet[3] = option;
    copy(&out_packet[4], words, count * 4);
    struct Out* next = out;
    if (bytes) {
        *next++ = piece(data, to, bytes, EE_TAG_DATA);
    }
    *next = piece(out_packet, ee_buffer, size, EE_TAG_COMMAND);
    start_out(next);
}

void fetch_from_ee(u32 from, void* to, u32 bytes) {
    static u32 asked;
    const u32 words[12] = {2, (u32)out_packet & 0x00FFFFFF, ++asked, (u32)&fetched & 0x00FFFFFF,
                           from, (u32)to & 0x00FFFFFF, bytes};
    fetched = 0;
    command(FETCH, 0, words, 12, 0, 0, 0);
    while (!fetched) {
        sif_work();
    }
}

// --- What comes in

void add_server(struct Server* server) {
    server->next = servers;
    servers = server;
}

static void handle(const u32* packet) {
    switch (packet[2]) {
    case CHANGE_ADDRESS: ee_buffer = packet[4]; break;
    case SET_NUMBER:
        if (packet[4] < 32) {
            numbers[packet[4]] = packet[5];
        }
        break;
    case START:
        if (packet[3] == 0) {
            ee_buffer = packet[4];
        } else { // Remote calls are wanted: the EE waits for its number 0 to be set
            const u32 words[2] = {0, 1};
            command(SET_NUMBER, 0, words, 2, 0, 0, 0);
        }
        break;
    case CALL_END:
        if (packet[8] == FETCH) {
            fetched = 1;
        }
        break;
    case BIND: {
        struct Server* server = servers;
        while (server && server->id != packet[8]) {
            server = server->next;
        }
        if (!server) {
            say("tabula: the IOP has no server ");
            say_hex(packet[8]);
            say("\n");
        }
        const u32 words[12] = {0, packet[5], 0, packet[7], BIND, (u32)server & 0x00FFFFFF,
                               server ? (u32)server->buffer & 0x00FFFFFF : 0};
        command(CALL_END, 0, words, 12, 0, 0, 0);
        break;
    }
    case CALL: {
        struct Server* server = servers;
        while (server && ((u32)server & 0x00FFFFFF) != packet[13]) {
            server = server->next;
        }
        if (!server) {
            stop("a call to a server it hasn't got");
        }
        const void* answer = server->function(packet[8], server->buffer, packet[9]);
        const u32 words[12] = {0, 0, 0, packet[7], CALL};
        command(CALL_END, 0, words, 12, answer, packet[10], answer ? packet[11] : 0);
        break;
    }
    case FETCH: {
        const u32 words[12] = {0, packet[5], 0, packet[7], FETCH};
        command(CALL_END, 0, words, 12, (const void*)(packet[8] | 0x80000000), packet[9],
                packet[10]);
        break;
    }
    default:
        say("tabula: the IOP has no answer to command ");
        say_hex(packet[2]);
        say("\n");
    }
}

void sif_work(void) {
    u32 packet[PACKET_WORDS];
    const u32 status = interrupts_off();
    const int any = arrived != taken;
    if (any) {
        copy(packet, line[taken % LINE], sizeof packet);
        ++taken;
    }
    interrupts_back(status);
    if (any) {
        handle(packet);
    }
}

void set_sif(void) {
    DPCR2 = DPCR2 | CHANNELS_ON;
    DMACEN = 1;
    DICR = INTERRUPTS_ON;
    DICR2 = IN_INTERRUPT;
    SMCOM = (u32)incoming & 0x00FFFFFF;
    let_in();
    SMFLG = LINK_UP | COMMANDS_UP | STARTED;
}
