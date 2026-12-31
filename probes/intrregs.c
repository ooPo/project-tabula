// Which of a program's registers come back across an interrupt, when the interrupt's handler
// changes them: probes/sysregs.c's question, asked of an interrupt. Every register but the
// stack's, the kernel's two, `gp` and the two the wait is made with gets a pattern in both
// of its halves, the program turns in a loop until timer 1's interrupt has come and its
// handler has run, and each is looked at after: 3 for both halves as they were, 1 for the
// low half alone, 2 for the high alone, 0 for neither. So do HI, LO and their second
// halves, the shift amount, and the FPU's, counted.
//
// Two handlers: one that changes nothing, and one that changes everything a compiler's
// function may: the registers a function needn't keep in both halves, HI and LO and their
// second halves, the shift amount, and every one of the FPU's.
//
// Not asked: a handler that changes the registers a function has to keep, $s0 to $s7 and
// `fp`. That stopped Sony's kernel in the emulator (docs/ee-kernel/interrupts.md).
//
// Not for a console as it stands: watched in the emulator only so far.

#include "probe.h"
#define T1_COUNT (*(volatile u32*)0x10000800)
#define T1_MODE (*(volatile u32*)0x10000810)
#define T1_COMP (*(volatile u32*)0x10000820)
struct All {
    u64 general[32][2];
    u64 hilo[4];
    u32 sa, pad;
    u32 fpu[32];
    u32 fcr31, pad2;
} __attribute__((aligned(16)));
struct All in, out;
volatile u32 done, dirty;
s32 through(volatile u32* flag, u32 unused);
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
    "ld $3, 160($29)\n"
    "lq $30, 480($30)\n"
    "1: lw $4, 0($3)\nbeqz $4, 1b\nnop\n"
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


// The handler: stops the timer, changes what `dirty` says, sets `done`, returns 0.
int handler(int cause);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n.globl handler\nhandler:\n"
    "lui $8, 0x1000\nori $9, $0, 0xC00\nsw $9, 0x810($8)\n"
    "lui $8, %hi(dirty)\nlw $10, %lo(dirty)($8)\n"
    "beqz $10, 9f\nnop\n"
    "lui $9, 0x7E57\nori $9, $9, 0x7E57\ndsll32 $8, $9, 0\nor $9, $9, $8\npcpyld $9, $9, $9\n"
    ".irp n, 1,2,3,4,5,6,7,8,11,12,13,14,15,24,25\n"
    "por $\\n, $9, $0\n"
    ".endr\n"
    "mthi $9\nmtlo $9\nmthi1 $9\nmtlo1 $9\nori $8, $0, 9\nmtsa $8\n"
    ".irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "mtc1 $9, $f\\n\n"
    ".endr\n"
    "9: lui $8, %hi(done)\nori $9, $0, 1\nsw $9, %lo(done)($8)\n"
    "por $9, $9, $9\npor $10, $9, $0\n"
    "jr $31\nmove $2, $0\n.set pop\n");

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
static void ask(const char* call, u32 how) {
    for (int i = 0; i < 32; ++i) {
        in.general[i][0] = 0x1111000022220000ull + (u64)i * 0x0000010100000101ull;
        in.general[i][1] = 0x3333000044440000ull + (u64)i * 0x0000010100000101ull;
        in.fpu[i] = 0x40000000u + (u32)i * 0x00010101u;
    }
    for (int i = 0; i < 4; ++i) {
        in.hilo[i] = 0x5555000066660000ull + (u64)i * 0x0000010100000101ull;
    }
    in.sa = 5;
    dirty = how;
    done = 0;
    T1_MODE = 0xC00; // Stopped, its flags cleared
    T1_COUNT = 0;
    T1_COMP = 20000;
    T1_MODE = 0x180 | 0xC00; // Counting the bus clock, with the compare's interrupt on
    through(&done, 0);
    static const u8 asked[] = {1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 30, 31};
    for (unsigned i = 0; i < sizeof asked; ++i) {
        const int n = asked[i];
        note(text(call, names[n]), (out.general[n][0] == in.general[n][0] ? 1 : 0) | (out.general[n][1] == in.general[n][1] ? 2 : 0));
    }
    note(text(call, "hi"), out.hilo[0] == in.hilo[0]);
    note(text(call, "lo"), out.hilo[1] == in.hilo[1]);
    note(text(call, "hi1"), out.hilo[2] == in.hilo[2]);
    note(text(call, "lo1"), out.hilo[3] == in.hilo[3]);
    note(text(call, "sa"), out.sa == in.sa);
    int low = 0, high = 0;
    for (int i = 0; i < 20; ++i) {
        low += out.fpu[i] == in.fpu[i];
    }
    for (int i = 20; i < 32; ++i) {
        high += out.fpu[i] == in.fpu[i];
    }
    note(text(call, "fpu-0-to-19-of-20"), low);
    note(text(call, "fpu-20-to-31-of-12"), high);
}
int main(void) {
    const s32 id = sys(0x10, 10, (u32)handler, 0, 0);
    sys(0x14, 10, 0, 0, 0);
    ask("a-handler-that-changes-nothing", 0);
    ask("a-handler-that-changes-what-it-may", 1);
    sys(0x15, 10, 0, 0, 0);
    sys(0x11, 10, (u32)id, 0, 0);
    report("intrregs");
    for (;;) {
        SleepThread();
    }
    return 0;
}
