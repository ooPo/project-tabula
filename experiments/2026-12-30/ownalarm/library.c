// What Sony's own alarm calls, 0x18 and 0x19 with 0x1E and 0x1F for a handler, do in a program
// that starts the ordinary way, with its library's alarms put in the kernel's place: under BIOS
// 2.00 it stops when the alarm comes due. It prints by the EE's serial port. Not for a console.
// Watched, not measured.
#include "probe.h"
#define T3_COUNT (*(volatile u32*)0x10001800)
#define T3_COMP (*(volatile u32*)0x10001820)
#define T3_MODE (*(volatile u32*)0x10001810)
#define I_MASK (*(volatile u32*)0x1000F010)
static volatile int calls, lib_calls;
static void rings(s32 id, u16 time, void* argument) { (void)id; (void)time; (void)argument; ++calls; }
static void lib_rings(s32 id, u16 time, void* argument) { (void)id; (void)time; (void)argument; ++lib_calls; }
static void wait(int n) { volatile int i; for (i = 0; i < n * 1000000; ++i) {} }
static void out(const char* text) { while (*text) *(volatile u8*)0x1000F180 = (u8)*text++; }
static void number(s32 value) { char d[12]; int n = 0; u32 r = value < 0 ? 0u - (u32)value : (u32)value; if (value < 0) out("-"); do d[n++] = (char)('0' + r % 10), r /= 10; while (r); while (n) { char l[2] = {d[--n], 0}; out(l); } }
#define SAY(text, value) (out("own: " text " "), number(value), out("\n"))
int main(void) {
    s32 a, b, c;
    SAY("mode", (s32)T3_MODE); SAY("comp", (s32)T3_COMP); SAY("mask-12", (I_MASK >> 12) & 1);
    a = sys(0x18, 100, (u32)rings, 0x1234, 0);
    SAY("own set returns", a);
    SAY("mode after", (s32)T3_MODE); SAY("comp less count", (s32)((T3_COMP - T3_COUNT) & 0xFFFF)); SAY("mask-12", (I_MASK >> 12) & 1);
    wait(20);
    SAY("own calls after a wait", calls);
    b = sys(0x18, 60000, (u32)rings, 0, 0);
    SAY("own set again returns", b);
    c = sys(0x19, (u32)b, 0, 0, 0);
    SAY("own release returns", c);
    SAY("own release again returns", sys(0x19, (u32)b, 0, 0, 0));
    SAY("own release of the first returns", sys(0x19, (u32)a, 0, 0, 0));
    SAY("own release -1 returns", sys(0x19, (u32)-1, 0, 0, 0));
    SAY("own release 1000 returns", sys(0x19, 1000, 0, 0, 0));
    a = sys(0xFC, 100, (u32)lib_rings, 0, 0);
    SAY("library set returns", a);
    wait(20);
    SAY("library calls after a wait", lib_calls); SAY("own calls by then", calls);
    a = sys(-0x1E, 100, (u32)rings, 0, 0);
    SAY("own iset returns", a);
    SAY("own irelease returns", sys(-0x1F, (u32)a, 0, 0, 0));
    { int n; s32 last = 0; for (n = 0; n < 80; ++n) { last = sys(0x18, 60000, (u32)rings, 0, 0); if (last < 0) break; } SAY("own sets made before refused", n); SAY("refusal", last); }
    out("own: finished\n");
    for (;;) {}
}
