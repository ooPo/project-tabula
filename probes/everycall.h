// Every call of the kernel's that can be made with nothing set up, one after another, each
// with every register given a pattern first and looked at after. Two probes are this file:
// promise.c notes how much each call lost of what went in, and calls.c what each answered.
// The one that includes it says which, by PROBE and, for the first, LOSSES.
//
// Not asked: the calls that don't come back (ExecPS2, LoadExecPS2, ExitThread and
// ExitDeleteThread, the reboot), the two that would move this program's stack and heap
// (0x3C and 0x3D), the link's three that send to the IOP (0x6B, 0x77, 0x78), Deci2Call,
// and AddSbusIntcHandler.
//
// Built with PROBE_CONSOLE, for a console under a loader that has to outlast the program
// (build/probes/console), it leaves out the nine that change something for good: the four
// that give the kernel a handler in this program, the two that take one of its own away,
// SetSyscall of a number past any that's been measured, InitTLB, and ResetEE, which turns
// the vertical blank's interrupt lines off, where ps2mcp's part on the EE hears its loader.
// And the six of the processor's Config register and its caches (0x61, 0x62, 0x65, 0x66
// and their forms): a cache is what the emulator can't show, and they're probes/config.c's
// to ask.

#include "probe.h"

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

// void through(void): makes the call with every register set from `in`, the number and the
// arguments among them, and leaves every register in `out`. `gp`, `sp` and `ra` go in as
// they are, and `in` is told what that was.
void through(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n.globl through\nthrough:\n"
    "addiu $29, $29, -208\n"
    "sq $16, 0($29)\nsq $17, 16($29)\nsq $18, 32($29)\nsq $19, 48($29)\n"
    "sq $20, 64($29)\nsq $21, 80($29)\nsq $22, 96($29)\nsq $23, 112($29)\n"
    "sq $30, 128($29)\nsq $31, 144($29)\n"
    "lui $30, %hi(in)\naddiu $30, $30, %lo(in)\n"
    "sq $28, 448($30)\nsq $29, 464($30)\nsq $31, 496($30)\n"
    "cfc1 $8, $31\nsw $8, 680($30)\n"
    "ld $8, 512($30)\nmthi $8\nld $8, 520($30)\nmtlo $8\n"
    "ld $8, 528($30)\nmthi1 $8\nld $8, 536($30)\nmtlo1 $8\n"
    "lw $8, 544($30)\nmtsa $8\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "lwc1 $f\\n, (552 + \\n * 4)($30)\n"
    ".endr\n"
    ".irp n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25\n"
    "lq $\\n, (\\n * 16)($30)\n"
    ".endr\n"
    "lq $30, 480($30)\n"
    "syscall\n"
    "sq $30, 176($29)\n" // Kept aside: it's what `out` is reached by
    "lui $30, %hi(out)\naddiu $30, $30, %lo(out)\n"
    ".irp n, 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,28,29,31\n"
    "sq $\\n, (\\n * 16)($30)\n"
    ".endr\n"
    "lq $8, 176($29)\nsq $8, 480($30)\n"
    "mfhi $8\nsd $8, 512($30)\nmflo $8\nsd $8, 520($30)\n"
    "mfhi1 $8\nsd $8, 528($30)\nmflo1 $8\nsd $8, 536($30)\n"
    "mfsa $8\nsw $8, 544($30)\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "swc1 $f\\n, (552 + \\n * 4)($30)\n"
    ".endr\n"
    "cfc1 $8, $31\nsw $8, 680($30)\n"
    "lq $16, 0($29)\nlq $17, 16($29)\nlq $18, 32($29)\nlq $19, 48($29)\n"
    "lq $20, 64($29)\nlq $21, 80($29)\nlq $22, 96($29)\nlq $23, 112($29)\n"
    "lq $30, 128($29)\nlq $31, 144($29)\n"
    "jr $31\naddiu $29, $29, 208\n.set pop\n");

static char texts[128][72];

// What an answer is noted as, where the number itself is the surroundings' and not the
// kernel's: a semaphore's or a handler's number depends on how many a program's library made
// first, and some calls answer with whatever the kernel last had in a register.
//   GIVEN    whether it's the number the call was given;
//   NEW      whether it's a number above 0;
//   STARTED  the answer, named as one that depends on what ran before;
//   LEFT     for an alarm released before it rings: whether it's timer 3's count less the
//            time it was set for, as a number of 16 bits. The time is more than the count
//            can be here, so the difference goes round (experiments/2026-12-30/alarmtime).
//   UNSAID   nothing: the call answers with whatever a register held.
// It's set before a call and holds for that one.
enum { PLAIN, GIVEN, NEW, STARTED, LEFT, UNSAID };
enum { ALARM_TIME = 60000 };
static int shape;
static u32 count_before; // Timer 3's count, read before the alarm is set
static int texted;
static u32 fifth; // A fifth argument, for the one call that has one: set before it

