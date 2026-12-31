// Which of the cache's calls comes back when a thread makes it, on a console: FlushCache,
// 0x64, and its form for a handler, 0x68, each given 0 to 3. probes/small.c stood in the
// handler's form given 0 on an SCPH-70011, made by a thread after five others of a
// semaphore's; this makes the cache's calls alone, and says each before it's made, so that
// the last line is the call that didn't come back.
//
// Nothing here lasts past the program.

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

int main(void) {
    static const struct {
        const char* name;
        s32 number;
    } calls[2] = {{"flush-cache", 0x64}, {"iflush-cache", -0x68}};
    for (int form = 0; form < 2; ++form) {
        for (u32 given = 0; given < 4; ++given) {
            printf("flush: about to make %s-%u\n", calls[form].name, (unsigned)given);
            const u32 start = count_now();
            const s32 answer = sys(calls[form].number, given, 0, 0, 0);
            const u32 took = count_now() - start;
            printf("flush: %s-%u returns %d after %u cycles\n", calls[form].name, (unsigned)given, (int)answer,
                   (unsigned)took);
        }
    }
    printf("flush: finished\n");
    SleepThread();
    return 0;
}
