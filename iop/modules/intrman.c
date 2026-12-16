// INTRMAN as a module of its own: the interrupt manager a game's own LOADCORE loads from
// Tabula's ROM when its image has no INTRMAN, as none of the census's has
// (docs/history/milestone-4.md). The lines and their handlers are ../intr.c, the core's own source.
// What's here is what only a module needs: its start, its handlers given to the exception
// manager, and the
// calls a thread manager that isn't Tabula's makes to have threads switched
// (docs/iop/corestart.md).

#define PIECE "INTRMAN"
#include "common.c"
#include "../intr.c"

int in_interrupt;

extern u8 interrupt_stack[], interrupt_stack_top[];
extern u32 for_interrupts[], for_system_calls[]; // Its two handlers' records (intrman.S)
s32 lib_exception_handler_at(s32 exception, s32 priority, u32* record); // excepman's 5
u32 status_now(void);

void other_exception(u32 cause, u32 at) {
    stop("an exception that's neither an interrupt nor a system call it knows: cause and place", cause, at);
}

// --- The thread manager's two functions: whether to switch as an interrupt ends, and what
// to go on with.

static s32 (*should_switch)(u32* kept, u32 status);
static u32* (*new_context)(u32* kept);

void give_should_switch(s32 (*function)(u32*, u32)) { should_switch = function; }
void take_should_switch(void) { should_switch = 0; }
void give_new_context(u32* (*function)(u32*)) { new_context = function; }
void take_new_context(void) { new_context = 0; }

// Watched: word 36 of what's kept is the interrupts' switch, and it's put back as what's
// kept is gone on with. An interrupt keeps a 1 there, since it came; a thread that asks
// for a switch itself gives what it wants there as its third argument (modules/intrman.S).
enum { KEPT_SWITCH = 36 };

static u32* going_on_with(u32* kept) {
    I_CTRL = kept[KEPT_SWITCH];
    return kept;
}

// An interrupt: the lines' handlers, then the thread manager is asked. Answers what to go
// on with.
u32* answer_interrupt(u32* kept) {
    kept[KEPT_SWITCH] = 1;
    in_interrupt = 1;
    run_interrupts();
    interrupts_back(0); // Watched: the status reads 0 inside the thread manager's functions
    if (should_switch && should_switch(kept, kept[34]) && new_context) {
        kept[0] = 0xFFFFFFFE; // Everything is in it, and all of it is to be put back
        kept = new_context(kept);
    }
    in_interrupt = 0;
    return going_on_with(kept);
}

// A switch asked for by a system call.
u32* answer_switch(u32* kept) {
    return going_on_with(new_context ? new_context(kept) : kept);
}

s32 on_interrupt_stack(const u8* stack) {
    return stack >= interrupt_stack && stack <= interrupt_stack_top;
}

// Interrupts on: the controller's switch, and the processor's.
s32 processor_interrupts_on(void) {
    I_CTRL = 1;
    interrupts_back(status_now() | 0x401);
    return 0;
}

// 0 to stay. A second of these, as the boot list has under two names, finds the library
// there and doesn't stay.
s32 _start(void) {
    if (register_library(exports)) {
        return 1;
    }
    I_MASK = 0; // Watched: no line is let through once the interrupt manager has started
    // Interrupts and system calls are asked of the exception manager, whoever's it is, at
    // the priority Sony's was watched to be at (docs/iop/excepman.md)
    lib_exception_handler_at(0, 2, for_interrupts);
    lib_exception_handler_at(8, 2, for_system_calls);
    return 0;
}
