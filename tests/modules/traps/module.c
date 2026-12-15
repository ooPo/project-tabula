// How Sony's exception manager enters a module's handler for one of the processor's
// exceptions, how it joins handlers to each other, and what it refuses, seen in the
// emulator: watched, not measured (docs/design.md). PS2SDK's trap module, which ps2mcp's
// catches a module's fault with, registers handlers this way (docs/history/monitor.md). The
// exception used is a break instruction's, 9.
#include <excepman.h>
#include <stdio.h>
#include <thbase.h>

// A handler is PS2SDK's public exception_handler_struct_t: a word the manager joins it to
// the next by, a word of its own, and its code. Each of these keeps every register it's
// entered with, and the exception's three registers, touching only the two that are the
// kernel's ($26, $27), and returns to the instruction after the one that trapped.
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".macro HANDLER name\n"
    "    .data\n    .balign 4\n    .globl \\name\n"
    "\\name: .word 0, 0\n"
    "    sw    $26, -4($29)\n"
    "    lui   $26, %hi(\\name\\()_seen)\n"
    "    addiu $26, $26, %lo(\\name\\()_seen)\n"
    "    .irp r,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,27,28,29,30,31\n"
    "    sw    $\\r, 4*\\r($26)\n"
    "    .endr\n"
    "    mfc0  $27, $14\n    nop\n    sw    $27, 128($26)\n"
    "    mfc0  $27, $13\n    nop\n    sw    $27, 132($26)\n"
    "    mfc0  $27, $12\n    nop\n    sw    $27, 136($26)\n"
    "    lw    $27, -4($29)\n    nop\n    sw    $27, 104($26)\n"
    "    mfc0  $27, $8\n    nop\n    sw    $27, 0($26)\n"
    "    .irp w,0,1,2,3,4\n"
    "    lw    $27, 0x400+4*\\w($0)\n    nop\n    sw    $27, 144+4*\\w($26)\n"
    "    .endr\n"
    "    lui   $27, %hi(order)\n    lw    $27, %lo(order)($27)\n    nop\n    addiu $27, $27, 1\n"
    "    sw    $27, 140($26)\n"
    "    lui   $26, %hi(order)\n    sw    $27, %lo(order)($26)\n"
    "    lui   $26, %hi(\\name\\()_passes)\n    lw    $26, %lo(\\name\\()_passes)($26)\n    nop\n"
    "    beqz  $26, 1f\n    nop\n"
    "    lui   $26, %hi(\\name)\n    lw    $26, %lo(\\name)($26)\n    nop\n    jr    $26\n    nop\n"
    "1:  mfc0  $26, $14\n    nop\n    addiu $26, $26, 4\n    jr    $26\n    rfe\n"
    ".endm\n"
    "HANDLER first\nHANDLER second\nHANDLER third\n"
    // void trigger(unsigned* after): marks the registers a function needn't keep, traps, and
    // keeps what they hold after.
    "    .text\n    nop\n    .globl trigger\n    .globl trapped\n"
    "trigger:\n"
    "    .irp r,1,2,3,5,6,7,8,9,10,11,12,13,14,15,24,25\n"
    "    lui   $\\r, 0xA1A1\n    ori   $\\r, $\\r, \\r\n"
    "    .endr\n"
    "    lui   $26, 0xA1A1\n    ori   $26, $26, 26\n    lui   $27, 0xA1A1\n    ori   $27, $27, 27\n"
    "trapped:\n"
    "    break\n"
    "    .irp r,1,2,3,5,6,7,8,9,10,11,12,13,14,15,24,25,29\n"
    "    sw    $\\r, 4*\\r($4)\n"
    "    .endr\n"
    "    jr    $31\n    nop\n"
    ".set pop\n");

extern exception_handler_struct_t first, second, third;
unsigned first_seen[41], second_seen[41], third_seen[41], order;
unsigned first_passes, second_passes, third_passes;
extern void trigger(unsigned* after);
extern char trapped[];
static unsigned after[32];
static const int marked[] = {1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25};

static void told(const char* what, const unsigned* seen) {
    int i;
    printf("watch: %s: registers not as they were:", what);
    for (i = 0; i < 16; ++i) {
        if (seen[marked[i]] != (0xA1A10000u | (unsigned)marked[i])) {
            printf(" %d", marked[i]);
        }
    }
    printf(" (end)\n");
}

