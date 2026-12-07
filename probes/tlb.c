// What the kernel has in the TLB, which is all of what a program's addresses reach: each of the
// 48 entries read as it stands, with the count of those the kernel keeps for good. And what
// becomes of a thread whose function returns, which goes where the start-up code said.
//
// The entries are read in kernel mode with interrupts off, and EntryHi, which reading an entry
// changes, is put back. This can stop a console: it's run there with a hand near the reset
// button.

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_ChangeThreadPriority = 0x29, K_GetThreadId = 0x2F, K_ReferThreadStatus = 0x30,
};

extern void* _gp;

static u32 entries[48][4]; // PageMask, EntryHi, EntryLo0, EntryLo1
static char names[48 * 4][12];
static u8 stack[0x1000] __attribute__((aligned(16)));
static int ran;

static int returns(void* argument) {
    ran = (int)(u32)argument;
    return 77;
}

static void name(char* to, int index, const char* part) {
    *to++ = 't', *to++ = 'l', *to++ = 'b', *to++ = '-';
    *to++ = (char)('0' + index / 10), *to++ = (char)('0' + index % 10), *to++ = '-';
    while (*part) {
        *to++ = *part++;
    }
    *to = 0;
}

int main(void) {
    static const char* const parts[4] = {"mask", "hi", "lo0", "lo1"};
    ee_thread_t thread = {0};
    ee_thread_status_t status;
    u32 wired, kept_hi, kept_index;
    s32 id;
    int i, part;
    const s32 me = SYS0(K_GetThreadId);

    DI();
    ee_kmode_enter();
    __asm__ volatile("mfc0 %0, $6" : "=r"(wired));
    __asm__ volatile("mfc0 %0, $10" : "=r"(kept_hi));
    __asm__ volatile("mfc0 %0, $0" : "=r"(kept_index));
    for (i = 0; i < 48; ++i) {
        __asm__ volatile("mtc0 %0, $0\nsync.p\ntlbr\nsync.p" : : "r"(i));
        __asm__ volatile("mfc0 %0, $5" : "=r"(entries[i][0]));
        __asm__ volatile("mfc0 %0, $10" : "=r"(entries[i][1]));
        __asm__ volatile("mfc0 %0, $2" : "=r"(entries[i][2]));
        __asm__ volatile("mfc0 %0, $3" : "=r"(entries[i][3]));
    }
    __asm__ volatile("mtc0 %0, $10\nmtc0 %1, $0\nsync.p" : : "r"(kept_hi), "r"(kept_index));
    ee_kmode_exit();
    EI();

    note("wired", (s32)wired);
    note("entry-hi-as-started", (s32)kept_hi);
    for (i = 0; i < 48; ++i) {
        for (part = 0; part < 4; ++part) {
            name(names[i * 4 + part], i, parts[part]);
            note(names[i * 4 + part], (s32)entries[i][part]);
        }
    }

    // --- A thread whose function returns
    SYS2(K_ChangeThreadPriority, me, 64);
    thread.func = (void*)returns;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 32;
    id = SYS1(K_CreateThread, &thread);
    SYS2(K_StartThread, id, 5);
    note("returning-thread-ran", ran);
    status.status = -99;
    SYS2(K_ReferThreadStatus, id, &status);
    note("returned-thread-status", status.status);
    note("returned-thread-delete-returns-its-number", SYS1(K_DeleteThread, id) == id);

    report("tlb");
    for (;;) {
        SleepThread();
    }
    return 0;
}
