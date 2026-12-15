// The IOP's end of the link to the EE: the registers both read, the two DMA channels, and
// what a program's library sends over them, commands and remote calls. The packets' layouts
// are PS2SDK's public ones (sifcmd.h, sifrpc-common.h), and what Sony's modules send back was
// watched with scripts/wire (docs/history/sif-and-iop.md).
//
// A command from the EE arrives in `incoming`, whose address the EE reads from the link, and
// is answered in the interrupt it raises, as a module's command handlers expect. A remote
// call isn't: it's passed to a thread. One for a server of the core's own goes in a line that
// the core's serving thread takes from in turn, and one for a module's server goes to the
// queue that server is on, whose thread is woken (the layer for modules, at the end).
// Anything sent to the EE waits for what was sent before it to have gone, with interrupts
// off, since the interrupt sends too.

#include "core.h"
#include "handed.h"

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
    // The registers' values are as Sony's IOP was watched writing them (docs/history/sif-and-iop.md)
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
    CALL_END = 0x80000008,
    BIND = 0x80000009,
    CALL = 0x8000000A,
    FETCH = 0x8000000C, // Memory is asked for from the other side
    SYSTEM = 0x80000000, SYSTEM_HANDLERS = 32,
};

static u32 own_incoming[PACKET_WORDS] __attribute__((aligned(16), section(".bss.incoming"))); // core.ld
static u32* incoming = own_incoming; // But see set_commands

static u32 ee_buffer;   // Where the EE takes commands
static u32 numbers[32]; // What SET_NUMBER sets
static volatile u32 fetched;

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

// Memory from the EE's: asks, and waits for it. `about` is the caller's, for Sony's own use
// of it, and `mode` whether to wait, which this always does.
s32 lib_fetch(void* about, u32 from, void* to, u32 bytes, s32 mode) {
    (void)about;
    (void)mode;
    static u32 asked;
    const u32 words[12] = {2, (u32)out_packet & 0x00FFFFFF, ++asked, (u32)&fetched & 0x00FFFFFF,
                           from, (u32)to & 0x00FFFFFF, bytes};
    fetched = 0;
    command(FETCH, 0, words, 12, 0, 0, 0);
    while (!fetched) { // The interrupt sees its end come
    }
    return 0;
}

// --- What a module has given the core: its handlers for commands of its own, and its
// servers, each on a queue that a thread of the module's serves. The structures are the
// module's own memory, in PS2SDK's public layouts (sifcmd-common.h, sifrpc-common.h).

struct Handler {
    void (*function)(void* packet, void* given);
    void* given;
};
struct Queue;

static struct Handler* handlers;
static struct Handler system_handlers[SYSTEM_HANDLERS]; // For commands with the top bit set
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

// --- The IOP as the caller of a server on the EE (tests/modules/client). The client's
// record is PS2SDK's public SifRpcClientData_t: four words that are the library's own, of
// which the third here holds the thread that waits, then a word for a command, the server's
// two buffers on the EE, a function to call at a call's end and what to give it, and the
// server as the EE knows it.

enum { C_WAITER = 2, C_BUFFER = 5, C_SECOND_BUFFER = 6, C_END = 7, C_END_GIVEN = 8, C_SERVER = 9, NO_WAIT = 1 };

static void client_ended(const u32* packet) {
    u32* client = (u32*)packet[7];
    if (packet[8] == BIND) {
        client[C_SERVER] = packet[9];
        client[C_BUFFER] = packet[10];
        client[C_SECOND_BUFFER] = packet[11];
    } else if (client[C_END]) {
        ((void (*)(void*))client[C_END])((void*)client[C_END_GIVEN]);
    }
    const u32 waiter = client[C_WAITER];
    client[C_WAITER] = 0;
    if (waiter) {
        core_wake((s32)waiter);
    }
}

// sceSifBindRpc: the EE is asked for a server by its number, and answers with what calls to
// it name, or nothing when it has none. It returned 0 either way.
s32 lib_bind_server(u32* client, u32 id, u32 mode) {
    client[C_SERVER] = 0;
    client[C_END] = 0;
    client[C_WAITER] = mode & NO_WAIT ? 0 : (u32)lib_thread_id();
    const u32 words[5] = {0, 0, 0, (u32)client, id};
    command(BIND, 0, words, 5, 0, 0, 0);
    if (!(mode & NO_WAIT)) {
        core_wait();
    }
    return 0;
}

// sceSifCallRpc: what's sent goes to the server's buffer on the EE with the call, and its
// answer comes into `answer`. With no waiting and no function for the end, the EE is told
// it needn't say when it's done.
s32 lib_call_server(u32* client, u32 number, u32 mode, const void* sent, u32 size, void* answer,
                    u32 answer_size, void* at_end, void* given) {
    client[C_END] = (u32)at_end;
    client[C_END_GIVEN] = (u32)given;
    client[C_WAITER] = mode & NO_WAIT ? 0 : (u32)lib_thread_id();
    const u32 told = !((mode & NO_WAIT) && !at_end);
    const u32 words[10] = {0, 0, 0, (u32)client, number, size, (u32)answer, answer_size, told,
                           client[C_SERVER]};
    command(CALL, 0, words, 10, sent, client[C_BUFFER], size);
    if (!(mode & NO_WAIT)) {
        core_wait();
    }
    return 0;
}

