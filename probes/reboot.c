// Not a probe of a console's kernel: no console's kernel has the call. It's the test of
// Tabula's own reboot (ee/reboot.c), for scripts/reboot-test. The program says it's asking
// and makes the call, and what starts after is the ROM's affair. When that's this program
// again, as in an image of Tabula's that has it for its first program, it finds the mark it
// left in memory, which a reboot doesn't clear, and says so in place of asking again.

#include "probe.h"

enum { K_Reboot = 0x1FF };
#define MARK (*(volatile u32*)0x01F00000) // Memory no program here is loaded into
enum { LEFT = 0x7AB01A00 };

int main(void) {
    setbuf(stdout, NULL);
    if (MARK == LEFT) {
        MARK = 0;
        printf("reboot: second-start 1\n");
        printf("reboot: finished, 1 answers\n");
        for (;;) {
        }
    }
    MARK = LEFT;
    printf("reboot: asking\n");
    SYS0(K_Reboot);
    printf("reboot: came-back 1\n");
    printf("reboot: finished, 1 answers\n");
    for (;;) {
    }
}
