// Tabula's promise (docs/ee-kernel/way-in.md): every register comes back from a system call
// as it went in, but the answer's, $v0's low half. Sony's kernel promises less, and what it
// keeps was measured for three calls (sysregs.c). This asks Tabula's kernel alone, of every
// call it answers that can be made here with nothing set up: each register is given a
// pattern in both of its halves, the call is made, and what doesn't come back is counted.
// Each answer is that count, which is to be 0.
//
// Looked at: `at`, $v1 (the call's number) and every register after it to `t9`, `gp`, `sp`,
// `fp` and `ra`, in both halves; $v0's high half; HI, LO and their second halves; the shift
// amount; the FPU's 32 and its control word. Not looked at: $zero, and the two registers
// that are the kernel's to use.
//
// The calls and how each is made are everycall.h's, which calls.c shares.

#define PROBE "promise"
#define LOSSES
#include "everycall.h"
