// What every kernel probe shares. A probe asks the kernel what its calls do, case by case, and
// prints each answer on a line, "<probe>: <case> <value>", for scripts/probe to keep as the
// record when a console gave it and to hold Tabula to afterwards.
//
// A call is made by its number, with `syscall`, and not through PS2SDK's function for it, which
// for some calls is code of PS2SDK's own in place of the kernel's. PS2SDK is used for starting
// the program and for printing, and for the layout of what's passed.
//
// Answers are kept as they come and printed at the end, since printing makes calls of its own.
// A build with PROBE_TRACE (build/probes/trace) also prints each as it comes: it's what a probe
// that might stop a console is first run as there, to show how far it got.

#pragma once

#include <kernel.h>
#include <stdio.h>
#include <tamtypes.h>

// The call numbered `number`, as $v1 has it, negative for the forms made with interrupts off.
s32 sys(s32 number, u32 a, u32 b, u32 c, u32 d);
asm(".set push\n.set noreorder\n.text\n.align 3\n.globl sys\n"
    "sys:\n"
    "move $3, $4\n"
    "move $4, $5\n"
    "move $5, $6\n"
    "move $6, $7\n"
    "move $7, $8\n"
    "syscall\n"
    "jr $31\n"
    "nop\n.set pop\n");

#define SYS0(n) sys((n), 0, 0, 0, 0)
#define SYS1(n, a) sys((n), (u32)(a), 0, 0, 0)
#define SYS2(n, a, b) sys((n), (u32)(a), (u32)(b), 0, 0)

struct Answer {
    const char* what;
    s32 value;
};
static struct Answer answers[512];
static int answered;

// Keeps an answer, to print at the end.
static void note(const char* what, s32 value) {
    if (answered < (int)(sizeof answers / sizeof answers[0])) {
        answers[answered].what = what;
        answers[answered].value = value;
        ++answered;
    }
#ifdef PROBE_TRACE
    printf("trace: %s %d\n", what, (int)value);
#endif
}

// Prints every answer, and the line that says the probe is done.
static void report(const char* probe) {
    int i;
    for (i = 0; i < answered; ++i) {
        printf("%s: %s %d\n", probe, answers[i].what, (int)answers[i].value);
    }
    printf("%s: finished, %d answers\n", probe, answered);
}
