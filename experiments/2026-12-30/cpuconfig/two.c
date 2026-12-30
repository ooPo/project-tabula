// Two kernel calls made one after the other, with the processor's Config register read after
// each, for mapping the calls that change it: `pair` builds this with the two calls' numbers
// and arguments and runs it under Sony's BIOS 2.00 in the emulator. Each call is made with
// $v0 holding 0x5A5A5A5A first, so one that says nothing gives that back. It prints by the
// EE's serial port. Not for a console: some of these stop Sony's kernel. Watched, not measured.
#include "probe.h"
static void out(const char* text) { while (*text) *(volatile u8*)0x1000F180 = (u8)*text++; }
static void hex(u32 v) { int i; for (i = 28; i >= 0; i -= 4) { char l[2] = {"0123456789abcdef"[(v >> i) & 15], 0}; out(l); } }
// The call, with $v0 holding a mark first: a call that says nothing gives the mark back
s32 marked(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl marked\nmarked:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\n"
    "lui $2, 0x5A5A\nori $2, $2, 0x5A5A\nsyscall\njr $31\nnop\n.set pop\n");
static u32 config_now(void) { u32 v; __asm__ volatile("mfc0 %0, $16" : "=r"(v)); return v; }
int main(void) {
    s32 r;
    out("two: begins config "); hex(config_now()); out("\n");
    r = marked(NUM, ARG, 0, 0, 0);
    out("two: first "); hex((u32)r); out(" config "); hex(config_now()); out("\n");
    r = marked(NUM2, ARG2, 0, 0, 0);
    out("two: then "); hex((u32)r); out(" config "); hex(config_now()); out("\n");
    out("two: finished\n");
    for (;;) {}
}
