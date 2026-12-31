// Nine small calls that answer and that Tabula's kernel hadn't got (docs/ee-kernel/calls.md),
// asked of Sony's: iDeleteSema, GetGsHParam and SetGsHParam, GetCop0 and its form for a
// handler, iFlushCache, PSMode, MachineType and GetGsDxDyOffset.
// The forms for a handler are asked as a thread makes a call and from a handler for the
// start of the vertical blank.
//
// What SetGsHParam and GetGsDxDyOffset return isn't noted: SetGsHParam's is whatever a
// register held. experiments/2026-12-30/smallcalls has GetGsDxDyOffset for every display.
//
// GetCop0 of a number past 31 stopped Sony's kernel in the emulator, and isn't asked.
// Built with PROBE_CONSOLE (build/probes/console) it leaves out iFlushCache given 1 and 3:
// given 1 the cache's call doesn't come back on a console, in either form, which the
// emulator can't show (docs/ee-kernel/start.md). Nothing else here lasts past the program.

#include "probe.h"

enum {
    K_AddIntcHandler = 0x10, K_RemoveIntcHandler = 0x11, K_EnableIntc = 0x14,
    K_DisableIntc = 0x15, K_CreateThread = 0x20, K_DeleteThread = 0x21, K_StartThread = 0x22,
    K_TerminateThread = 0x25, K_ChangeThreadPriority = 0x29, K_GetThreadId = 0x2F,
    K_CreateSema = 0x40, K_WaitSema = 0x44, K_ReferSemaStatus = 0x47, K_iReferSemaStatus = -0x48,
    K_iDeleteSema = -0x49, K_GetGsHParam = 0x4C, K_SetGsHParam = 0x4E, K_GetCop0 = 0x63,
    K_FlushCache = 0x64, K_iGetCop0 = -0x67, K_iFlushCache = -0x68, K_PSMode = 0x7D,
    K_MachineType = 0x7E, K_GetGsDxDyOffset = 0x80,
};
enum { VBLANK_START = 2 };

extern void* _gp;

static u8 stack[0x1000] __attribute__((aligned(16)));
static s32 me, held, spare, wait_returned;
static volatile int ran;

static void waits(void* given) {
    (void)given;
    wait_returned = SYS1(K_WaitSema, held);
    ran = 1;
}

struct Asked {
    const char* what[64];
    s32 value[64];
    int count;
};
static struct Asked as_thread, in_handler;
static volatile int ask_now;
#define ASK(name, answer) (to->what[to->count] = (name), to->value[to->count] = (answer), ++to->count)

u32 register_now(int number);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl register_now\nregister_now:\n"
    "sll $4, $4, 3\n"
    "lui $8, %hi(1f)\n"
    "addiu $8, $8, %lo(1f)\n"
    "addu $8, $8, $4\n"
    "jr $8\n"
    "nop\n"
    "1:\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "jr $31\n"
    "mfc0 $2, $\\n\n"
    ".endr\n.set pop\n");

// The registers the processor has. Sony's GetCop0 answers with whatever was in $v0 for the
// others, and a number past 31 can stop it (64 did): neither is asked.
static int has(int number) {
    return number != 7 && !(number >= 17 && number <= 22) && number != 26 && number != 27 && number != 31;
}

static s32 free_of_waiters(void) {
    ee_sema_t semaphore = {0};
    semaphore.max_count = 1;
    return SYS1(K_CreateSema, &semaphore);
}

