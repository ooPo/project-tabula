// What each of the kernel's calls answers, one after another in one program: the breadth of
// the kernel in a run, where the other probes each ask one family in depth. The calls and
// how each is made are everycall.h's, which promise.c shares; this notes each call's answer,
// $v0's low half. A call that answers nothing leaves there the pattern it was given,
// 0x22220202.
//
// Watched, never measured: the record is Sony's BIOS run in the emulator. It isn't for a
// console as it stands. It makes handlers' forms from a thread and takes away a handler
// that was never added, which is the kind of thing that has stopped Sony's kernel there.

#define PROBE "calls"
#include "everycall.h"