// --- What comes in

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
            system_flag(0x100, 0);
        } else {
            system_flag(0x800, 0); // Remote calls are wanted: the EE waits for its number 0 to be set
            const u32 words[2] = {0, 1};
            command(SET_NUMBER, 0, words, 2, 0, 0, 0);
        }
        break;
    case GIVE_BACK: give_back(); break;
    case CALL_END:
        if (packet[8] == FETCH) {
            fetched = 1;
        } else if (packet[8] == BIND || packet[8] == CALL) {
            client_ended(packet);
        }
        break;
    case BIND: {
        const struct Served* server = served(packet[8], 0);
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
    case CALL: { // Its queue's thread makes the call
        struct Served* server = served(0, packet[13]);
        if (!server) {
            say("tabula: a call to a server the IOP hasn't got\n");
            break;
        }
        server->client = packet[7];
        server->number = (s32)packet[8];
        server->size = (s32)packet[9];
        server->answer_to = packet[10];
        server->answer_size = (s32)packet[11];
        server->next = 0;
        struct Queue* queue = server->queue;
        if (queue->last) {
            queue->last->next = server;
        } else {
            queue->first = server;
        }
        queue->last = server;
        lib_wakeup_thread(queue->thread);
        break;
    }
    case FETCH: {
        const u32 words[12] = {0, packet[5], 0, packet[7], FETCH};
        command(CALL_END, 0, words, 12, (const void*)(packet[8] | 0x80000000), packet[9],
                packet[10]);
        break;
    }
    default:
        if (packet[2] - SYSTEM < SYSTEM_HANDLERS && system_handlers[packet[2] - SYSTEM].function) {
            const struct Handler* handler = &system_handlers[packet[2] - SYSTEM];
            handler->function(packet, handler->given);
            break;
        }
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
    if ((u32)id - SYSTEM < SYSTEM_HANDLERS) {
        system_handlers[(u32)id - SYSTEM].given = given;
        system_handlers[(u32)id - SYSTEM].function = function;
    } else if ((u32)id < handlers_count) {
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

// sceSifRemoveRpc: a server is taken off its queue. The server, or nothing if it wasn't there.
struct Served* lib_remove_server(struct Served* server, struct Queue* queue) {
    const u32 status = interrupts_off();
    struct Served* found = 0;
    for (struct Served** at = &queue->servers; *at; at = &(*at)->link) {
        if (*at == server) {
            *at = server->link;
            found = server;
            break;
        }
    }
    interrupts_back(status);
    return found;
}

// sceSifRemoveRpcQueue: nothing if the queue wasn't there. When it was, Sony's returned
// something that was neither the queue nor nothing, which wasn't identified; this returns
// the queue that was next to it, and the queue itself if it was the only one.
struct Queue* lib_remove_queue(struct Queue* queue) {
    const u32 status = interrupts_off();
    struct Queue* answer = 0;
    for (struct Queue** at = &queues; *at; at = &(*at)->next) {
        if (*at == queue) {
            *at = queue->next;
            answer = queue->next ? queue->next : queues ? queues : queue;
            break;
        }
    }
    interrupts_back(status);
    return answer;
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
    if ((u32)id - SYSTEM < SYSTEM_HANDLERS) {
        system_handlers[(u32)id - SYSTEM].function = 0;
    } else if ((u32)id < handlers_count) {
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
    let_in(); // What comes says itself where it goes, so the way in needs no buffer yet
    SMFLG = LINK_UP; // As Sony's was seen to say here, before any layer of commands
}

// Its layer of commands, SIFCMD's: the way in has a handler, the EE is told where commands
// go, and the first is let in.
void set_commands(void) {
    DICR2 = (DICR2 & 0x00FFFFFF) | TAG_INTERRUPT;
    lib_register_handler(43, 1, sif_interrupt, 0);
    lib_enable_line(43);
    if (((u32)own_incoming & 0x00FFFFFF) != COMMANDS_KEPT) {
        stop("the core's place for commands isn't where it was built to be");
    }
    if (HANDED->magic == WAS_HANDED && HANDED->commands && HANDED->commands != COMMANDS_KEPT) {
        // Where the EE still sends them (handed.h), when that's in what the core lends
        const u32 at = 0x80000000 | HANDED->commands;
        if (!lib_allocate(2, (at & 0xFF) + sizeof own_incoming, (void*)(at & ~0xFFu))) {
            stop("handed an IOP whose place for commands the core can't keep");
        }
        incoming = (u32*)at;
    }
    SMCOM = (u32)incoming & 0x00FFFFFF;
    SMFLG = COMMANDS_UP;
}

// The last of the boot list's: the EE is told the IOP is up. Sony's was seen to tell it
// before its list was through; the core's servers are all there by now, so a program that
// waits for this can ask at once.
void sif_started(void) {
    SMFLG = STARTED;
}