// Makes the call and notes how much of what went in didn't come back. Returns its answer.
static s32 ask(const char* call, s32 number, u32 a, u32 b, u32 c, u32 d) {
    for (int i = 0; i < 32; ++i) {
        in.general[i][0] = 0x1111000022220000ull + (u64)i * 0x0000010100000101ull;
        in.general[i][1] = 0x3333000044440000ull + (u64)i * 0x0000010100000101ull;
        in.fpu[i] = 0x40000000u + (u32)i * 0x00010101u; // Ordinary numbers, 2 and up
    }
    for (int i = 0; i < 4; ++i) {
        in.hilo[i] = 0x5555000066660000ull + (u64)i * 0x0000010100000101ull;
    }
    in.sa = 5;
    in.general[3][0] = (u64)(s64)number;
    in.general[4][0] = (u64)(s64)(s32)a;
    in.general[5][0] = (u64)(s64)(s32)b;
    in.general[6][0] = (u64)(s64)(s32)c;
    in.general[7][0] = (u64)(s64)(s32)d;
    if (fifth) {
        in.general[8][0] = (u64)(s64)(s32)fifth;
        fifth = 0;
    }
    through();

    int lost = out.general[2][1] != in.general[2][1];
    for (int n = 1; n < 32; ++n) {
        if (n != 2 && n != 26 && n != 27) {
            lost += out.general[n][0] != in.general[n][0];
            lost += out.general[n][1] != in.general[n][1];
        }
    }
    for (int i = 0; i < 4; ++i) {
        lost += out.hilo[i] != in.hilo[i];
    }
    lost += out.sa != in.sa;
    for (int i = 0; i < 32; ++i) {
        lost += out.fpu[i] != in.fpu[i];
    }
    lost += out.fcr31 != in.fcr31;

    const s32 answer = (s32)out.general[2][0];
    char* to = texts[texted++];
#ifdef LOSSES
    snprintf(to, sizeof texts[0], "%s-loses", call);
    note(to, lost);
#else
    static const char* const as[] = {"answers", "answers-the-number-given",
                                     "answers-a-number-above-0", "answers-as-started",
                                     "answers-the-count-less-its-time-in-16-bits-within-3",
                                     "answers-with-what-a-register-held"};
    snprintf(to, sizeof texts[0], "%s-%s", call, as[shape]);
    note(to, shape == GIVEN  ? answer == (s32)a
             : shape == NEW  ? answer > 0
             : shape == UNSAID ? 0
             : shape == LEFT ? (((u32)answer - count_before + ALARM_TIME) & 0xFFFF) <= 3 && (u32)answer <= 0xFFFF
                             : answer);
#endif
    shape = PLAIN;
    return answer;
}
#define ASK0(call, n) ask((call), (n), 0, 0, 0, 0)
#define ASK1(call, n, a) ask((call), (n), (u32)(a), 0, 0, 0)
#define ASK2(call, n, a, b) ask((call), (n), (u32)(a), (u32)(b), 0, 0)
#define ASK3(call, n, a, b, c) ask((call), (n), (u32)(a), (u32)(b), (u32)(c), 0)

static s32 first, gate;

// A thread below the first, which runs only while the first sleeps or waits: it wakes it,
// and then signals what it waits for.
static void below(void* arg) {
    (void)arg;
    for (;;) {
        sys(0x33, (u32)first, 0, 0, 0);
        sys(0x42, (u32)gate, 0, 0, 0);
        // Its own registers are filled with something else, so a mix-up would show
        asm volatile("li $8, 0x7777\nli $16, 0x7777\nli $24, 0x7777\nmthi $8\nmtlo $8\n"
                     "mtc1 $8, $f1\nmtc1 $8, $f20"
                     : : : "$8", "$16", "$24", "$f1", "$f20");
    }
}

static s32 handler(s32 cause) {
    (void)cause;
    return 0;
}

