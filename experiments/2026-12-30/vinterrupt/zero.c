// Whether SetVInterruptHandler given 0 brings the kernel's own handling of a line back. A
// function of the program's is given for line N (the build's -DN), then 0, and a handler added
// in the ordinary way is counted through both. It prints by the EE's serial port. `run` builds
// it for line 2 and runs it under Sony's BIOS 2.00 in the emulator. Not for a console: under
// Sony's it never finishes. Watched, not measured.
#include "probe.h"
volatile int raw_calls, normal_calls;
void vraw(void);
asm(".set push\n.set noreorder\n.set noat\n.text\n.align 3\n.globl vraw\nvraw:\n"
    "lui $26, %hi(raw_calls)\nlw $27, %lo(raw_calls)($26)\naddiu $27, $27, 1\nsw $27, %lo(raw_calls)($26)\n"
    "lui $26, 0x1000\nori $26, $26, 0xF000\nlw $27, 0($26)\nsw $27, 0($26)\n"
    "lui $26, 0x1000\nori $26, $26, 0xE010\nlw $27, 0($26)\nandi $27, $27, 0x3FF\nsw $27, 0($26)\n"
    "sync.p\neret\n.set pop\n");
static int normal(int cause) { (void)cause; ++normal_calls; return 0; }
static void out(const char* text) { while (*text) *(volatile u8*)0x1000F180 = (u8)*text++; }
static void number(s32 value) { char d[12]; int n = 0; u32 r = value < 0 ? 0u - (u32)value : (u32)value; if (value < 0) out("-"); do d[n++] = (char)('0' + r % 10), r /= 10; while (r); while (n) { char l[2] = {d[--n], 0}; out(l); } }
static void frames(int n) { int i; for (i = 0; i < n; ++i) { volatile u64* csr = (volatile u64*)0x12001000; *csr = 8; while (!(*csr & 8)) {} } }
int main(void) {
    s32 r;
    sys(0x10, 3, (u32)normal, 0, 0);
    SYS1(0x14, 3);
    frames(3);
    out("vint: before, the handler's calls "); number(normal_calls); out("\n");
    normal_calls = 0;
    r = sys(0x0F, N, (u32)vraw, 0, 0);
    frames(3);
    out("vint: number "); number(N); out(" returned "); number(r);
    out(", the function's calls "); number(raw_calls); out(", the handler's "); number(normal_calls); out("\n");
    raw_calls = normal_calls = 0;
    r = sys(0x0F, N, 0, 0, 0);
    frames(3);
    out("vint: number given 0 returned "); number(r);
    out(", the function's calls "); number(raw_calls); out(", the handler's "); number(normal_calls); out("\nvint: finished\n");
    for (;;) {}
}
