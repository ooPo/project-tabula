// What calls 0x50 to 0x53 return under Sony's BIOS 2.00 as the kernel's state is changed: PS2SDK
// names them for event flags, and they turned out to count threads, semaphores, alarms of the
// kernel's own and handlers. Each line is the four answers after one change. The thread and
// the handler made here are given `main` for their function, so the lines come round again
// when the handler is first called: untidy, and it shows the handlers' count from inside one.
// It prints by the EE's serial port. Not for a console. Watched, not measured.
#include "probe.h"
static void out(const char* text) { while (*text) *(volatile u8*)0x1000F180 = (u8)*text++; }
static void hex(u32 v) { int i; for (i = 28; i >= 0; i -= 4) { char l[2] = {"0123456789abcdef"[(v >> i) & 15], 0}; out(l); } }
// The call, with $v0 holding a mark first: a call that says nothing gives the mark back
s32 marked(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl marked\nmarked:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\n"
    "lui $2, 0x5A5A\nori $2, $2, 0x5A5A\nsyscall\njr $31\nnop\n.set pop\n");
static u32 block[16];
static void show(const char* what, s32 r) {
    int i;
    out("ev: "); out(what); out(" -> "); hex((u32)r); out(" ;");
    for (i = 0; i < 6; ++i) { out(" "); hex(block[i]); }
    out("\n");
}
static void fill(void) { int i; for (i = 0; i < 16; ++i) block[i] = 0x11110000u + (u32)i; }
int main(void) {
    static u8 stack[0x1000] __attribute__((aligned(16)));
    static ee_thread_t thread; static ee_sema_t sema; s32 id, s;
#define FOUR(what) (out("ev: " what ":"), out(" "), hex((u32)marked(0x50,0,0,0,0)), out(" "), hex((u32)marked(0x51,0,0,0,0)), out(" "), hex((u32)marked(0x52,0,0,0,0)), out(" "), hex((u32)marked(-0x53,0,0,0,0)), out("\n"))
    FOUR("to begin with");
    thread.func = (void*)main; thread.stack = stack; thread.stack_size = sizeof stack; thread.gp_reg = &_gp; thread.initial_priority = 100;
    id = SYS1(0x20, &thread); FOUR("with a thread made");
    SYS2(0x22, id, 0); FOUR("and started");
    SYS1(0x37, id); FOUR("and suspended");
    sema.max_count = 1; s = SYS1(0x40, &sema); FOUR("with a semaphore made");
    SYS2(0x29, 0, 30); FOUR("at priority 30");
    sys(0x02, 0, 3, 1, 0); FOUR("with PAL set");
    sys(0x02, 1, 2, 0, 0); FOUR("with NTSC set");
    sys(0x10, 3, (u32)main, 0, 0); SYS1(0x14, 3); FOUR("with a handler added");
    sys(0x18, 60000, (u32)main, 0, 0); FOUR("with an alarm of Sony's own set");
    (void)s;
    out("ev: finished\n");
    for (;;) {}
}
