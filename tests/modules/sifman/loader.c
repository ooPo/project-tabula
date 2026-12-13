// The EE's half of the watch of sifman: sets a flag for the module to find, loads module.c's
// module from host: with where to send, and says what arrived and what the IOP's flag says.

#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

static unsigned char arrived[192] __attribute__((aligned(64)));

static unsigned sum(const unsigned char* at, int size) {
    unsigned total = 0;
    for (int i = 0; i < size; ++i) {
        total = total * 31 + at[i];
    }
    return total;
}

int main(void) {
    char where[16];
    printf("watch: loading\n");
    SifInitRpc(0);
    SifLoadFileInit();
    unsigned char* around = (unsigned char*)((unsigned)arrived | 0x20000000); // Not by the cache
    memset(around, 0xEE, sizeof arrived);
    SifSetReg(3, 0x00400000); // The EE's flags: a bit for the module to find
    sprintf(where, "%x", (unsigned)arrived);
    const int id = SifLoadModule("host:module.irx", strlen(where) + 1, where);
    printf("watch: load-returned-a-number %d\n", id > 0);
    printf("watch: arrived first %08x second %08x after-it %02x third %08x\n", sum(around, 64),
           sum(around + 64, 40), around[64 + 40], sum(around + 128, 16));
    printf("watch: the IOP's flag as the EE reads it %d\n", (SifGetReg(4) & 0x00800000) != 0);
    printf("watch: the EE's flag after %d\n", (SifGetReg(3) & 0x00400000) != 0);
    printf("watch: all finished\n");
    SleepThread();
    return 0;
}
