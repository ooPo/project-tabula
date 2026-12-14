// The two calls that add and remove a handler for one of the link's own interrupt causes,
// numbers 10 and 11, which PS2SDK's public header names AddSbusIntcHandler and
// RemoveSbusIntcHandler. One of the census's games removes cause 0's sixteen times and
// never adds one, so what's asked first is what removing answers when nothing was added.
// The handler given is never called here: nothing raises its cause.
//
// Not for a console yet: its record is Sony's kernel run in the emulator (scripts/probe).

#include "probe.h"

enum { K_AddSbusIntcHandler = 10, K_RemoveSbusIntcHandler = 11 };

static void handler(int call) {
    (void)call;
}

int main(void) {
    note("remove-cause-0-with-none-added", SYS1(K_RemoveSbusIntcHandler, 0));
    note("remove-cause-0-again", SYS1(K_RemoveSbusIntcHandler, 0));
    note("remove-cause-1-with-none-added", SYS1(K_RemoveSbusIntcHandler, 1));
    note("remove-cause-2-with-none-added", SYS1(K_RemoveSbusIntcHandler, 2));
    note("add-cause-2", SYS2(K_AddSbusIntcHandler, 2, handler));
    note("add-cause-2-again", SYS2(K_AddSbusIntcHandler, 2, handler));
    note("remove-cause-2", SYS1(K_RemoveSbusIntcHandler, 2));
    note("remove-cause-2-again", SYS1(K_RemoveSbusIntcHandler, 2));
    note("add-cause-2-after-removing", SYS2(K_AddSbusIntcHandler, 2, handler));
    note("remove-cause-2-at-the-end", SYS1(K_RemoveSbusIntcHandler, 2));
    report("sbus");
    for (;;) {
        SleepThread();
    }
    return 0;
}
