// What Sony's IOP does when a module calls a server on the EE, and when it takes a server
// or a queue of its own away again, seen in the emulator: watched, not measured
// (docs/design.md). The network's manager asks for these (docs/history/monitor.md). The EE's half,
// loader.c, has the server: it answers what it was sent with the call's number added to
// each word.

#include <loadcore.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <stdio.h>
#include <thbase.h>

enum { SERVER = 0x7AB02A, NOBODY = 0x7AB02B };

static SifRpcClientData_t client, nobody;
static unsigned int sent[16], back[16];
static volatile int ended;
static void* ended_with;

static void at_end(void* given) {
    ended_with = given;
    ++ended;
}

static void* serves(int number, void* data, int size) {
    return data;
}

int _start(int argc, char* argv[]) {
    int i, result;

    sceSifInitRpc(0);
    result = sceSifBindRpc(&client, SERVER, 0);
    printf("watch: bind-returns %d, and the server is known %d, its buffer %d\n", result, client.server != 0,
           client.buf != 0);
    result = sceSifBindRpc(&nobody, NOBODY, 0);
    printf("watch: bind-to-no-server returns %d, and the server is known %d\n", result, nobody.server != 0);

    for (i = 0; i < 16; ++i) {
        sent[i] = 0x100 * (unsigned)i;
        back[i] = 0xAAAA;
    }
    result = sceSifCallRpc(&client, 7, 0, sent, 32, back, 32, 0, 0);
    printf("watch: call-returns %d and brings %x %x %x, and past what was asked for %x\n", result, back[0],
           back[1], back[7], back[8]);
    result = sceSifCallRpc(&client, 3, 0, sent, 16, back, 8, 0, 0);
    printf("watch: a call that asks for less brings %x %x, and leaves %x\n", back[0], back[1], back[2]);
    result = sceSifCallRpc(&client, 1, 0, sent, 0, back, 0, 0, 0);
    printf("watch: a call with nothing sent or brought returns %d\n", result);
    result = sceSifCallRpc(&client, 5, 0, sent, 16, back, 16, at_end, (void*)0x5150);
    printf("watch: a call with a function for its end returns %d, the function was called %d times with %x, and it brings %x\n",
           result, ended, (unsigned)ended_with, back[1]);
    ended = 0;
    back[1] = 0xAAAA;
    result = sceSifCallRpc(&client, 9, SIF_RPC_M_NOWAIT, sent, 16, back, 16, at_end, (void*)0x6160);
    printf("watch: a call that doesn't wait returns %d\n", result);
    for (i = 0; i < 200 && !ended; ++i) {
        DelayThread(1000);
    }
    printf("watch: and later its end's function was called %d times with %x, and it brought %x\n", ended,
           (unsigned)ended_with, back[1]);

    // --- A server and a queue of this module's own, taken away again
    {
        static SifRpcDataQueue_t queue, other_queue;
        static SifRpcServerData_t one, two, three;
        static unsigned int room[16];
        sceSifSetRpcQueue(&queue, GetThreadId());
        sceSifSetRpcQueue(&other_queue, GetThreadId());
        sceSifRegisterRpc(&one, 0x7AB02C, serves, room, 0, 0, &queue);
        sceSifRegisterRpc(&two, 0x7AB02D, serves, room, 0, 0, &queue);
        printf("watch: remove-a-server returns the server %d\n", sceSifRemoveRpc(&one, &queue) == &one);
        printf("watch: remove-it-again returns nothing %d\n", sceSifRemoveRpc(&one, &queue) == 0);
        printf("watch: remove-one-never-registered returns nothing %d\n", sceSifRemoveRpc(&three, &queue) == 0);
        printf("watch: remove-one-from-a-queue-it-isn't-on returns nothing %d\n",
               sceSifRemoveRpc(&two, &other_queue) == 0);
        printf("watch: remove-the-other returns the server %d\n", sceSifRemoveRpc(&two, &queue) == &two);
        {
            SifRpcDataQueue_t* first = sceSifRemoveRpcQueue(&queue);
            SifRpcDataQueue_t* again = sceSifRemoveRpcQueue(&queue);
            SifRpcDataQueue_t* last = sceSifRemoveRpcQueue(&other_queue);
            printf("watch: remove-a-queue returns the queue %d, nothing %d, the other queue %d\n", first == &queue,
                   first == 0, first == &other_queue);
            printf("watch: remove-it-again returns the queue %d, nothing %d\n", again == &queue, again == 0);
            printf("watch: remove-the-other-queue returns the queue %d, nothing %d\n", last == &other_queue,
                   last == 0);
            sceSifSetRpcQueue(&queue, GetThreadId());
            first = sceSifRemoveRpcQueue(&queue);
            printf("watch: a queue set and removed with no other of this module's: returns the queue %d, nothing %d\n",
                   first == &queue, first == 0);
        }
    }
    printf("watch: module finished\n");
    return 1;
}
