// What the kernel does with a program's handlers for a DMA channel's end, asked with channel
// 9, which copies from memory to the scratchpad and touches nothing outside the EE: what
// adding, removing, enabling and disabling return, what a handler is called with, the order
// of two, what a return of -1 does, and what becomes of a transfer that ends while its
// channel's interrupt is disabled.
//
// This can stop a console: it's run there with a hand near the reset button.

#include "probe.h"

enum {
    K_AddDmacHandler = 0x12, K_RemoveDmacHandler = 0x13, K_EnableDmac = 0x16,
    K_DisableDmac = 0x17,
};
enum { TO_SCRATCHPAD = 9 };

#define D9_CHCR (*(volatile u32*)0x1000D400)
#define D9_MADR (*(volatile u32*)0x1000D410)
#define D9_QWC (*(volatile u32*)0x1000D420)
#define D9_SADR (*(volatile u32*)0x1000D480)
#define D_STAT (*(volatile u32*)0x1000E010)
#define SCRATCHPAD ((volatile u32*)0x70000000)

static u32 source[16] __attribute__((aligned(64)));
static volatile int calls_a, calls_b;
static volatile u32 seen_channel, seen_status, seen_stat;
static volatile int order[4], ordered;
static volatile int b_returns;

static int handler_a(int channel) {
    u32 status;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    seen_channel = (u32)channel;
    seen_status = status;
    seen_stat = D_STAT;
    if (ordered < 4) {
        order[ordered++] = 1;
    }
    ++calls_a;
    return 0;
}

static int handler_b(int channel) {
    (void)channel;
    if (ordered < 4) {
        order[ordered++] = 2;
    }
    ++calls_b;
    return b_returns;
}

// Copies four quadwords to the scratchpad, and gives the transfer and any handler time.
static void transfer(u32 first) {
    volatile int spin;
    int i;
    for (i = 0; i < 16; ++i) {
        source[i] = first + (u32)i;
    }
    SYS1(0x64, 0); // FlushCache: the words are in memory before the DMA reads them
    D9_MADR = (u32)source;
    D9_SADR = 0;
    D9_QWC = 4;
    D9_CHCR = 0x100;
    for (spin = 0; spin < 2000000; ++spin) {
    }
}

int main(void) {
    s32 a, b, enabled, removed_first, removed_second;
    int before;

    a = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)handler_a, 0, 0);
    note("add-returns-an-id", a >= 0);
    enabled = SYS1(K_EnableDmac, TO_SCRATCHPAD);
    note("enable-returns-as-started", enabled);
    note("enable-again-returns", SYS1(K_EnableDmac, TO_SCRATCHPAD));

    // --- One handler
    transfer(0x1000);
    note("transfer-arrived", SCRATCHPAD[0] == 0x1000 && SCRATCHPAD[15] == 0x100F);
    note("transfer-count-left", (s32)D9_QWC);
    note("transfer-still-started", (D9_CHCR >> 8) & 1);
    note("handler-calls", calls_a);
    note("handler-a0", (s32)seen_channel);
    // Status: 0x10 the user-mode bit, 0x02 EXL (in an exception), 0x01 IE, 0x10000 EIE
    note("handler-status-mode-bits", (s32)(seen_status & 0x1001F));
    note("handler-saw-the-channel's-bit-in-stat", (seen_stat >> TO_SCRATCHPAD) & 1);
    note("the-channel's-bit-in-stat-afterwards", (D_STAT >> TO_SCRATCHPAD) & 1);

    // --- A second, added with 0 for where it goes, then one added with -1
    b = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)handler_b, 0, 0);
    note("add-second-minus-first", b - a);
    ordered = 0;
    transfer(0x2000);
    note("added-with-0-order", order[0] * 10 + order[1]);
    b_returns = -1;
    before = calls_a;
    transfer(0x3000);
    note("calls-of-the-later-handler-when-one-returned-minus-1", calls_a - before);
    b_returns = 0;
    removed_second = SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, b);
    note("remove-returns-as-started", removed_second);
    note("remove-again-returns", SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, b));
    b = sys(K_AddDmacHandler, TO_SCRATCHPAD, (u32)handler_b, (u32)-1, 0);
    ordered = 0;
    transfer(0x4000);
    note("added-with-minus-1-order", order[0] * 10 + order[1]);
    SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, b);

    // --- Disabled: a transfer ends with nobody told
    note("disable-returns", SYS1(K_DisableDmac, TO_SCRATCHPAD));
    note("disable-again-returns", SYS1(K_DisableDmac, TO_SCRATCHPAD));
    before = calls_a;
    transfer(0x5000);
    note("disabled-transfer-arrived", SCRATCHPAD[0] == 0x5000);
    note("calls-while-disabled", calls_a - before);
    note("the-channel's-bit-in-stat-while-disabled", (D_STAT >> TO_SCRATCHPAD) & 1);
    note("enable-after-disable-returns", SYS1(K_EnableDmac, TO_SCRATCHPAD));
    {
        volatile int spin;
        for (spin = 0; spin < 2000000; ++spin) {
        }
    }
    note("calls-for-the-ended-transfer-once-enabled", calls_a - before);
    note("the-channel's-bit-in-stat-once-enabled", (D_STAT >> TO_SCRATCHPAD) & 1);

    // --- Put back as found
    if (enabled) {
        SYS1(K_DisableDmac, TO_SCRATCHPAD);
    }
    D_STAT = 1u << TO_SCRATCHPAD; // Writing a channel's bit clears it
    removed_first = SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, a);
    note("remove-with-one-more-left-returns-more-by", removed_second - removed_first);
    note("remove-never-added-returns", SYS2(K_RemoveDmacHandler, TO_SCRATCHPAD, 100));

    report("dmac");
    for (;;) {
        SleepThread();
    }
    return 0;
}
