// What Sony's IOP does with the calls of the link's lower layer, sifman, seen in the
// emulator: watched, not measured (docs/design.md). The module is given two addresses in
// the EE's memory, sends memory to them, and says what each call returns; the EE's half,
// loader.c, sets a flag for it to find first and says what arrived. Only calls that leave
// the link as it was are made: the layer of commands above goes on using it.

#include <intrman.h>
#include <loadcore.h>
#include <sifman.h>
#include <stdio.h>
#include <thbase.h>

enum { FROM_THE_EE = 0x00400000, TO_THE_EE = 0x00800000 }; // Bits nothing else was seen to use

static u8 first[64] __attribute__((aligned(16)));
static u8 second[40] __attribute__((aligned(16)));

static u32 number(const char* text) {
    u32 value = 0;
    for (; *text; ++text) {
        value = value * 16 + (u32)(*text <= '9' ? *text - '0' : *text - 'a' + 10);
    }
    return value;
}

static int send(SifDmaTransfer_t* transfers, int count) {
    int state;
    CpuSuspendIntr(&state);
    const int id = sceSifSetDma(transfers, count);
    const int at_once = sceSifDmaStat(id);
    CpuResumeIntr(state);
    printf("watch: send-of-%d returned-a-number %d, asked-at-once-not-ended %d\n", count, id != 0,
           at_once >= 0);
    DelayThread(2000);
    printf("watch: asked-after-a-while %d\n", sceSifDmaStat(id));
    return id;
}

int _start(int argc, char* argv[]) {
    const u32 to = argc > 1 ? number(argv[1]) : 0;
    printf("watch: the link is up %d\n", sceSifCheckInit());
    printf("watch: the EE's buffer has an address %d, and the IOP's %d\n", sceSifGetMainAddr() != 0,
           sceSifGetSubAddr() != 0);
    printf("watch: the EE's flag is found %d\n", (sceSifGetMSFlag() & FROM_THE_EE) != 0);
    sceSifSetMSFlag(FROM_THE_EE);
    printf("watch: and after the IOP sets it %d\n", (sceSifGetMSFlag() & FROM_THE_EE) != 0);
    printf("watch: the IOP's flag before %d\n", (sceSifGetSMFlag() & TO_THE_EE) != 0);
    sceSifSetSMFlag(TO_THE_EE);
    printf("watch: and after the IOP sets it %d\n", (sceSifGetSMFlag() & TO_THE_EE) != 0);

    for (unsigned i = 0; i < sizeof first; ++i) {
        first[i] = (u8)(i * 3 + 1);
    }
    for (unsigned i = 0; i < sizeof second; ++i) {
        second[i] = (u8)(200 - i);
    }
    static SifDmaTransfer_t one, two[2];
    one = (SifDmaTransfer_t){first, (void*)to, 64, 0};
    const int a = send(&one, 1);
    two[0] = (SifDmaTransfer_t){second, (void*)(to + 64), 40, 0}; // Not a count of sixteens
    two[1] = (SifDmaTransfer_t){first, (void*)(to + 128), 16, 0};
    const int b = send(two, 2);
    printf("watch: the second send's number is another %d\n", a != b);
    printf("watch: asked-of-a-number-never-given %d\n", sceSifDmaStat(0x12345));
    return MODULE_RESIDENT_END;
}