int _start(int argc, char* argv[]) {
    int result, i;

    result = RegisterPriorityExceptionHandler(9, 1, &first);
    printf("watch: register returns %d, and the handler's first word is nothing %d, its second %x\n", result,
           first.next == 0, (unsigned)first.info);
    trigger(after);
    printf("watch: the handler was entered %d times\n", order);
    told("at the handler", first_seen);
    told("after it returned", after);
    printf("watch: where it trapped is given %d, the cause's code %d, in a delay slot %d, status's low bits %02x\n",
           first_seen[32] == (unsigned)trapped, (first_seen[33] >> 2) & 31, first_seen[33] >> 31,
           first_seen[34] & 0x3F);
    printf("watch: the stack at the handler is the thread's %d\n", first_seen[29] == after[29]);
    {
        // What the system keeps in low memory before the handler is entered, which the
        // handler copied as it was entered: a later interrupt writes there again. Of the
        // cause, its code is compared: which interrupts wait can change between readings.
        const unsigned* low = &first_seen[36];
        trigger(after);
        printf("watch: at 400 is register 1's %d, at 404 where it trapped %d, at 408 the status %d, at 40c the cause %d, at 410 register 26's %d\n",
               low[0] == 0xA1A10001, low[1] == (unsigned)trapped, low[2] == first_seen[34],
               (low[3] & 0x8000007C) == (first_seen[33] & 0x8000007C), low[4] == 0xA1A1001A);
        printf("watch: register 1 at the handler is the handler's code %d, its record %d; register 26 is %d %d, 27 is %d %d\n",
               first_seen[1] == (unsigned)&first + 8, first_seen[1] == (unsigned)&first,
               first_seen[26] == (unsigned)&first + 8, first_seen[26] == (unsigned)&first,
               first_seen[27] == (unsigned)&first + 8, first_seen[27] == (unsigned)&first);
    }
    {
        void* was = first.next;
        result = RegisterPriorityExceptionHandler(9, 2, &second);
        printf("watch: a second after it by priority: returns %d; the first's word changed %d, is the second's record %d, its code %d\n",
               result, first.next != was, (void*)first.next == (void*)&second,
               (void*)first.next == (void*)((char*)&second + 8));
        printf("watch: the second's word is what the first's was %d\n", (void*)second.next == was);
        order = 0;
        trigger(after);
        printf("watch: with two, entered %d times: the first %d, the second %d\n", order, first_seen[35], second_seen[35]);
        result = RegisterPriorityExceptionHandler(9, 0, &third);
        printf("watch: a third before both: returns %d; its word is the first's record %d, its code %d\n", result,
               (void*)third.next == (void*)&first, (void*)third.next == (void*)((char*)&first + 8));
        printf("watch: register the third again %d\n", RegisterPriorityExceptionHandler(9, 0, &third));
        printf("watch: release the third %d, again %d\n", ReleaseExceptionHandler(9, &third), ReleaseExceptionHandler(9, &third));
        result = RegisterPriorityExceptionHandler(9, 3, &third);
        ReleaseExceptionHandler(9, &third);
        printf("watch: priority 3 returns %d", result);
        result = RegisterPriorityExceptionHandler(9, 4, &third);
        ReleaseExceptionHandler(9, &third);
        printf(", 4 returns %d", result);
        result = RegisterPriorityExceptionHandler(9, -1, &third);
        ReleaseExceptionHandler(9, &third);
        printf(", -1 returns %d\n", result);
        result = RegisterPriorityExceptionHandler(15, 1, &third);
        ReleaseExceptionHandler(15, &third);
        printf("watch: exception 15 returns %d", result);
        result = RegisterPriorityExceptionHandler(16, 1, &third);
        ReleaseExceptionHandler(16, &third);
        printf(", 16 returns %d", result);
        result = RegisterPriorityExceptionHandler(-1, 1, &third);
        ReleaseExceptionHandler(-1, &third);
        printf(", -1 returns %d\n", result);
        result = RegisterExceptionHandler(9, &third);
        printf("watch: registered with no priority given: returns %d, and it's after the first %d\n", result,
               (void*)first.next == (void*)((char*)&third + 8));
        ReleaseExceptionHandler(9, &third);
        result = RegisterPriorityExceptionHandler(9, 1, &third);
        printf("watch: registered at the first's own priority: it's after the first %d, before it %d\n",
               (void*)first.next == (void*)((char*)&third + 8), (void*)third.next == (void*)((char*)&first + 8));
        ReleaseExceptionHandler(9, &third);
        // A priority is its two low bits
        RegisterPriorityExceptionHandler(9, 4, &third);
        printf("watch: one at priority 4 is before the first, which is at 1: %d\n",
               (void*)third.next == (void*)((char*)&first + 8));
        ReleaseExceptionHandler(9, &third);
        RegisterPriorityExceptionHandler(9, -1, &third);
        printf("watch: one at priority -1 is after the second, which is at 2: %d\n",
               (void*)second.next == (void*)((char*)&third + 8));
        ReleaseExceptionHandler(9, &third);
        printf("watch: release the second %d; the first's word is as before %d\n", ReleaseExceptionHandler(9, &second),
               first.next == was);
        printf("watch: release with the wrong exception %d\n", ReleaseExceptionHandler(10, &first));
    }
    {
        void* was = first.next;
        result = RegisterDefaultExceptionHandler(&third);
        printf("watch: a handler for any left over: returns %d; the first's word changed %d, is its code %d; its own word is what the first's was %d\n",
               result, first.next != was, (void*)first.next == (void*)((char*)&third + 8), (void*)third.next == was);
        order = 0;
        first_passes = 1;
        trigger(after);
        printf("watch: the first passing it on: entered %d times, the first %d, the one for any %d\n", order, first_seen[35],
               third_seen[35]);
        told("at the one passed to", third_seen);
        first_passes = 0;
        printf("watch: release it %d, again %d; the first's word is as before %d\n", ReleaseDefaultExceptionHandler(&third),
               ReleaseDefaultExceptionHandler(&third), first.next == was);
    }
    result = ReleaseExceptionHandler(9, &first);
    printf("watch: release returns %d\n", result);

    // --- The system's own handler of system calls, which a thread that waits makes, is
    // among the rest at priority 2: a module's at 2 is entered before it, and one at 3 never.
    {
        int priority;
        third_passes = 1;
        for (priority = 2; priority <= 3; ++priority) {
            order = 0;
            RegisterPriorityExceptionHandler(8, priority, &third);
            for (i = 0; i < 5; ++i) {
                DelayThread(2000);
            }
            ReleaseExceptionHandler(8, &third);
            printf("watch: a handler of system calls at priority %d, which passes each on, was entered as the thread waited: %d\n",
                   priority, order > 0);
        }
        third_passes = 0;
    }
    printf("watch: module finished\n");
    return 1;
}
