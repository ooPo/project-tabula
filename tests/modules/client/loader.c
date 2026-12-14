// The EE's half of the watch of the IOP as a caller: it serves a server of its own, which
// module.c's module binds and calls, and loads that module from host:. The server answers
// with what it was sent, each word with the call's number added.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

enum { SERVER = 0x7AB02A };

static SifRpcDataQueue_t queue;
static SifRpcServerData_t server;
static u32 buffer[16] __attribute__((aligned(64)));
static u8 stack[0x2000] __attribute__((aligned(16)));
static volatile int calls;

static void* serves(int number, void* data, int size) {
    u32* words = data;
    for (int i = 0; i < size / 4 && i < 16; ++i) {
        words[i] += (u32)number;
    }
    ++calls;
    return data;
}

static void serving(void* arg) {
    (void)arg;
    SifSetRpcQueue(&queue, GetThreadId());
    SifRegisterRpc(&server, SERVER, serves, buffer, NULL, NULL, &queue);
    SifRpcLoop(&queue);
}

int main(void) {
    printf("watch: loading\n");
    SifInitRpc(0);
    ee_thread_t thread = {0};
    thread.func = serving;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 40;
    StartThread(CreateThread(&thread), NULL);
    SifLoadFileInit();
    const int id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: load-returned-a-number %d, and the EE's server was called %d times\n", id > 0, calls);
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
