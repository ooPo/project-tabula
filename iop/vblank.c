// The vertical blank's library (vblank): functions called at the start of the time between
// two pictures or at its end, and waits for either, as Sony's were watched to behave
// (docs/iop/vblank.md). The start has interrupt line 0 and the end line 11.

#ifdef TABULA_PIECE // Built as a module of its own (modules/vblank.c)
#include "modules/piece.h"
#else
#include "core.h"
#endif

enum {
    HANDLERS = 8, START_LINE = 0, END_LINE = 11,
    AT_START = 1, AT_END = 2, // Bits of the flag the waits wait on
    HAS_IT = -104, HASNT_IT = -105, NO_ROOM = -400,
};

static struct Handler {
    s32 (*function)(void*);
    void* given;
    s32 priority;
} handlers[2][HANDLERS]; // The start's and the end's, each in the order they're called
static u32 counts[2];
static s32 flag;
static volatile int in_blank;

// A handler that answers 0 is taken off; the ones after it are still called.
static s32 blank(void* given) {
    const u32 which = (u32)given;
    in_blank = which == 0;
    for (u32 i = 0; i < counts[which];) {
        struct Handler* handler = &handlers[which][i];
        if (handler->function(handler->given)) {
            ++i;
            continue;
        }
        for (u32 j = i + 1; j < counts[which]; ++j) {
            handlers[which][j - 1] = handlers[which][j];
        }
        --counts[which];
    }
    lib_set_flag(flag, which ? AT_END : AT_START);
    return 1;
}

// At the start for 0 and at the end for anything else. A lower priority is called first.
s32 lib_vblank_handler(s32 at_end, s32 priority, s32 (*function)(void*), void* given) {
    const u32 which = at_end != 0;
    const u32 status = interrupts_off();
    s32 result = 0;
    u32 place = counts[which];
    for (u32 i = 0; i < counts[which]; ++i) {
        if (handlers[which][i].function == function) {
            result = HAS_IT;
        }
        if (place == counts[which] && handlers[which][i].priority > priority) {
            place = i;
        }
    }
    if (!result && counts[which] == HANDLERS) {
        result = NO_ROOM;
    }
    if (!result) {
        for (u32 i = counts[which]++; i > place; --i) {
            handlers[which][i] = handlers[which][i - 1];
        }
        handlers[which][place] = (struct Handler){function, given, priority};
    }
    interrupts_back(status);
    return result;
}

s32 lib_vblank_release(s32 at_end, s32 (*function)(void*)) {
    const u32 which = at_end != 0;
    const u32 status = interrupts_off();
    s32 result = HASNT_IT;
    for (u32 i = 0; i < counts[which]; ++i) {
        if (handlers[which][i].function == function) {
            for (u32 j = i + 1; j < counts[which]; ++j) {
                handlers[which][j - 1] = handlers[which][j];
            }
            --counts[which];
            result = 0;
            break;
        }
    }
    interrupts_back(status);
    return result;
}

static void wait_for(u32 bit) {
    lib_clear_flag(flag, ~bit);
    lib_wait_flag(flag, bit, 1, 0);
}

void lib_vblank_wait_start(void) { wait_for(AT_START); }
void lib_vblank_wait_end(void) { wait_for(AT_END); }

void lib_vblank_wait_in(void) { // Until it's the blank: at once when it is
    if (!in_blank) {
        wait_for(AT_START);
    }
}

void lib_vblank_wait_out(void) {
    if (in_blank) {
        wait_for(AT_END);
    }
}

void set_vblank(void) {
    const u32 asked[3] = {2, 0, 0}; // A flag many may wait on
    flag = lib_create_flag(asked);
    lib_register_handler(START_LINE, 1, blank, (void*)0);
    lib_register_handler(END_LINE, 1, blank, (void*)1);
    lib_enable_line(START_LINE);
    lib_enable_line(END_LINE);
}
