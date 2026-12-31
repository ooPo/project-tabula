// Which of the cache's calls comes back when a thread makes it, on a console: FlushCache,
// 0x64, and its form for a handler, 0x68, each given 0 to 3. probes/small.c stood in the
// handler's form given 0 on an SCPH-70011, made by a thread after five others of a
// semaphore's; this makes the cache's calls alone, and says each before it's made, so that
// the last line is the call that didn't come back.
//
// Nothing here lasts past the program.
//
// On the SCPH-70011 the first, FlushCache of 0, came back, and the second, of 1, didn't
// (measured-70011.txt).

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\nsys:\n"
    "move $3, $4\nmove $4, $5\nmove $5, $6\nmove $6, $7\nmove $7, $8\n"
    "syscall\njr $31\nnop\n.set pop\n");

static u32 count_now(void) {
    u32 value;
    asm volatile("mfc0 %0, $9" : "=r"(value));
    return value;
}

static void make(const char* name, s32 number, u32 given) {
    printf("flush: about to make %s-%u\n", name, (unsigned)given);
    const u32 start = count_now();
    const s32 answer = sys(number, given, 0, 0, 0);
    const u32 took = count_now() - start;
    printf("flush: %s-%u returns %d after %u cycles\n", name, (unsigned)given, (int)answer, (unsigned)took);
}

// With nothing given, both forms with 0 to 3 in turn. Given words, those calls in that
// order: f0 and f2 are FlushCache of 0 and of 2, i0 its handler's form of 0.
int main(int argc, char** argv) {
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            const int handlers = argv[i][0] == 'i';
            make(handlers ? "iflush-cache" : "flush-cache", handlers ? -0x68 : 0x64, (u32)(argv[i][1] - '0') & 3);
        }
    } else {
        for (int form = 0; form < 2; ++form) {
            for (u32 given = 0; given < 4; ++given) {
                make(form ? "iflush-cache" : "flush-cache", form ? -0x68 : 0x64, given);
            }
        }
    }
    printf("flush: finished\n");
    SleepThread();
    return 0;
}
