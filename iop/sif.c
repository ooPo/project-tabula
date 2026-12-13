// The IOP's end of the link to the EE: the registers both read, the two DMA channels, and
// what a program's library sends over them, commands and remote calls. The packets' layouts
// are PS2SDK's public ones (sifcmd.h, sifrpc-common.h), and what Sony's modules send back was
// watched with scripts/wire (docs/sif-and-iop.md).
//
// A command from the EE arrives in `incoming`, whose address the EE reads from the link, and
// is answered in the interrupt it raises, as a module's command handlers expect. A remote
// call isn't: it's passed to a thread. One for a server of the core's own goes in a line that
// the core's serving thread takes from in turn, and one for a module's server goes to the
// queue that server is on, whose thread is woken (the layer for modules, at the end).
// Anything sent to the EE waits for what was sent before it to have gone, with interrupts
// off, since the interrupt sends too.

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
    TAG_INTERRUPT = 0x00000400,    // DICR2: the way in interrupts when a tag asks for it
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
    RESTART = 0x80000003, // The IOP is to start again, as it does at the reset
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
static s32 service; // The thread that makes calls for the core's own servers
static volatile u32 fetched;
static char restart_text[96];
static volatile u32 restart_asked;

// --- In

static void let_in(void) {
    SIF_CONTROL = CONTROL_IN;
    IN_BCR = BLOCK;
    IN_CHCR = IN_GO;
}

static void handle(u32* packet);

// A command has come in: the handler of the link's way in, the DMA's eleventh channel.
static s32 sif_interrupt(void* given) {
    (void)given;
    u32 packet[PACKET_WORDS];
    u32 size = ((incoming[0] & 0xFF) + 3) & ~3u; // A packet says how long it is
    if (size < 16 || size > sizeof packet) {
        size = sizeof packet;
    }
    copy(packet, incoming, size);
    let_in();
    handle(packet);
    return 1;
}

// --- Out: a chain of at most one piece of memory and a command, each an IOP's tag (where it
// is, with the end marked, and its size in words) and the EE's (its size in quadwords and
// what kind, and where it goes).

struct Out {
    u32 from, words, ee_tag, ee_to;
};
enum { PIECES_OUT = 32 };
static struct Out out[PIECES_OUT];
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
    const u32 status = interrupts_off();
    wait_out();
    out[0] = piece(from, to, bytes, EE_TAG_DATA);
    start_out(&out[0]);
    wait_out();
    interrupts_back(status);
}

// A command of `count` words after its header, with `bytes` of memory sent ahead of it to
// `to` when there are any.
static void command(u32 id, u32 option, const u32* words, u32 count, const void* data, u32 to,
                    u32 bytes) {
    const u32 status = interrupts_off();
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
    interrupts_back(status);
}

void fetch_from_ee(u32 from, void* to, u32 bytes) {
    static u32 asked;
    const u32 words[12] = {2, (u32)out_packet & 0x00FFFFFF, ++asked, (u32)&fetched & 0x00FFFFFF,
                           from, (u32)to & 0x00FFFFFF, bytes};
    fetched = 0;
    command(FETCH, 0, words, 12, 0, 0, 0);
    while (!fetched) { // The interrupt sees its end come
    }
}

// --- What a module has given the core: its handlers for commands of its own, and its
// servers, each on a queue that a thread of the module's serves. The structures are the
// module's own memory, in PS2SDK's public layouts (sifcmd-common.h, sifrpc-common.h).

struct Handler {
    void (*function)(void* packet, void* given);
    void* given;
};
struct Queue;
struct Served {
    u32 id;
    void* (*function)(s32 number, void* buffer, s32 size);
    void* buffer;
    s32 size;
    void* end_function;
    void* end_buffer;
    s32 end_size;
    u32 client, packet;
    s32 number;
    u32 answer_to;
    s32 answer_size, mode, answer_id;
    struct Served* link; // The next server on its queue
    struct Served* next; // The next with a call waiting
    struct Queue* queue;
};
struct Queue {
    s32 thread, active;
    struct Served* servers;
    struct Served* first; // Of the calls waiting
    struct Served* last;
    struct Queue* next;
};

static struct Handler* handlers;
static u32 handlers_count;
static struct Queue* queues;

static struct Served* served(u32 id, u32 token) { // By its id, or by what a bind answered
    for (struct Queue* queue = queues; queue; queue = queue->next) {
        for (struct Served* server = queue->servers; server; server = server->link) {
            if (token ? ((u32)server & 0x00FFFFFF) == token : server->id == id) {
                return server;
            }
        }
    }
    return 0;
}

// --- What comes in

void add_server(struct Server* server) {
    server->next = servers;
    servers = server;
}

