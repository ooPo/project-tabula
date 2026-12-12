// What the kernel says of a transfer to the IOP: the ids SifSetDma gives and what SifDmaStat
// says of them. The one transfer made, twice, is a program's ordinary one: 64 bytes to memory
// the IOP's heap service lent for it. So it needs an IOP that answers a program's library.
//
// Not asked: a transfer of nothing or to nowhere, which could end the session with whatever
// loaded the probe.

#include "probe.h"

#include <iopheap.h>
#include <sifrpc.h>

enum { K_SifDmaStat = 0x76, K_SifSetDma = 0x77 };

struct Transfer {
    void* from;
    void* to;
    s32 size;
    s32 attributes;
};

static u8 sent[64] __attribute__((aligned(64)));

int main(void) {
    struct Transfer transfer;
    s32 first, second, stat;
    void* lent;
    int i, waited;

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

    report("sifdma");
    for (;;) {
        SleepThread();
    }
    return 0;
}
