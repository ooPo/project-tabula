// The EE's half of the watch of `sifcmd`: loads module.c's module from host:, sends it
// commands and calls its servers, and says what came back.

#include <kernel.h>
#include <loadfile.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

enum { TO_IOP = 0x10, TO_EE = 0x11, SERVER = 0x7AB01A, SECOND = 0x7AB01B, NOBODY = 0x7AB01C };

struct Packet {
    SifCmdHeader_t header;
    u32 words[4];
};

static volatile int came;
static u32 got[8];
static u32 got_given;

static void handler(void* packet, void* given) {
    memcpy(got, packet, sizeof got);
    got_given = (u32)given;
    came = 1;
}

static int wait_for_it(void) {
    for (volatile int i = 0; i < 3000000 && !came; ++i) {
    }
    const int did = came;
    came = 0;
    return did;
}

static u32 send[16] __attribute__((aligned(64)));
static u32 receive[16] __attribute__((aligned(64)));
static u32 extra[16] __attribute__((aligned(64)));
static u32 landing[16] __attribute__((aligned(64)));

static SifRpcClientData_t client, second, nobody;

static int bind(SifRpcClientData_t* to, int id) {
    for (int tries = 0; tries < 200; ++tries) {
        if (SifBindRpc(to, id, 0) < 0) {
            return -1;
        }
        if (to->server) {
            return tries == 0;
        }
        for (volatile int i = 0; i < 100000; ++i) {
        }
        if (id == NOBODY && tries == 3) {
            break;
        }
    }
    return -2;
}

static void call(SifRpcClientData_t* to, int number, int send_size, int receive_size) {
    memset(receive, 0x55, sizeof receive);
    const int result = SifCallRpc(to, number, 0, send, send_size, receive, receive_size, 0, 0);
    printf("watch: call %d sending %d for %d returned %d with %08x %08x %08x\n", number,
           send_size, receive_size, result, (unsigned)receive[0], (unsigned)receive[1],
           (unsigned)receive[2]);
}

int main(void) {
    printf("watch: loading\n");
    SifInitRpc(0);
    SifLoadFileInit();
    const int id = SifLoadModule("host:module.irx", 0, NULL);
    printf("watch: load-returned-a-number %d\n", id > 0);
    static SifCmdHandlerData_t table[32]; // The library has none of its own for a program's
    SifSetCmdBuffer(table, 32);
    SifAddCmdHandler(TO_EE, handler, (void*)0xEE61FE);

    // A command with nothing but its own packet.
    static struct Packet packet __attribute__((aligned(64)));
    packet.header.opt = 0x0F710;
    packet.words[0] = 100;
    packet.words[1] = 0xAAAA0001;
    packet.words[2] = 0xAAAA0002;
    packet.words[3] = 0xAAAA0003;
    SifSendCmd(TO_IOP, &packet, sizeof packet, NULL, NULL, 0);
    printf("watch: answer came %d\n", wait_for_it());
    printf("watch: answer size %d data-size %d to %08x command %08x first %d, given %08x\n",
           (int)(got[0] & 0xFF), (int)(got[0] >> 8), (unsigned)got[1], (unsigned)got[2],
           (int)got[4], (unsigned)got_given);
    void* const iop_landing = (void*)got[5];
    printf("watch: the IOP's landing place has an address %d, and held %08x\n",
           iop_landing != NULL, (unsigned)got[6]);

    // A command with memory ahead of it: is the memory there when the handler runs?
    for (int i = 0; i < 16; ++i) {
        extra[i] = 0xDA7A0000u + (u32)i;
    }
    packet.words[0] = 200;
    SifSendCmd(TO_IOP, &packet, sizeof packet, extra, iop_landing, sizeof extra);
    printf("watch: answer came %d\n", wait_for_it());
    printf("watch: answer first %d, and the landing place held %08x to %08x\n", (int)got[4],
           (unsigned)got[6], (unsigned)got[7]);

    // A command of the header alone. What a handler finds past the header then is whatever
    // was there, so the module is told by the option not to say.
    packet.header.opt = 0x0F711;
    SifSendCmd(TO_IOP, &packet, sizeof packet.header, NULL, NULL, 0);
    printf("watch: answer came %d\n", wait_for_it());

    printf("watch: bind found the server %d\n", bind(&client, SERVER) >= 0);
    call(&client, 1, 0, 0);
    send[0] = 0x11;
    send[1] = 0x22;
    call(&client, 2, 16, 16);
    call(&client, 2, 64, 8);
    call(&client, 3, 16, 16);
    call(&client, 4, 16, 16);
    call(&client, 2, 0, 16);
    call(&client, 7, 0, 0);

    printf("watch: bind found the second server %d\n", bind(&second, SECOND) >= 0);
    call(&second, 9, 16, 16);

    printf("watch: bind for a server nobody has returned %d\n", bind(&nobody, NOBODY));

    // A command from a thread of the IOP's, with memory ahead of it.
    send[0] = (u32)landing;
    SifWriteBackDCache(landing, sizeof landing);
    call(&client, 6, 16, 0);
    printf("watch: the thread's command came %d\n", wait_for_it());
    const u32* landed = (const u32*)((u32)landing | 0x20000000); // Past the cache
    printf("watch: it's size %d data-size %d to-landing %d command %08x first %08x, and "
           "landed %08x to %08x\n",
           (int)(got[0] & 0xFF), (int)(got[0] >> 8), got[1] == (u32)landing, (unsigned)got[2],
           (unsigned)got[4], (unsigned)landed[0], (unsigned)landed[15]);

    // With its handler gone, a command gets no answer.
    call(&client, 5, 0, 0);
    packet.words[0] = 300;
    SifSendCmd(TO_IOP, &packet, sizeof packet, NULL, NULL, 0);
    printf("watch: answer came with no handler %d\n", wait_for_it());
    call(&client, 1, 0, 0);

    // A command of the system's own range that nothing has a handler for: Tabula's kernel
    // sends one before a reboot (0x8000001E, ee/sif.c), which an IOP of Sony's is to pass over.
    packet.words[0] = 400;
    SifSendCmd(0x8000001E, &packet, sizeof packet, NULL, NULL, 0);
    printf("watch: after a system command nothing handles, answer came %d\n", wait_for_it());
    call(&client, 1, 0, 0);

    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