// The forms for a handler, as a thread makes a call and from a handler
static void asks(struct Asked* to) {
    static const char* const same[32] = {
        "iget-cop0-0-is-the-register", 0, "iget-cop0-2-is-the-register", "iget-cop0-3-is-the-register",
        "iget-cop0-4-is-the-register", "iget-cop0-5-is-the-register", "iget-cop0-6-is-the-register",
        "iget-cop0-7-is-the-register", "iget-cop0-8-is-the-register", 0, "iget-cop0-10-is-the-register",
        "iget-cop0-11-is-the-register", 0, 0, 0,
        "iget-cop0-15-is-the-register", "iget-cop0-16-is-the-register", "iget-cop0-17-is-the-register",
        "iget-cop0-18-is-the-register", "iget-cop0-19-is-the-register", "iget-cop0-20-is-the-register",
        "iget-cop0-21-is-the-register", "iget-cop0-22-is-the-register", "iget-cop0-23-is-the-register",
        "iget-cop0-24-is-the-register", "iget-cop0-25-is-the-register", "iget-cop0-26-is-the-register",
        "iget-cop0-27-is-the-register", "iget-cop0-28-is-the-register", "iget-cop0-29-is-the-register",
        "iget-cop0-30-is-the-register", "iget-cop0-31-is-the-register",
    };
    ee_sema_t status;
    s32 sema = spare; // Made before: a handler can't make a thread's form of a call
    int number;
    ASK("idelete-sema-returns-its-number", SYS1(K_iDeleteSema, sema) == sema);
    ASK("irefer-it-after-returns", SYS2(K_iReferSemaStatus, sema, &status));
    ASK("idelete-sema-again-returns", SYS1(K_iDeleteSema, sema));
    ASK("idelete-sema-1000-returns", SYS1(K_iDeleteSema, 1000));
    ASK("idelete-sema-with-a-waiter-returns-its-number", SYS1(K_iDeleteSema, held) == held);
    ASK("the-waiter-ran-before-the-call-came-back", ran);
    for (number = 0; number < 32; ++number) {
        if (same[number] && has(number)) {
            ASK(same[number], (u32)SYS1(K_iGetCop0, number) == register_now(number));
        }
    }
    ASK("iget-cop0-12-status", SYS1(K_iGetCop0, 12));
    ASK("iget-cop0-13-cause-but-what-waits", SYS1(K_iGetCop0, 13) & ~0xFF00);
    ASK("iget-cop0-14-is-in-this-program", (u32)SYS1(K_iGetCop0, 14) - 0x00100000 < 0x01F00000);
    ASK("iflush-cache-0-returns", SYS1(K_iFlushCache, 0));
#ifndef PROBE_CONSOLE
    ASK("iflush-cache-1-returns", SYS1(K_iFlushCache, 1));
#endif
    ASK("iflush-cache-2-returns", SYS1(K_iFlushCache, 2));
#ifndef PROBE_CONSOLE
    ASK("iflush-cache-3-returns", SYS1(K_iFlushCache, 3));
#endif
}

static int handler(int cause) {
    (void)cause;
    if (ask_now) {
        asks(&in_handler);
        ask_now = 0;
    }
    return 0;
}

static void prepare(void) {
    ee_thread_t thread = {0};
    s32 id;
    held = free_of_waiters();
    spare = free_of_waiters();
    thread.func = waits;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 32;
    ran = 0;
    wait_returned = -99;
    id = SYS1(K_CreateThread, &thread);
    SYS2(K_StartThread, id, 0);
}

static void notes(const char* where, const struct Asked* asked) {
    static char names[160][80];
    static int named;
    int i;
    for (i = 0; i < asked->count; ++i) {
        snprintf(names[named], sizeof names[named], "%s-%s", where, asked->what[i]);
        note(names[named++], asked->value[i]);
    }
    SYS2(K_ChangeThreadPriority, me, 100); // The waiter runs, if it hasn't
    SYS2(K_ChangeThreadPriority, me, 64);
    snprintf(names[named], sizeof names[named], "%s-the-waiter's-wait-returned", where);
    note(names[named++], wait_returned);
}

