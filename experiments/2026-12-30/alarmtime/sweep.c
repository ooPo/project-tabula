// What ReleaseAlarm answers for an alarm that hasn't rung, across the times one can be set
// for: the alarm probe asks one time, 2000 lines, and probes/calls.c found another, 60000,
// that Tabula's rule for the answer didn't fit. For each time: timer 3's count before the
// set, the answer of the release made straight after, and the count after it.
// `run` builds it and runs it under Sony's BIOS and on Tabula's image, in the emulator.
// Watched, not measured: never run on a console.
#include <kernel.h>
#include <stdio.h>
#define T3_COUNT (*(volatile unsigned*)0x10001800)
int sys(int number, unsigned a, unsigned b, unsigned c, unsigned d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\nmove $3, $4\nmove $4, $5\n"
    "move $5, $6\nmove $6, $7\nmove $7, $8\nsyscall\njr $31\nnop\n.set pop\n");
static int rang(int id, unsigned short time, void* arg) { return 0; }
int main(void) {
    static const unsigned times[] = {1, 2, 10, 100, 1000, 2000, 5000, 20000, 32767, 32768, 40000, 60000, 65535};
    static int told[16][4];
    unsigned i;
    for (i = 0; i < sizeof times / sizeof times[0]; ++i) {
        const unsigned before = T3_COUNT;
        const int id = sys(0xFC, times[i], (unsigned)rang, 0, 0);
        const int answer = sys(0xFE, (unsigned)id, 0, 0, 0); // ReleaseAlarm, as PS2SDK numbers it
        told[i][0] = (int)before, told[i][1] = id, told[i][2] = answer, told[i][3] = (int)T3_COUNT;
    }
    for (i = 0; i < sizeof times / sizeof times[0]; ++i) {
        printf("sweep: time %u count-before %d id %d release %d count-after %d\n", times[i], told[i][0],
               told[i][1], told[i][2], told[i][3]);
    }
    printf("sweep: finished\n");
    for (;;) SleepThread();
}
