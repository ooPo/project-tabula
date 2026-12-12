// What Sony's kernel does in the SIF calls a console isn't asked for, since each could end the
// session with its loader: seen in the emulator, by the registers a program can read. It's the
// fallback's instrument (docs/design.md): what it prints is watched, not measured.

#include <iopheap.h>
#include <kernel.h>
#include <sifrpc.h>
#include <stdio.h>
#include <tamtypes.h>

s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\nmove $3, $4\nmove $4, $5\n"
    "move $5, $6\nmove $6, $7\nmove $7, $8\nsyscall\njr $31\nnop\n.set pop\n");

#define R(address) (*(volatile u32*)(address))
enum { D5_CHCR = 0x1000C000, D5_MADR = 0x1000C010, D5_QWC = 0x1000C020,
       D6_CHCR = 0x1000C400, D6_MADR = 0x1000C410, D6_QWC = 0x1000C420, D6_TADR = 0x1000C430,
       D_STAT = 0x1000E010, MSCOM = 0x1000F200, SMCOM = 0x1000F210, MSFLG = 0x1000F220,
       SMFLG = 0x1000F230 };

struct Transfer {
    void* from;
    void* to;
    s32 size;
    s32 attributes;
};

static u8 sent[0x10000] __attribute__((aligned(64)));
static struct { const char* what; u32 value; } kept[128];
static int count;
static void note(const char* what, u32 value) {
    kept[count].what = what, kept[count].value = value, ++count;
}
static void registers(const char* when) {
    static char names[16][12][48];
    static int round;
    static const char* const which[12] = {"d5-chcr", "d5-madr", "d5-qwc", "d6-chcr", "d6-madr",
        "d6-qwc", "d6-tadr", "d-stat", "mscom", "smcom", "msflg", "smflg"};
    static const u32 where[12] = {D5_CHCR, D5_MADR, D5_QWC, D6_CHCR, D6_MADR, D6_QWC, D6_TADR,
        D_STAT, MSCOM, SMCOM, MSFLG, SMFLG};
    int i;
    for (i = 0; i < 12; ++i) {
        u32 value = R(where[i]);
        if (i == 7) {
            value &= 0xFFFF0000; // The masks alone: the flags come and go
        }
        snprintf(names[round][i], sizeof names[round][i], "%s %s", when, which[i]);
        note(names[round][i], value);
    }
    ++round;
}

int main(void) {
    struct Transfer transfer, two[2];
    void* lent;
    s32 id, other;
    int i;

    SifInitRpc(0);
    SifInitIopHeap();
    lent = SifAllocIopHeap(sizeof sent);
    registers("as-started");

    // The numbers both processors read
    note("set 1 returns", sys(0x79, 1, 0x12340000, 0, 0));
    note("then get 1", sys(0x7A, 1, 0, 0, 0));
    note("then mscom", R(MSCOM));
    note("set 2 returns", sys(0x79, 2, 0x56780000, 0, 0));
    note("then get 2", sys(0x7A, 2, 0, 0, 0));
    note("then smcom", R(SMCOM));
    note("set 3 0x100 returns", sys(0x79, 3, 0x100, 0, 0));
    note("then get 3", sys(0x7A, 3, 0, 0, 0));
    note("then msflg", R(MSFLG));
    note("set 4 0x100 returns", sys(0x79, 4, 0x100, 0, 0));
    note("then get 4", sys(0x7A, 4, 0, 0, 0));
    note("then smflg", R(SMFLG));
    note("set 0x80000000 returns", sys(0x79, 0x80000000, 0x4321, 0, 0));
    note("then get 0x80000000", sys(0x7A, 0x80000000, 0, 0, 0));
    note("then smcom again", R(SMCOM));
    sys(0x79, 0x80000000, R(SMCOM), 0, 0);

    // Transfers: of nothing, a long one asked about at once, two in a call, two calls
    transfer.from = sent, transfer.to = lent, transfer.size = sizeof sent, transfer.attributes = 0;
    note("set-dma of no transfers returns", sys(0x77, (u32)&transfer, 0, 0, 0));
    id = sys(0x77, (u32)&transfer, 1, 0, 0);
    note("long: stat at once", sys(0x76, id, 0, 0, 0));
    note("long: d6-chcr at once", R(D6_CHCR));
    other = sys(0x77, (u32)&transfer, 1, 0, 0);
    note("second while the first goes: id less the first's", other - id);
    note("second: stat of the first", sys(0x76, id, 0, 0, 0));
    note("second: stat of the second", sys(0x76, other, 0, 0, 0));
    for (i = 0; i < 4000000 && sys(0x76, other, 0, 0, 0) >= 0; ++i) {
    }
    note("second: stat in the end", sys(0x76, other, 0, 0, 0));
    two[0] = transfer, two[0].size = 64;
    two[1] = two[0];
    other = sys(0x77, (u32)two, 2, 0, 0);
    note("two in a call: id's low byte", other & 0xFF);
    for (i = 0; i < 4000000 && sys(0x76, other, 0, 0, 0) >= 0; ++i) {
    }
    transfer.size = 60;
    id = sys(0x77, (u32)&transfer, 1, 0, 0);
    note("60 bytes: id less the last", id - other);
    for (i = 0; i < 4000000 && sys(0x76, id, 0, 0, 0) >= 0; ++i) {
    }
    registers("after-transfers");

    // The two that stop and start the way back
    note("set-dchain returns", sys(0x78, 0, 0, 0, 0));
    registers("after-set-dchain");
    note("stop-dma returns", sys(0x6B, 0, 0, 0, 0));
    registers("after-stop-dma");
    note("set-dchain again returns", sys(0x78, 0, 0, 0, 0));
    registers("after-set-dchain-again");

    for (i = 0; i < count; ++i) {
        printf("watch: %s %08x\n", kept[i].what, (unsigned)kept[i].value);
    }
    printf("watch: finished\n");
    for (;;) {
        SleepThread();
    }
    return 0;
}
