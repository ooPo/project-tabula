// Which of a program's registers come back from a system call as they went in. A program's
// library makes each call from a small function, so its compiler already takes the registers
// a function may change as lost; what the kernel really keeps says how little it may do on
// the way in and out. Every register but the stack's, the kernel's two, `gp` and the two a
// call is made with gets a pattern in both of its halves, the call is made, and each is
// looked at after: 3 for both halves as they were, 1 for the low half alone, 2 for the high
// alone, 0 for neither. So do HI, LO and their second halves, the shift amount and the FPU's.
//
// Three calls: one that only answers (GetThreadId), one that changes something and returns
// (SignalSema), and one that lets another thread run before it returns (SignalSema again,
// on a semaphore that a thread above this one waits for).
//
// Two registers aren't asked about. `at` is the assembler's own, which no program keeps
// anything in across a call, and $v1 is the call's number.
//
// The calls are ordinary ones with ordinary arguments.

#include "probe.h"

enum {
    K_CreateThread = 0x20, K_StartThread = 0x22, K_GetThreadId = 0x2F, K_CreateSema = 0x40,
    K_SignalSema = 0x42, K_WaitSema = 0x44,
};

// Patterns in, and what came back: registers 0 to 31 as 16 bytes each, then HI, LO, HI1, LO1
// as 8 each, the shift amount, and the FPU's 32 and its control.
struct All {
    u64 general[32][2];
    u64 hilo[4];
    u32 sa, pad;
    u32 fpu[32];
    u32 fcr31, pad2;
} __attribute__((aligned(16)));
struct All in, out;

// s32 through(s32 number, u32 argument): makes the call with everything set from `in`, and
// leaves everything in `out`. Returns what the call returned.
s32 through(s32 number, u32 argument);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n.globl through\nthrough:\n"
    "addiu $29, $29, -208\n"
    "sq $16, 0($29)\nsq $17, 16($29)\nsq $18, 32($29)\nsq $19, 48($29)\n"
    "sq $20, 64($29)\nsq $21, 80($29)\nsq $22, 96($29)\nsq $23, 112($29)\n"
    "sq $30, 128($29)\nsq $31, 144($29)\n"
    "sd $4, 160($29)\nsd $5, 168($29)\n"
    "lui $30, %hi(in)\naddiu $30, $30, %lo(in)\n"
    "ld $8, 512($30)\nmthi $8\nld $8, 520($30)\nmtlo $8\n"
    "ld $8, 528($30)\nmthi1 $8\nld $8, 536($30)\nmtlo1 $8\n"
    "lw $8, 544($30)\nmtsa $8\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "lwc1 $f\\n, (552 + \\n * 4)($30)\n"
    ".endr\n"
    ".irp n, 1,2,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,31\n"
    "lq $\\n, (\\n * 16)($30)\n"
    ".endr\n"
    "ld $3, 160($29)\nld $4, 168($29)\n"
    "lq $30, 480($30)\n"
    "syscall\n"
    "sq $30, 176($29)\n" // Kept aside: it's what `out` is reached by
    "lui $30, %hi(out)\naddiu $30, $30, %lo(out)\n"
    ".irp n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,31\n"
    "sq $\\n, (\\n * 16)($30)\n"
    ".endr\n"
    "lq $8, 176($29)\nsq $8, 480($30)\n"
    "mfhi $8\nsd $8, 512($30)\nmflo $8\nsd $8, 520($30)\n"
    "mfhi1 $8\nsd $8, 528($30)\nmflo1 $8\nsd $8, 536($30)\n"
    "mfsa $8\nsw $8, 544($30)\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "swc1 $f\\n, (552 + \\n * 4)($30)\n"
    ".endr\n"
    "ld $2, 16($30)\n" // What the call returned, as it's kept in `out`
    "lq $16, 0($29)\nlq $17, 16($29)\nlq $18, 32($29)\nlq $19, 48($29)\n"
    "lq $20, 64($29)\nlq $21, 80($29)\nlq $22, 96($29)\nlq $23, 112($29)\n"
    "lq $30, 128($29)\nlq $31, 144($29)\n"
    "jr $31\naddiu $29, $29, 208\n.set pop\n");