int main(void) {
    static s32 h[4], d[4];
    static char names[120][48];
    static s32 given[4] = {11, 22, 33, 44};
    s32 id, was_off, kept[4];
    int number, named = 0, mode;

    me = SYS0(K_GetThreadId);
    SYS2(K_ChangeThreadPriority, me, 64);

    // --- GetCop0, of the registers that hold still
    for (number = 0; number < 32; ++number) {
        if (number != 1 && number != 9 && number != 12 && number != 13 && number != 14 && has(number)) {
            snprintf(names[named], sizeof names[named], "get-cop0-%d-is-the-register", number);
            note(names[named++], (u32)SYS1(K_GetCop0, number) == register_now(number));
        }
    }
    note("get-cop0-12-status", SYS1(K_GetCop0, 12));
    note("get-cop0-13-cause-but-what-waits", SYS1(K_GetCop0, 13) & ~0xFF00); // Not the interrupts waiting: the moment's
    note("get-cop0-14-is-in-this-program", (u32)SYS1(K_GetCop0, 14) - 0x00100000 < 0x01F00000);
    note("status-as-the-program-reads-it", (s32)register_now(12));

    REACHED("the machine's");
    // --- The machine
    note("machine-type-returns", SYS0(K_MachineType));
    SYS0(K_PSMode); // It leaves $v0 as it was (probes/calls.c): nothing to note of its own
    note("status-after-ps-mode", (s32)register_now(12));

    REACHED("the display's numbers");
    // --- The display's numbers
    h[0] = h[1] = h[2] = h[3] = -99;
    note("get-gs-h-param-returns", sys(K_GetGsHParam, (u32)&h[0], (u32)&h[1], (u32)&h[2], (u32)&h[3]));
    note("h-param-first", h[0]);
    note("h-param-second", h[1]);
    note("h-param-third", h[2]);
    note("h-param-fourth", h[3]);
    kept[0] = h[0], kept[1] = h[1], kept[2] = h[2], kept[3] = h[3];
    sys(K_SetGsHParam, (u32)&given[0], (u32)&given[1], (u32)&given[2], (u32)&given[3]);
    sys(K_GetGsHParam, (u32)&h[0], (u32)&h[1], (u32)&h[2], (u32)&h[3]);
    note("h-param-first-after-set", h[0]);
    note("h-param-second-after-set", h[1]);
    note("h-param-third-after-set", h[2]);
    note("h-param-fourth-after-set", h[3]);
    sys(K_SetGsHParam, (u32)&kept[0], (u32)&kept[1], (u32)&kept[2], (u32)&kept[3]);
    for (mode = 0; mode < 6; ++mode) {
        static const s32 modes[6] = {2, 3, 0x50, 0x51, 0x1A, 0};
        static const char* const called[6] = {"ntsc", "pal", "480p", "1080i", "vga", "mode-0"};
        static const char* const which[4] = {"dx", "dy", "dw", "dh"};
        int part;
        d[0] = d[1] = d[2] = d[3] = -99;
        snprintf(names[named], sizeof names[named], "get-gs-dx-dy-offset-%s-returns", called[mode]);
        {
            register s32 v1 __asm__("$3") = K_GetGsDxDyOffset;
            register u32 a0 __asm__("$4") = (u32)modes[mode];
            register u32 a1 __asm__("$5") = (u32)&d[0];
            register u32 a2 __asm__("$6") = (u32)&d[1];
            register u32 a3 __asm__("$7") = (u32)&d[2];
            register u32 t0 __asm__("$8") = (u32)&d[3];
            register s32 v0 __asm__("$2");
            __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(t0)
                             : "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "$31", "memory");
            note(names[named++], v0);
        }
        for (part = 0; part < 4; ++part) {
            snprintf(names[named], sizeof names[named], "%s-%s", called[mode], which[part]);
            note(names[named++], d[part]);
        }
    }

    // --- The forms for a handler
    REACHED("the forms for a handler, from a thread");
    prepare();
    asks(&as_thread);
    notes("from-a-thread", &as_thread);
    REACHED("the forms for a handler, from a handler");
    prepare();
    id = sys(K_AddIntcHandler, VBLANK_START, (u32)handler, 0, 0);
    was_off = SYS1(K_EnableIntc, VBLANK_START);
    REACHED("the wait for the vertical blank");
    ask_now = 1;
    while (ask_now) {
    }
    REACHED("the handler's return");
    if (was_off) {
        SYS1(K_DisableIntc, VBLANK_START);
    }
    SYS2(K_RemoveIntcHandler, VBLANK_START, id);
    notes("from-a-handler", &in_handler);

    report("small");
    for (;;) {
        SleepThread();
    }
    return 0;
}
