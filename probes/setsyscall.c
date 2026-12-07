// What SetSyscall does: a program gives the kernel a function of its own for a number, and
// the kernel calls it for that number from then on. Asked here: what SetSyscall returns, what
// the function is called with and in what state, what the caller gets back, and whether the
// form of the number made with interrupts off reaches the same function.
//
// The numbers used are 253 and 254, which a game here replaces too (docs/census.md). What they
// did before isn't put back: nothing here was seen to call them.
//
// This can stop a console: it's run there with a hand near the reset button.

#include "probe.h"

enum { K_SetSyscall = 0x74 };

// What the function saw, as the kernel called it.
u32 seen[8]; // $a0 to $a3, $sp, Status, $ra, and how many times it's been called
u32 seen_by_second;

void first_handler(void);
void second_handler(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n"
    ".globl first_handler\nfirst_handler:\n"
    "lui $8, %hi(seen)\n"
    "addiu $8, $8, %lo(seen)\n"
    "sw $4, 0($8)\n"
    "sw $5, 4($8)\n"
    "sw $6, 8($8)\n"
    "sw $7, 12($8)\n"
    "sw $29, 16($8)\n"
    "mfc0 $9, $12\n"
    "sw $9, 20($8)\n"
    "sw $31, 24($8)\n"
    "lw $9, 28($8)\n"
    "addiu $9, $9, 1\n"
    "sw $9, 28($8)\n"
    "li $2, 0x1234\n"
    "jr $31\n"
    "nop\n"
    ".globl second_handler\nsecond_handler:\n"
    "lui $8, %hi(seen_by_second)\n"
    "sw $4, %lo(seen_by_second)($8)\n"
    "li $2, 0x5678\n"
    "jr $31\n"
    "nop\n.set pop\n");

int main(void) {
    u32 marker;
    const u32 here = (u32)&marker;

    note("set-returns-as-started", SYS2(K_SetSyscall, 253, first_handler));
    note("call-returns", sys(253, 0x11, 0x22, 0x33, 0x44));
    note("called-times", (s32)seen[7]);
    note("called-a0", (s32)seen[0]);
    note("called-a1", (s32)seen[1]);
    note("called-a2", (s32)seen[2]);
    note("called-a3", (s32)seen[3]);
    // Status: 0x10 the user-mode bit, 0x02 EXL (in an exception), 0x01 IE, 0x10000 EIE
    note("called-status-mode-bits", (s32)(seen[5] & 0x1001F));
    note("called-on-the-caller's-stack", seen[4] <= here && seen[4] > here - 0x400);
    note("called-stack-in-kernel-memory", seen[4] >= 0x80000000 || seen[4] < 0x00100000);
    note("called-to-return-into-the-kernel", seen[6] >= 0x80000000 || seen[6] < 0x00100000);

    note("negative-call-returns", sys(-253, 0x55, 0, 0, 0));
    note("negative-call-called-times", (s32)seen[7]);
    note("negative-call-a0", (s32)seen[0]);
    note("negative-call-status-mode-bits", (s32)(seen[5] & 0x1001F));

    note("set-second-number-returns-as-started", SYS2(K_SetSyscall, 254, second_handler));
    note("second-number-returns", sys(254, 0x66, 0, 0, 0));
    note("second-number-a0", (s32)seen_by_second);
    note("first-number-still-returns", sys(253, 0x77, 0, 0, 0));

    note("set-again-returns", SYS2(K_SetSyscall, 253, second_handler));
    note("set-again-call-returns", sys(253, 0x88, 0, 0, 0));
    note("set-again-called-first-times", (s32)seen[7]);

    report("setsyscall");
    for (;;) {
        SleepThread();
    }
    return 0;
}
