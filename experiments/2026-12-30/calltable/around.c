// Whether Sony's kernel answers Deci2Call, number 0x7C, from its table of calls or around it.
// The table has, for that number, the function it has for numbers it knows nothing of, and
// yet the call opens a socket. So: a function of the program's is put in the table's place
// for 0x7C with SetSyscall, and the call is made. If the function isn't the one that answers,
// the kernel takes that number before it looks in its table. The same is done with 0x54,
// which has the same function in the table and no name, to see that SetSyscall does reach
// the table. Not for a console: calls made by number. Watched, not measured.
#include <kernel.h>
#include <stdio.h>
static long through(long number, long a, long b) {
    register long v1 __asm__("$3") = number;
    register long a0 __asm__("$4") = a;
    register long a1 __asm__("$5") = b;
    register long v0 __asm__("$2");
    __asm__ volatile("syscall" : "=r"(v0) : "r"(v1), "r"(a0), "r"(a1)
                     : "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "$31", "memory");
    return v0;
}
static long mine(void) { return 0x1234; }
int main(void) {
    static unsigned words[4] __attribute__((aligned(16)));
    static char buffer[0x400] __attribute__((aligned(16)));
    words[0] = 0x210;
    words[1] = 0;
    words[2] = (unsigned)buffer;
    words[3] = 0;
    SetSyscall(0x54, mine);
    printf("around: 0x54 with a function put in the table answers %lx\n", through(0x54, 0, 0));
    SetSyscall(0x7C, mine);
    printf("around: 0x7C with a function put in the table answers %lx\n", through(0x7C, 1, (long)words));
    printf("around: finished\n");
    for (;;) SleepThread();
}
