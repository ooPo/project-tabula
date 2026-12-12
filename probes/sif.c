// What the kernel's SIF calls return, as far as a program can ask without breaking the link it
// prints through: the numbers SifGetReg gives, what SifSetReg does to them, what SifDmaStat
// says of ids that were never given and of a transfer before and after it's made, and the ids
// SifSetDma gives. The one transfer made is a program's ordinary one: 64 bytes to memory the
// IOP's heap service lent for it.
//
// Not asked: SifStopDma, SifSetDChain, a transfer of nothing or to nowhere, and writing the
// numbers both processors read. Each could end the session with whatever loaded the probe.

#include "probe.h"

#include <iopheap.h>
#include <sifrpc.h>

enum { K_SifDmaStat = 0x76, K_SifSetDma = 0x77, K_SifSetReg = 0x79, K_SifGetReg = 0x7A };

struct Transfer {
    void* from;
    void* to;
    s32 size;
    s32 attributes;
};

static u8 sent[64] __attribute__((aligned(64)));
static char names[16][32];

int main(void) {
    static const u32 numbers[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x80000000, 0x80000001, 0x80000002,
                                    0x80000003, 0x8000001F, 0x80000020, 0x7FFFFFFF};
    static const char digits[] = "0123456789abcdef";
    struct Transfer transfer;
    s32 first, second, stat, kept;
    void* lent;
    int i, waited;

    for (i = 0; i < 16; ++i) {
        // Each as the loader left it: "get-<number>-as-started"
        char* to = names[i];
        const char* start = "get-";
        int shift;
        while (*start) {
            *to++ = *start++;
        }
        for (shift = 28; shift >= 0; shift -= 4) {
            *to++ = digits[(numbers[i] >> shift) & 15];
        }
        start = "-as-started";
        while (*start) {
            *to++ = *start++;
        }
        *to = 0;
        note(names[i], SYS1(K_SifGetReg, numbers[i]));
    }

    // --- SifSetReg, on a number above the two that the processors' libraries use
    kept = SYS1(K_SifGetReg, 0x8000001F);
    note("set-8000001f-returns", SYS2(K_SifSetReg, 0x8000001F, 0x1234));
    note("get-8000001f-after-set", SYS1(K_SifGetReg, 0x8000001F));
    SYS2(K_SifSetReg, 0x8000001F, kept);
    note("set-80000020-returns", SYS2(K_SifSetReg, 0x80000020, 0x1234));
    note("get-80000020-after-set", SYS1(K_SifGetReg, 0x80000020));
    note("set-8-returns", SYS2(K_SifSetReg, 8, 0x1234));
    note("get-8-after-set", SYS1(K_SifGetReg, 8));

    // --- SifDmaStat of ids nothing was given
    note("stat-of-0", SYS1(K_SifDmaStat, 0));
    note("stat-of-minus-1", SYS1(K_SifDmaStat, -1));
    note("stat-of-0x12345678", SYS1(K_SifDmaStat, 0x12345678));

    // --- One transfer, and another
    SifInitRpc(0);
    SifInitIopHeap();
    lent = SifAllocIopHeap(64);
    note("iop-heap-lent-memory", lent != 0);
    if (lent) {
        for (i = 0; i < 64; ++i) {
            sent[i] = (u8)i;
        }
        FlushCache(0);
        transfer.from = sent, transfer.to = lent, transfer.size = 64, transfer.attributes = 0;
        first = sys(K_SifSetDma, (u32)&transfer, 1, 0, 0);
        stat = SYS1(K_SifDmaStat, first);
        note("set-dma-id-is-not-0", first != 0);
        note("stat-at-once-is-not-negative", stat >= 0);
        for (waited = 0; waited < 1000000 && SYS1(K_SifDmaStat, first) >= 0; ++waited) {
        }
        note("stat-turns-negative", SYS1(K_SifDmaStat, first) < 0);
        note("stat-when-done", SYS1(K_SifDmaStat, first));
        second = sys(K_SifSetDma, (u32)&transfer, 1, 0, 0);
        for (waited = 0; waited < 1000000 && SYS1(K_SifDmaStat, second) >= 0; ++waited) {
        }
        note("second-id-differs", second != first);
        note("first-id-as-started", first);
        note("second-id-as-started", second);
        note("stat-of-first-after-second", SYS1(K_SifDmaStat, first));
        SifFreeIopHeap(lent);
    }

    report("sif");
    for (;;) {
        SleepThread();
    }
    return 0;
}