static void handle(u32* packet) {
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
    case RESTART: // Its text may name a file to read, which a thread does (boot.c)
        copy(restart_text, &packet[6], packet[4] < sizeof restart_text ? packet[4] : sizeof restart_text - 1);
        restart_asked = 1;
        lib_wakeup_thread(service);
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
        const struct Served* module = server ? 0 : served(packet[8], 0);
        const u32 token = (u32)(server ? (void*)server : (void*)module) & 0x00FFFFFF;
        const u32 buffer = (u32)(server ? server->buffer : module ? module->buffer : 0);
        if (!token) {
            say("tabula: the IOP has no server ");
            say_hex(packet[8]);
            say("\n");
        }
        const u32 words[12] = {0, packet[5], 0, packet[7], BIND, token, buffer & 0x00FFFFFF};
        command(CALL_END, 0, words, 12, 0, 0, 0);
        break;
    }
    case CALL: {
        struct Served* module = served(0, packet[13]);
        if (module) { // A module's: its queue's thread makes the call
            module->client = packet[7];
            module->number = (s32)packet[8];
            module->size = (s32)packet[9];
            module->answer_to = packet[10];
            module->answer_size = (s32)packet[11];
            module->next = 0;
            struct Queue* queue = module->queue;
            if (queue->last) {
                queue->last->next = module;
            } else {
                queue->first = module;
            }
            queue->last = module;
            lib_wakeup_thread(queue->thread);
            break;
        }
        // The core's own: its serving thread makes it
        if (arrived - taken == LINE) {
            stop("more calls than the line holds");
        }
        copy(line[arrived % LINE], packet, sizeof line[0]);
        ++arrived;
        lib_wakeup_thread(service);
        break;
    }
    case FETCH: {
        const u32 words[12] = {0, packet[5], 0, packet[7], FETCH};
        command(CALL_END, 0, words, 12, (const void*)(packet[8] | 0x80000000), packet[9],
                packet[10]);
        break;
    }
    default:
        if (packet[2] < handlers_count && handlers[packet[2]].function) { // A module's own
            // Its handler is given the packet with its own size put to nothing, as Sony's
            // was watched to give it; the size of what came ahead of it is left.
            packet[0] &= ~0xFFu;
            handlers[packet[2]].function(packet, handlers[packet[2]].given);
            break;
        }
        say("tabula: the IOP has no answer to command ");
        say_hex(packet[2]);
        say("\n");
    }
}

// A call for one of the core's servers, made on the serving thread.
static void call(const u32* packet) {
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
}

// The thread that makes the calls for the core's own servers: files, memory and loading. Its
// priority is the one Sony's was seen to start a module at, so a module's threads that only
// poll don't keep a program's calls from being answered.
static void serve(void) {
    for (;;) {
        u32 packet[PACKET_WORDS];
        if (restart_asked) {
            restart_with(restart_text);
        }
        const u32 status = interrupts_off();
        const int any = arrived != taken;
        if (any) {
            copy(packet, line[taken % LINE], sizeof packet);
            ++taken;
        }
        interrupts_back(status);
        if (any) {
            call(packet);
        } else {
            lib_sleep_thread();
        }
    }
}

void start_service(void) {
    const struct Asked asked = {0x02000000, 0, (u32)serve, 0x1000, 8};
    service = make_thread(&asked, 0);
    if (service < 0) {
        stop("no thread for the core's servers");
    }
    lib_start_thread(service, 0);
}

// --- The lower layer for modules (sifman), as Sony's was watched to answer
// (docs/iop/sifman.md): memory sent to the EE's, the two words of flags, and where each side
// takes commands.

#define MSCOM REGISTER(0xBD000000)
#define MSFLG REGISTER(0xBD000020)

struct Sent { // PS2SDK's public SifDmaTransfer_t
    const void* from;
    u32 to;
    s32 size;
    u32 attributes;
};
enum { TELL_THE_EE = 0x04 }; // An attribute: the EE is interrupted when the piece is in

static u32 last_sent;

// Sends each piece to where it goes in the EE's memory, in one chain, and answers a number
// for the send. Called with interrupts off, as a module calls it.
u32 lib_sif_send(const struct Sent* pieces, s32 count) {
    if (count < 1 || count > PIECES_OUT) {
        return 0;
    }
    wait_out();
    for (s32 i = 0; i < count; ++i) {
        out[i] = piece(pieces[i].from, pieces[i].to, (u32)pieces[i].size,
                       pieces[i].attributes & TELL_THE_EE ? EE_TAG_COMMAND : EE_TAG_DATA);
    }
    start_out(&out[count - 1]);
    return ++last_sent ? last_sent : ++last_sent;
}

// Whether a send has ended: under 0 when it has, or was never made.
s32 lib_sif_sent(u32 number) {
    return number == last_sent && (OUT_CHCR & GOING) ? 0 : -1;
}

void lib_sif_let_in(void) { // The way in takes the next of what the EE sends
    let_in();
}

