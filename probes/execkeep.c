// What ExecPS2 leaves of two things a program gave the kernel: a function for a system
// call's number, by SetSyscall, and a word of the link's numbered ones that no library uses.
// The program starts itself again at its own start, as probes/exec.c does, and its second
// run asks. LoadExecPS2 keeps both (docs/ee-kernel/loadexec.md).
//
// The number given a function is 125, which no program of the census makes and ps2mcp's
// loader hasn't got in its file. Its record is a console's since 2026-12-14. Like exec.c,
// it starts itself again, which ends ps2mcp's part on the EE: under Sony's kernel that costs
// the console's button every time, and it did, twice (docs/console.md). Under Tabula's
// kernel handed a console, the watch brings the loader back.

#include "probe.h"

enum { K_ExecPS2 = 0x07, K_SetSyscall = 0x74, K_SifSetReg = 0x79, K_SifGetReg = 0x7A, K_Marked = 0x7D };
enum { MARK = 0x4D41524B, WORD = 0x80000010, WORD_MARK = 0x1A7AB004 };

extern void* _gp;
extern void __start(void);

// Kept from the first run to the second: in data, which the start-up code doesn't clear
int run = 1;
s32 first_answer = 1;
char argument_0[] = "probe:execkeep";
char* arguments[2] = {argument_0, 0};

static u32 marked(void) {
    return MARK;
}

int main(void) {
    if (run == 1) {
        SYS2(K_SetSyscall, K_Marked, marked);
        first_answer = SYS0(K_Marked);
        SYS2(K_SifSetReg, WORD, WORD_MARK);
        run = 2;
        sys(K_ExecPS2, (u32)__start, (u32)&_gp, 1, (u32)arguments);
        run = 3; // ExecPS2 came back
    }
    note("exec-returned", run == 3);
    note("first-run-the-given-function-answered-its-mark", (u32)first_answer == MARK);
    note("second-run-the-given-function-still-answers-its-mark", (u32)SYS0(K_Marked) == MARK);
    note("second-run-the-link's-marked-word-has-its-mark", (u32)SYS1(K_SifGetReg, WORD) == WORD_MARK);
    report("execkeep");
    for (;;) {
        SleepThread();
    }
    return 0;
}