static const char* const names[32] = {"zero", "at", "v0", "v1", "a0", "a1", "a2", "a3",
                                      "t0",   "t1", "t2", "t3", "t4", "t5", "t6", "t7",
                                      "s0",   "s1", "s2", "s3", "s4", "s5", "s6", "s7",
                                      "t8",   "t9", "k0", "k1", "gp", "sp", "fp", "ra"};
static char texts[3 * 80][64];
static int texted;

static const char* text(const char* call, const char* what) {
    char* to = texts[texted++];
    snprintf(to, sizeof texts[0], "%s-keeps-%s", call, what);
    return to;
}

static void ask(const char* call, s32 number, u32 argument) {
    for (int i = 0; i < 32; ++i) {
        in.general[i][0] = 0x1111000022220000ull + (u64)i * 0x0000010100000101ull;
        in.general[i][1] = 0x3333000044440000ull + (u64)i * 0x0000010100000101ull;
        in.fpu[i] = 0x40000000u + (u32)i * 0x00010101u; // Ordinary numbers, 2 and up
    }
    for (int i = 0; i < 4; ++i) {
        in.hilo[i] = 0x5555000066660000ull + (u64)i * 0x0000010100000101ull;
    }
    in.sa = 5;
    through(number, argument);
    // Not $zero; $v0, the answer; $v1 and $a0, what the call is made with; the kernel's two;
    // `gp` and `sp`, which were left alone; `ra`, which is this function's way back
    static const u8 asked[] = {5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
                               22, 23, 24, 25, 30};
    for (unsigned i = 0; i < sizeof asked; ++i) {
        const int n = asked[i];
        note(text(call, names[n]), (out.general[n][0] == in.general[n][0] ? 1 : 0) |
                                       (out.general[n][1] == in.general[n][1] ? 2 : 0));
    }
    note(text(call, "v0-high"), out.general[2][1] == in.general[2][1]);
    note(text(call, "a0"), (out.general[4][0] == (u64)argument ? 1 : 0));
    note(text(call, "hi"), out.hilo[0] == in.hilo[0]);
    note(text(call, "lo"), out.hilo[1] == in.hilo[1]);
    note(text(call, "hi1"), out.hilo[2] == in.hilo[2]);
    note(text(call, "lo1"), out.hilo[3] == in.hilo[3]);
    note(text(call, "sa"), out.sa == in.sa);
    int fpu = 0;
    for (int i = 0; i < 32; ++i) {
        fpu += out.fpu[i] == in.fpu[i];
    }
    note(text(call, "fpu-registers-of-32"), fpu);
}

static s32 handed;
static volatile s32 other_ran;

static void other(void* arg) {
    (void)arg;
    for (;;) {
        sys(K_WaitSema, (u32)handed, 0, 0, 0);
        ++other_ran;
        // Its own registers are filled with something else, so a mix-up would show
        asm volatile("li $8, 0x7777\nli $16, 0x7777\nli $24, 0x7777\nmthi $8\nmtlo $8\n"
                     "mtc1 $8, $f1\nmtc1 $8, $f20"
                     : : : "$8", "$16", "$24", "$f1", "$f20");
    }
}

int main(void) {
    static u8 stack[0x2000] __attribute__((aligned(16)));
    ee_sema_t sema = {0};
    sema.max_count = 1000;
    const s32 semaphore = SYS1(K_CreateSema, &sema);

    ask("get-thread-id", K_GetThreadId, 0);
    ask("signal-sema", K_SignalSema, (u32)semaphore);

    // A second thread above this one, waiting for a semaphore: a signal lets it run, and
    // this one goes on when it waits again.
    ChangeThreadPriority(GetThreadId(), 64);
    sema.max_count = 1;
    handed = SYS1(K_CreateSema, &sema);
    ee_thread_t thread = {0};
    thread.func = other;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = 63;
    const s32 second = SYS1(K_CreateThread, &thread);
    SYS2(K_StartThread, second, 0);
    ask("signal-that-lets-another-thread-run", K_SignalSema, (u32)handed);
    note("the-other-thread-ran", other_ran);
    TerminateThread(second);
    DeleteThread(second);

    report("sysregs");
    SleepThread();
    return 0;
}
