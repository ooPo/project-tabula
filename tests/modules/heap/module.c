// What Sony's IOP does with the heap library, seen in the emulator: watched, not measured
// (docs/design.md). A thread manager keeps its threads' records in a heap of this
// library's. Where things are is the library's own business: what's said is whether a
// piece was given, how far apart pieces are, and how the sizes move. The EE's half,
// loader.c, loads it.

#include <heaplib.h>
#include <loadcore.h>
#include <stdio.h>
#include <sysmem.h>

static void filled(unsigned char* at, unsigned size, unsigned char with) {
    for (unsigned i = 0; i < size; ++i) {
        at[i] = with;
    }
}

static int holds(const unsigned char* at, unsigned size, unsigned char with) {
    for (unsigned i = 0; i < size; ++i) {
        if (at[i] != with) {
            return 0;
        }
    }
    return 1;
}

static void one(int size, int flag) {
    const int before = QueryTotalFreeMemSize();
    void* heap = CreateHeap(size, flag);
    printf("watch: create %d flag %d: given %d memory-taken %d\n", size, flag, heap != 0,
           before - (int)QueryTotalFreeMemSize());
    if (!heap) {
        return;
    }
    const int room = HeapTotalFreeSize(heap);
    printf("watch: free-at-first %d\n", room);
    unsigned char* a = AllocHeapMemory(heap, 100);
    unsigned char* b = AllocHeapMemory(heap, 100);
    unsigned char* c = AllocHeapMemory(heap, 1);
    unsigned char* d = AllocHeapMemory(heap, 0);
    printf("watch: pieces given %d %d %d %d on-4-bytes %d apart %d %d %d\n", a != 0, b != 0, c != 0,
           d != 0, !(((unsigned)a | (unsigned)b | (unsigned)c) & 3), a && b ? (int)(b - a) : 0,
           b && c ? (int)(c - b) : 0, c && d ? (int)(d - c) : 0);
    printf("watch: free-after-four %d\n", room - HeapTotalFreeSize(heap));
    if (!a || !b) { // Too small a heap for the rest
        printf("watch: free-nothing %d\n", FreeHeapMemory(heap, 0));
        DeleteHeap(heap);
        printf("watch: deleted: memory-taken %d\n", before - (int)QueryTotalFreeMemSize());
        return;
    }
    filled(a, 100, 0xA5);
    filled(b, 100, 0x5A);
    printf("watch: free-the-first %d\n", FreeHeapMemory(heap, a));
    printf("watch: the-second-still-holds %d\n", holds(b, 100, 0x5A));
    printf("watch: free-it-again %d\n", FreeHeapMemory(heap, a));
    printf("watch: free-what-isn't-a-piece %d\n", FreeHeapMemory(heap, b + 8));
    unsigned char* again = AllocHeapMemory(heap, 100);
    printf("watch: the-same-size-again is-the-first's-place %d\n", again == a);
    unsigned char* big = AllocHeapMemory(heap, size * 2);
    printf("watch: a-piece-of-twice-the-heap given %d memory-taken-now %d\n", big != 0,
           before - (int)QueryTotalFreeMemSize());
    int count = 0; // Until there's no more, or sixty
    while (count < 60 && AllocHeapMemory(heap, 64)) {
        ++count;
    }
    printf("watch: pieces-of-64-until-none %d memory-taken-now %d\n", count,
           before - (int)QueryTotalFreeMemSize());
    DeleteHeap(heap);
    printf("watch: deleted: memory-taken %d\n", before - (int)QueryTotalFreeMemSize());
}

// How a heap that may grow does: when it takes more memory, and how much
static void growth(int size, int piece) {
    const int before = QueryTotalFreeMemSize();
    void* heap = CreateHeap(size, 1);
    int taken = before - (int)QueryTotalFreeMemSize(), changes = 0;
    printf("watch: grows: heap %d pieces of %d: free %d\n", size, piece, HeapTotalFreeSize(heap));
    for (int count = 1; count <= 400 && changes < 5; ++count) {
        AllocHeapMemory(heap, piece);
        const int now = before - (int)QueryTotalFreeMemSize();
        if (now != taken) {
            printf("watch: grows: at-piece %d took %d more: free %d\n", count, now - taken,
                   HeapTotalFreeSize(heap));
            taken = now;
            ++changes;
        }
    }
    DeleteHeap(heap);
    printf("watch: grows: deleted: memory-taken %d\n", before - (int)QueryTotalFreeMemSize());
}

int _start(int argc, char* argv[]) {
    one(1024, 0);
    one(1024, 1);
    one(4096, 1);
    one(100, 0);
    one(0, 0);
    growth(1024, 64);
    growth(1024, 500);
    growth(1024, 1000);
    growth(1000, 64);
    growth(4096, 64);
    printf("watch: free-in-no-heap %d\n", FreeHeapMemory(0, 0));
    return MODULE_RESIDENT_END;
}
