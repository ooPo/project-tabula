// Can a program take the EE's kernel in memory? The least of it: with interrupts off and in
// kernel mode, put four instructions of our own at the common exception vector, 0x80000180,
// where Sony's kernel has its own; make a system call, which our handler answers and Sony's
// never sees; then put Sony's words back and make a call that Sony's answers. If the first
// call returns our mark, a program owns the vector, and with it everything a kernel is.
//
// It prints what it found, a line each beginning "kernel-vector:", and sleeps. Nothing of the
// kernel's is printed or kept: its four words are held in memory while ours are in their place.
//
// If the vector isn't ours after all, the call is GetMemorySize, which Sony's kernel answers
// harmlessly with the size of memory, and that's printed instead of the mark.

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

#define MARK 0x7AB01A00u

// Our handler: step past the instruction that raised the exception, leave the mark in $v0, and
// return. It uses $k0 alone, and sits in one cache line.
void own_handler(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 6\n.globl own_handler\n"
    "own_handler:\n"
    "mfc0 $26, $14\n"
    "addiu $26, $26, 4\n"
    "mtc0 $26, $14\n"
    "sync.p\n"
    "lui $2, 0x7AB0\n"
    "ori $2, $2, 0x1A00\n"
    "eret\n"
    "nop\n.set pop\n");

// A system call, number 0x7F, and what came back in $v0.
u32 call(void);
asm(".set push\n.set noreorder\n.text\n.align 6\n.globl call\n"
    "call:\n"
    "li $3, 0x7F\n"
    "syscall\n"
    "jr $31\n"
    "nop\n.set pop\n");

// Writes back the data cache's line for an address and drops it, then drops the instruction
// cache's, so that what's fetched from there next is what memory holds.
void renew_line(u32 address);
asm(".set push\n.set noreorder\n.text\n.align 6\n.globl renew_line\n"
    "renew_line:\n"
    "sync.l\n"
    "cache 0x18, 0($4)\n" // DHWBIN
    "sync.l\n"
    "cache 0x0B, 0($4)\n" // IHIN
    "sync.p\n"
    "jr $31\n"
    "nop\n.set pop\n");

static u32 read_status(void) {
    u32 value;
    asm volatile("mfc0 %0, $12" : "=r"(value));
    return value;
}

int main(void) {
    volatile u32* const vector = (volatile u32*)0x80000180;
    const u32 handler = (u32)own_handler | 0x80000000; // Through KSEG0, which needs no TLB
    const u32 ours[4] = {0x3C1A0000 | (handler >> 16),    // lui $k0, high
                         0x375A0000 | (handler & 0xFFFF), // ori $k0, $k0, low
                         0x03400008,                      // jr $k0
                         0x00000000};                     // nop
    u32 kept[4], got[3], back = 0;
    int i;

    const u32 status = read_status();
    const u32 before = call(); // Sony's answer, by the usual way

    DI();
    ee_kmode_enter();
    for (i = 0; i < 4; ++i) {
        kept[i] = vector[i];
    }
    for (i = 0; i < 4; ++i) {
        vector[i] = ours[i];
    }
    renew_line(0x80000180);
    for (i = 0; i < 3; ++i) {
        got[i] = call();
    }
    for (i = 0; i < 4; ++i) {
        vector[i] = kept[i];
    }
    renew_line(0x80000180);
    for (i = 0; i < 4; ++i) {
        back |= vector[i] ^ kept[i];
    }
    ee_kmode_exit();
    EI();

    const u32 after = call(); // Sony's again
    printf("kernel-vector: status %08x, its BEV bit %u\n", (unsigned)status,
           (unsigned)(status >> 22) & 1);
    printf("kernel-vector: before, the call gave %08x\n", (unsigned)before);
    printf("kernel-vector: with our vector, it gave %08x %08x %08x (our mark is %08x)\n",
           (unsigned)got[0], (unsigned)got[1], (unsigned)got[2], MARK);
    printf("kernel-vector: Sony's words back in place: %s\n", back == 0 ? "yes" : "NO");
    printf("kernel-vector: after, the call gave %08x\n", (unsigned)after);
    printf("kernel-vector finished\n");
    SleepThread();
    return 0;
}
