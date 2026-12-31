// The calls that change the processor's Config register, asked of Sony's: CpuConfig and its
// form for a handler, EnableCache and DisableCache, and call 0x65 with its form 0x69, which
// has no name. The register's five bits that they move are noted after each as five digits:
// bit 18, 13, 12, 17 and 16. Everything is turned on first and left on, as Sony's has it.
//
// Not asked: CpuConfig with 6 or more, which stopped Sony's kernel in the emulator, and
// KSeg0, after which Config read 0 whatever it was given
// (experiments/2026-12-30/cpuconfig).
//
// Built with PROBE_CONSOLE (build/probes/console) it asks CpuConfig and its form alone:
// turning a cache off on a console may lose what it holds, as FlushCache given 1 does
// (docs/ee-kernel/start.md), and call 0x65 sits among the cache's calls with no name.

#include "probe.h"

enum {
    K_EnableCache = 0x61, K_DisableCache = 0x62, K_Call65 = 0x65, K_CpuConfig = 0x66,
    K_Call69 = -0x69, K_iCpuConfig = -0x6A,
};
enum { MARK = 0x5A5A5A5A };

// The call, with $v0 holding a mark first: a call that says nothing gives the mark back
s32 marked(s32 number, u32 a);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl marked\nmarked:\n"
    "move $3, $4\nmove $4, $5\n"
    "lui $2, 0x5A5A\nori $2, $2, 0x5A5A\nsyscall\njr $31\nnop\n.set pop\n");

static u32 config_now(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $16" : "=r"(value));
    return value;
}

static s32 bits(void) {
    const u32 config = config_now();
    return (s32)(((config >> 18) & 1) * 10000 + ((config >> 13) & 1) * 1000 + ((config >> 12) & 1) * 100
                 + ((config >> 17) & 1) * 10 + ((config >> 16) & 1));
}

int main(void) {
    static char names[64][56];
    int named = 0, n;

    for (n = 0; n < 3; ++n) {
        marked(K_CpuConfig, (u32)n);
    }
#ifndef PROBE_CONSOLE
    marked(K_EnableCache, 3);
#endif
    note("bits-with-everything-turned-on", bits());
    for (n = 0; n < 6; ++n) {
        static const int order[6] = {3, 0, 4, 1, 5, 2};
        const s32 answer = marked(K_CpuConfig, (u32)order[n]);
        snprintf(names[named], sizeof names[named], "cpu-config-%d-returns-config-as-it-leaves-it", order[n]);
        note(names[named++], (u32)answer == config_now());
        snprintf(names[named], sizeof names[named], "bits-after-cpu-config-%d", order[n]);
        note(names[named++], bits());
    }
    note("icpu-config-3-returns-config-as-it-leaves-it", (u32)marked(K_iCpuConfig, 3) == config_now());
    note("bits-after-icpu-config-3", bits());
    marked(K_iCpuConfig, 0);
#ifndef PROBE_CONSOLE
    for (n = 0; n < 4; ++n) {
        snprintf(names[named], sizeof names[named], "disable-cache-%d-says-nothing", n);
        note(names[named++], marked(K_DisableCache, (u32)n) == MARK);
        snprintf(names[named], sizeof names[named], "bits-after-disable-cache-%d", n);
        note(names[named++], bits());
        snprintf(names[named], sizeof names[named], "enable-cache-%d-says-nothing", n);
        note(names[named++], marked(K_EnableCache, (u32)n) == MARK);
        snprintf(names[named], sizeof names[named], "bits-after-enable-cache-%d", n);
        note(names[named++], bits());
        marked(K_EnableCache, 3);
    }
    marked(K_DisableCache, 3);
    note("call-0x65-returns", marked(K_Call65, 0));
    note("call-0x65-given-1-returns", marked(K_Call65, 1));
    note("call-0x69-returns", marked(K_Call69, 0));
    note("bits-after-those", bits());
    marked(K_EnableCache, 3);
#endif
    note("bits-at-the-end", bits());

    report("config");
    for (;;) {
        SleepThread();
    }
    return 0;
}