u32 lib_sif_ee_flags(void) { return MSFLG; }
void lib_sif_put_down_ee_flags(u32 bits) { MSFLG = bits; } // The IOP's write puts them down
u32 lib_sif_flags(void) { return SMFLG; }
void lib_sif_set_flags(u32 bits) { SMFLG = bits; }
u32 lib_sif_ee_buffer(void) { return MSCOM; }
u32 lib_sif_buffer(void) { return SMCOM; }
void lib_sif_set_buffer(u32 address) { SMCOM = address; }
s32 lib_sif_is_up(void) { return 1; }

// --- The layer for modules (sifcmd).

u32 lib_set_handlers(struct Handler* table, s32 count) {
    const u32 status = interrupts_off();
    handlers = table;
    handlers_count = (u32)count;
    for (s32 i = 0; i < count; ++i) {
        table[i].function = 0;
        table[i].given = 0;
    }
    interrupts_back(status);
    return 0;
}

void lib_add_handler(s32 id, void (*function)(void*, void*), void* given) {
    if ((u32)id < handlers_count) {
        handlers[id].given = given;
        handlers[id].function = function;
    }
}

// Sends a command of the module's own, with memory ahead of it when there is any. The
// module's packet has room for the header, which is filled in here.
u32 lib_send_command(u32 id, u32* packet, s32 size, const void* data, u32 to, s32 bytes) {
    static u32 sent;
    const u32 status = interrupts_off();
    wait_out();
    packet[0] = (u32)size | ((u32)bytes << 8);
    packet[1] = to;
    packet[2] = id;
    struct Out* next = out;
    if (bytes > 0) {
        *next++ = piece(data, to, (u32)bytes, EE_TAG_DATA);
    }
    *next = piece(packet, ee_buffer, (u32)size, EE_TAG_COMMAND);
    start_out(next);
    wait_out(); // The packet is the module's, and may change once this returns
    interrupts_back(status);
    return ++sent;
}

void lib_set_queue(struct Queue* queue, s32 thread) {
    const u32 status = interrupts_off();
    queue->thread = thread;
    queue->active = 0;
    queue->servers = 0;
    queue->first = queue->last = 0;
    queue->next = queues;
    queues = queue;
    interrupts_back(status);
}

void lib_register_server(struct Served* server, u32 id, void* (*function)(s32, void*, s32),
                         void* buffer, void* end_function, void* end_buffer,
                         struct Queue* queue) {
    const u32 status = interrupts_off();
    server->id = id;
    server->function = function;
    server->buffer = buffer;
    server->end_function = end_function;
    server->end_buffer = end_buffer;
    server->next = 0;
    server->queue = queue;
    server->link = queue->servers;
    queue->servers = server;
    interrupts_back(status);
}

// The next server on a queue with a call waiting, or none.
struct Served* lib_next_request(struct Queue* queue) {
    const u32 status = interrupts_off();
    struct Served* server = queue->first;
    if (server) {
        queue->first = server->next;
        if (!queue->first) {
            queue->last = 0;
        }
    }
    interrupts_back(status);
    return server;
}

// Makes the call that waits for a server, and answers it: from where the function says, which
// needn't be the server's buffer, and with nothing when it says nowhere.
void lib_make_request(struct Served* server) {
    const void* answer = server->function(server->number, server->buffer, server->size);
    const u32 words[12] = {0, 0, 0, server->client, CALL};
    command(CALL_END, 0, words, 12, answer, server->answer_to,
            answer ? (u32)server->answer_size : 0);
}

// A queue's thread may live here: each call that has come for a server on the queue is made,
// and the thread sleeps when there's none.
void lib_serve_queue(struct Queue* queue) {
    for (;;) {
        struct Served* server = lib_next_request(queue);
        if (server) {
            lib_make_request(server);
        } else {
            lib_sleep_thread();
        }
    }
}

void lib_remove_handler(s32 id) {
    if ((u32)id < handlers_count) {
        handlers[id].function = 0;
    }
}

// The 32 numbers a module may keep words in.
u32 lib_get_number(s32 which) {
    return (u32)which < 32 ? numbers[which] : 0;
}

void lib_set_number(s32 which, u32 value) {
    if ((u32)which < 32) {
        numbers[which] = value;
    }
}

// The link's lower layer, SIFMAN's: its two channels are on.
void set_sif(void) {
    DPCR2 = DPCR2 | CHANNELS_ON;
    DMACEN = 1;
    DICR = INTERRUPTS_ON;
}

// Its layer of commands, SIFCMD's: the way in has a handler, the EE is told where commands
// go, and the first is let in.
void set_commands(void) {
    DICR2 = (DICR2 & 0x00FFFFFF) | TAG_INTERRUPT;
    lib_register_handler(43, 1, sif_interrupt, 0);
    lib_enable_line(43);
    SMCOM = (u32)incoming & 0x00FFFFFF;
    let_in();
    SMFLG = LINK_UP | COMMANDS_UP;
}

// The last of the boot list's: the EE is told the IOP is up. Sony's was seen to tell it
// before its list was through; the core's servers are all there by now, so a program that
// waits for this can ask at once.
void sif_started(void) {
    SMFLG = STARTED;
}
