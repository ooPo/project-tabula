// The interrupt controller's mask bit for timer 3, line 12, and the timer's mode, around an
// alarm set by PS2SDK's number: before any, with one set, inside its function, after it has
// rung, with another set and after its release. `run` builds it and runs it under Sony's BIOS
// 2.00 in the emulator. Watched, not measured: never run on a console.
#include <kernel.h>
#include <stdio.h>
#define I_MASK (*(volatile unsigned*)0x1000F010)
#define T3_MODE (*(volatile unsigned*)0x10001810)
int sys(int number, unsigned a, unsigned b, unsigned c, unsigned d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\nmove $3, $4\nmove $4, $5\n"
    "move $5, $6\nmove $6, $7\nmove $7, $8\nsyscall\njr $31\nnop\n.set pop\n");
static volatile int rung;
static volatile unsigned inside;
static void rang(int id, unsigned short time, void* arg) { inside = I_MASK; ++rung; }
static void wait(void) { volatile int i; for (i = 0; i < 3000000 && !rung; ++i) {} }
int main(void) {
    int id;
    printf("mask: before %u mode %x\n", (I_MASK >> 12) & 1, T3_MODE);
    sys(0xFC, 50, (unsigned)rang, 0, 0);
    printf("mask: with-one-set %u\n", (I_MASK >> 12) & 1);
    wait();
    printf("mask: rung %d inside-its-function %u after %u mode %x\n", rung, (inside >> 12) & 1, (I_MASK >> 12) & 1, T3_MODE);
    id = sys(0xFC, 30000, (unsigned)rang, 0, 0);
    printf("mask: with-another-set %u\n", (I_MASK >> 12) & 1);
    sys(0xFE, (unsigned)id, 0, 0, 0);
    printf("mask: after-its-release %u\n", (I_MASK >> 12) & 1);
    printf("mask: finished\n");
    for (;;) SleepThread();
}
