// What Sony's IOP does when a module asks for memory, seen in the emulator: watched, not
// measured (docs/design.md). The module asks sysmem for blocks from the bottom, from the
// top and at an address, and says where they lie by each other, never the addresses
// themselves, which are the loader's own. The EE's half, loader.c, loads it.

#include <loadcore.h>
#include <stdio.h>
#include <sysmem.h>

int _start(int argc, char* argv[]) {
    const unsigned free_before = QueryTotalFreeMemSize();
    char* low = AllocSysMemory(0, 100, 0);
    char* next = AllocSysMemory(0, 0x300, 0);
    printf("watch: from-the-bottom got %d, on-a-256 %d, the-next-is-above-by %d\n", low != 0,
           ((unsigned)low & 0xFF) == 0, (int)(next - low));
    // Whether addresses are the plain ones, under 0x80000000, or the kernel's
    printf("watch: memory's-address-is-a-plain-one %d, and the module's own %d, and its stack's %d\n",
           (unsigned)low < 0x80000000, (unsigned)_start < 0x80000000, (unsigned)&argc < 0x80000000);
    printf("watch: free-memory-less-by %u\n", free_before - (unsigned)QueryTotalFreeMemSize());
    char* high = AllocSysMemory(1, 100, 0);
    char* higher = AllocSysMemory(1, 100, 0);
    printf("watch: from-the-top is-above-the-bottom's %d, on-a-256 %d, the-next-is-below-by %d\n",
           high > next, ((unsigned)high & 0xFF) == 0, (int)(high - higher));
    char* at = AllocSysMemory(2, 0x200, low + 0x1000);
    printf("watch: at-an-address got-it-there %d\n", at == low + 0x1000);
    printf("watch: at-an-address-that's-taken %d\n", AllocSysMemory(2, 0x200, low) != 0);
    printf("watch: of-no-size %d\n", AllocSysMemory(0, 0, 0) != 0);
    printf("watch: of-more-than-there-is %d\n", AllocSysMemory(0, 0x400000, 0) != 0);
    printf("watch: in-a-way-not-known %d\n", AllocSysMemory(3, 100, 0) != 0);
    printf("watch: free %d", FreeSysMemory(next));
    printf(" again %d", FreeSysMemory(next));
    printf(" inside-a-block %d", FreeSysMemory(low + 16));
    printf(" nothing %d\n", FreeSysMemory(0));
    char* reused = AllocSysMemory(0, 0x300, 0);
    printf("watch: the-freed-block-is-given-again %d\n", reused == next);
    FreeSysMemory(reused);
    FreeSysMemory(low);
    FreeSysMemory(high);
    FreeSysMemory(higher);
    FreeSysMemory(at);
    printf("watch: all-given-back, free-memory-as-before %d\n",
           free_before == (unsigned)QueryTotalFreeMemSize());
    printf("watch: the-largest-free-is-under-the-total %d\n", QueryMaxFreeMemSize() <= QueryTotalFreeMemSize());
    return MODULE_RESIDENT_END;
}