int main(void) {
    static u8 stack[0x2000] __attribute__((aligned(16)));
    static ee_thread_status_t told;
    static ee_sema_t sema, sema_told;
    static u32 word, flag[2];
    static u8 bytes[4];

    // The threads' calls
    first = ASK0("get-thread-id", 0x2F);
    ASK2("refer-thread-status", 0x30, first, &told);
    ASK2("irefer-thread-status", -0x31, first, &told);
    ASK2("change-thread-priority-to-what-it-was", 0x29, first, told.current_priority);
    static ee_thread_t thread;
    thread.func = below;
    thread.stack = stack;
    thread.stack_size = sizeof stack;
    thread.gp_reg = &_gp;
    thread.initial_priority = told.current_priority + 1;
    shape = NEW;
    const s32 second = ASK1("create-thread", 0x20, &thread);
    sema.max_count = 1;
    shape = NEW;
    gate = ASK1("create-sema", 0x40, &sema);
    ASK2("start-thread-of-one-below", 0x22, second, 0);
    ASK1("wakeup-thread-of-one-not-asleep", 0x33, second);
    ASK1("iwakeup-thread-of-one-not-asleep", -0x34, second);
    ASK1("cancel-wakeup-thread", 0x35, second);
    ASK1("icancel-wakeup-thread", -0x36, second);
    ASK1("suspend-thread", 0x37, second);
    ASK1("resume-thread", 0x39, second);
    shape = GIVEN;
    ASK1("isuspend-thread", -0x38, second);
    shape = GIVEN;
    ASK1("iresume-thread", -0x3A, second);
    ASK2("ichange-thread-priority-to-what-it-was", -0x2A, second, told.current_priority + 1);
    ASK1("rotate-thread-ready-queue-of-one-below", 0x2B, told.current_priority + 1);
    ASK1("irotate-thread-ready-queue-of-one-below", -0x2C, told.current_priority + 1);
    shape = GIVEN;
    ASK1("release-wait-thread-of-one-not-waiting", 0x2D, second);
    shape = GIVEN;
    ASK1("irelease-wait-thread-of-one-not-waiting", -0x2E, second);
    ASK0("disable-dispatch-thread", 0x27);
    ASK0("enable-dispatch-thread", 0x28);
    ASK0("sleep-thread-while-another-runs", 0x32);
    shape = GIVEN;
    ASK1("wait-sema-while-another-runs", 0x44, gate);
    shape = GIVEN;
    ASK1("iterminate-thread", -0x26, second);
    sys(0x22, (u32)second, 0, 0, 0); // Started again, for the next to end
    ASK1("terminate-thread", 0x25, second);
    ASK1("delete-thread", 0x21, second);
    ASK0("end-of-heap", 0x3E);

    // The semaphores'
    sema.max_count = 10;
    sema.init_count = 1;
    shape = NEW;
    const s32 counted = ASK1("create-sema-with-a-count", 0x40, &sema);
    shape = GIVEN;
    ASK1("signal-sema", 0x42, counted);
    shape = GIVEN;
    ASK1("isignal-sema", -0x43, counted);
    shape = GIVEN;
    ASK1("wait-sema-with-a-count", 0x44, counted);
    shape = GIVEN;
    ASK1("poll-sema", 0x45, counted);
    shape = GIVEN;
    ASK1("ipoll-sema", -0x46, counted);
    shape = GIVEN;
    ASK2("refer-sema-status", 0x47, counted, &sema_told);
    shape = GIVEN;
    ASK2("irefer-sema-status", -0x48, counted, &sema_told);
    shape = GIVEN;
    ASK1("delete-sema", 0x41, counted);
    sema.init_count = 0;
    const s32 another = sys(0x40, (u32)&sema, 0, 0, 0);
    shape = GIVEN;
    ASK1("idelete-sema", -0x49, another);
    shape = GIVEN;
    ASK1("delete-sema-that-was-waited-for", 0x41, gate);

    // The interrupts': a line and a channel nothing here raises
    shape = NEW;
    const s32 on_line = ASK3("add-intc-handler", 0x10, 10, handler, 0);
    ASK1("enable-intc", 0x14, 10);
    ASK1("disable-intc", 0x15, 10);
    ASK1("ienable-intc", -0x1A, 10);
    ASK1("idisable-intc", -0x1B, 10);
    shape = GIVEN;
    ASK1("disable-intc-handler", 0x5D, on_line);
    shape = GIVEN;
    ASK1("enable-intc-handler", 0x5C, on_line);
    ASK2("remove-intc-handler", 0x11, 10, on_line);
    shape = NEW;
    const s32 on_channel = ASK3("add-dmac-handler", 0x12, 9, handler, 0);
    ASK1("enable-dmac", 0x16, 9);
    ASK1("disable-dmac", 0x17, 9);
    ASK1("ienable-dmac", -0x1C, 9);
    ASK1("idisable-dmac", -0x1D, 9);
    shape = GIVEN;
    ASK1("disable-dmac-handler", 0x5F, on_channel);
    shape = GIVEN;
    ASK1("enable-dmac-handler", 0x5E, on_channel);
    ASK2("remove-dmac-handler", 0x13, 9, on_channel);
#ifndef PROBE_CONSOLE
    // The processor's timer and lines: none of these says anything, and nothing comes of them
    shape = UNSAID;
    ASK1("set-cpu-timer-handler", 0x6C, handler);
    shape = UNSAID;
    ASK1("set-cpu-timer-to-0", 0x6D, 0);
    shape = UNSAID;
    ASK1("set-pgif-handler", 0x72, handler);
    shape = UNSAID;
    ASK2("set-v-interrupt-handler-of-line-0", 0x0F, 0, handler);
#endif
    // Four that count what the kernel has in use: how many depends on what ran before
    shape = STARTED;
    ASK0("count-of-threads", 0x50);
    shape = STARTED;
    ASK0("count-of-semaphores", 0x51);
    ASK0("count-of-the-kernel's-own-alarms", 0x52);
    shape = STARTED;
    ASK0("count-of-handlers", 0x53);
    ASK1("remove-sbus-intc-handler-with-none", 0x0B, 0);
    ASK2("set-vsync-flag", 0x73, &flag[0], &flag[1]);
    sys(0x73, 0, 0, 0, 0);
    count_before = *(volatile u32*)0x10001800;
    const s32 alarm = ASK3("set-alarm", 0xFC, ALARM_TIME, handler, 0);
    shape = LEFT;
    ASK1("release-alarm", 0xFE, alarm); // As PS2SDK numbers it: 0xFD is a game's (docs/ee-kernel/alarms.md)

    // The display's and the settings'
    const s32 output = ASK0("get-gs-v-param", 0x4D);
    shape = STARTED;
    ASK1("set-gs-v-param-to-what-it-was", 0x4F, output & 1);
    shape = STARTED;
    ASK3("set-gs-crt", 0x02, 1, 2, 0);
    ASK1("get-osd-config-param", 0x4B, &word);
    ASK1("set-osd-config-param-to-what-it-was", 0x4A, &word);
    ASK3("get-osd-config-param-2", 0x6F, bytes, 4, 0);
    ASK3("set-osd-config-param-2-to-what-it-was", 0x6E, bytes, 4, 0);

    // The rest
    ASK1("flush-cache-0", 0x64, 0);
    ASK1("flush-cache-2", 0x64, 2);
    ASK1("iflush-cache-0", -0x68, 0);
    ASK1("get-cop0-of-the-processor's-number", 0x63, 15);
    ASK1("iget-cop0-of-the-processor's-number", -0x67, 15);
    ASK0("machine-type", 0x7E);
#ifndef PROBE_CONSOLE
    // The processor's Config register: what it holds is the surroundings'
    shape = STARTED;
    ASK1("cpu-config-0", 0x66, 0);
    shape = STARTED;
    ASK1("icpu-config-0", -0x6A, 0);
    shape = UNSAID;
    ASK1("enable-cache-3", 0x61, 3);
    shape = UNSAID;
    ASK1("disable-cache-0", 0x62, 0);
    ASK1("reset-ee-of-nothing", 0x01, 0);
    ASK0("init-tlb", 0x82);
#endif
    ASK0("call-0x09", 0x09);
    ASK0("call-0x3b", 0x3B);
    shape = UNSAID;
    ASK1("print-of-nothing", 0x75, 0);
    ASK1("interrupt-2-iop-of-a-number-that's-none", 0x0C, 16);
#ifndef PROBE_CONSOLE
    ASK0("call-0x65", 0x65);
    ASK0("call-0x69", -0x69);
#endif
    ASK0("ps-mode", 0x7D);
    static s32 numbers[4];
    ask("get-gs-h-param", 0x4C, (u32)&numbers[0], (u32)&numbers[1], (u32)&numbers[2], (u32)&numbers[3]);
    shape = UNSAID;
    ask("set-gs-h-param-to-what-it-was", 0x4E, (u32)&numbers[0], (u32)&numbers[1], (u32)&numbers[2], (u32)&numbers[3]);
    fifth = (u32)&numbers[3];
    ask("get-gs-dx-dy-offset-of-ntsc", 0x80, 2, (u32)&numbers[0], (u32)&numbers[1], (u32)&numbers[2]);
    shape = STARTED;
    const s32 mask = ASK0("gs-get-imr", 0x70);
    shape = STARTED;
    ASK1("gs-put-imr-as-it-was", 0x71, mask);
    ASK0("get-memory-size", 0x7F);
#ifndef PROBE_CONSOLE
    ASK2("set-syscall-of-a-number-not-used", 0x74, 0x1F0, handler);
    ASK2("set-vtlb-refill-handler-to-none", 0x0D, 1, 0);
    ASK2("set-vcommon-handler-to-none", 0x0E, 5, 0);
#endif
    ASK1("sif-dma-stat", 0x76, 0);
    const s32 kept = ASK1("sif-get-reg", 0x7A, 0x80000010);
    ASK2("sif-set-reg-to-what-it-was", 0x79, 0x80000010, kept);

    report(PROBE);
    SleepThread();
    return 0;
}
