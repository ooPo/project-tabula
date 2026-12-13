// What Sony's IOP does with a module's commands and servers, the calls of `sifcmd`, seen in
// the emulator: watched, not measured (docs/design.md). The EE's half, loader.c, sends the
// commands and makes the calls; this half says what reached it.
//
// A handler runs where printing isn't safe, so it writes down what it saw, and the server's
// call 1 prints what's written. Every line is printed before an answer the EE waits for, so
// the two halves' lines come in one order whatever the timing.

#include <intrman.h>
#include <loadcore.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <stdio.h>
#include <sysclib.h>
#include <thbase.h>

enum { TO_IOP = 0x10, TO_EE = 0x11, SERVER = 0x7AB01A, SECOND = 0x7AB01B };

struct Packet {
    u32 header[4];
    u32 words[4];
};

struct Seen {
    u32 packet[8];
    void* given;
    int in_interrupt;
    u32 sent;
    u32 landed; // What was at the landing place when the handler ran
};

static SifCmdHandlerData_t table[32];
static u32 landing[16] __attribute__((aligned(16)));
static struct Seen seen[8];
static int seen_count;
static struct Packet answer __attribute__((aligned(16)));
static struct Packet from_thread __attribute__((aligned(16)));
static u32 to_ee[16] __attribute__((aligned(16)));

static void handler(void* data, void* given) {
    struct Seen* s = &seen[seen_count++ & 7];
    memcpy(s->packet, data, sizeof s->packet);
    s->given = given;
    s->in_interrupt = QueryIntrContext();
    s->landed = landing[0];
    answer.words[0] = s->packet[4] + 1;
    answer.words[1] = (u32)landing;
    answer.words[2] = landing[0];
    answer.words[3] = landing[15];
    s->sent = isceSifSendCmd(TO_EE, &answer, sizeof answer, 0, 0, 0);
}

static u8 buffer[64] __attribute__((aligned(16)));
static u8 another[64] __attribute__((aligned(16)));
static u8 second_buffer[64] __attribute__((aligned(16)));

static void* serve(int number, void* data, int size) {
    u32* words = data;
    printf("watch: server called with number %d size %d, its own buffer %d, in-interrupt %d, "
           "words %08x %08x\n",
           number, size, data == buffer, QueryIntrContext(), (unsigned)words[0], (unsigned)words[1]);
    switch (number) {
    case 1: // Says what the handlers saw
        for (int i = 0; i < seen_count; ++i) {
            struct Seen* s = &seen[i];
            if (s->packet[3] == 0x0F711) { // The header alone: the rest is nobody's
                memset(&s->packet[4], 0, 16);
            }
            printf("watch: handler saw size %d data-size %d to-landing %d command %08x option "
                   "%08x words %08x %08x %08x %08x\n",
                   (int)(s->packet[0] & 0xFF), (int)(s->packet[0] >> 8),
                   s->packet[1] == (u32)landing, (unsigned)s->packet[2], (unsigned)s->packet[3],
                   (unsigned)s->packet[4], (unsigned)s->packet[5], (unsigned)s->packet[6],
                   (unsigned)s->packet[7]);
            printf("watch: handler given %08x in-interrupt %d landed %08x send-returned-nonzero "
                   "%d\n",
                   (unsigned)s->given, s->in_interrupt, (unsigned)s->landed, s->sent != 0);
        }
        seen_count = 0;
        break;
    case 2: // Answers in the buffer it was given
        words[0] += 0x1000;
        words[1] += 0x2000;
        break;
    case 3: // Answers from somewhere else
        memset(another, 0, sizeof another);
        ((u32*)another)[0] = 0xA207E4;
        ((u32*)another)[1] = words[0];
        return another;
    case 4: // Answers with no place at all
        return 0;
    case 5: // Takes the handler away
        sceSifRemoveCmdHandler(TO_IOP);
        printf("watch: handler removed\n");
        break;
    case 6: { // Sends a command of its own from a thread, with memory ahead of it
        for (int i = 0; i < 16; ++i) {
            to_ee[i] = 0xE0000000u + (u32)i;
        }
        from_thread.words[0] = 0x7EAD;
        const u32 sent = sceSifSendCmd(TO_EE, &from_thread, sizeof from_thread, to_ee,
                                       (void*)words[0], sizeof to_ee);
        printf("watch: a thread's send returned-nonzero %d, and its packet's header after is "
               "size %d data-size %d command %08x\n",
               sent != 0, (int)(from_thread.header[0] & 0xFF), (int)(from_thread.header[0] >> 8),
               (unsigned)from_thread.header[2]);
        break;
    }
    case 7: // The registers a module may keep words in
        printf("watch: sreg 0 is %08x, 1 is %08x\n", (unsigned)sceSifGetSreg(0),
               (unsigned)sceSifGetSreg(1));
        sceSifSetSreg(1, 0x5E6);
        printf("watch: sreg 1 set and read %08x, 31 reads %08x\n", (unsigned)sceSifGetSreg(1),
               (unsigned)sceSifGetSreg(31));
        break;
    }
    return data;
}

static void* serve_second(int number, void* data, int size) {
    printf("watch: second server called with number %d size %d\n", number, size);
    ((u32*)data)[0] = 0x5EC02D;
    return data;
}

static void serving(void* arg) {
    static SifRpcDataQueue_t queue;
    static SifRpcServerData_t server;
    (void)arg;
    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, SERVER, serve, buffer, 0, 0, &queue);
    sceSifRpcLoop(&queue);
}

// The other way to serve: sleep, and take what's waiting one at a time.
static void serving_second(void* arg) {
    static SifRpcDataQueue_t queue;
    static SifRpcServerData_t server;
    (void)arg;
    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, SECOND, serve_second, second_buffer, 0, 0, &queue);
    for (;;) {
        SleepThread();
        SifRpcServerData_t* next;
        while ((next = sceSifGetNextRequest(&queue)) != 0) {
            printf("watch: next request is the second server %d\n", next == &server);
            sceSifExecRequest(next);
        }
        printf("watch: no more requests\n");
    }
}

int _start(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    sceSifInitRpc(0);
    sceSifSetCmdBuffer(table, 32);
    sceSifAddCmdHandler(TO_IOP, handler, (void*)0x61FE2);
    printf("watch: table's entry is the handler %d with what it's given %08x\n",
           table[TO_IOP].handler == handler, (unsigned)table[TO_IOP].harg);

    iop_thread_t first = {TH_C, 0, serving, 0x1000, 40};
    StartThread(CreateThread(&first), 0);
    iop_thread_t second = {TH_C, 0, serving_second, 0x1000, 41};
    StartThread(CreateThread(&second), 0);
    printf("watch: start returns\n");
    return MODULE_RESIDENT_END;
}
