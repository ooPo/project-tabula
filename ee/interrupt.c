// The kernel's part in interrupts: a program adds handlers for an interrupt or for a DMA
// channel's end, and the kernel calls them when it comes. docs/ee-kernel/interrupts.md is
// what a console's kernel showed, and this does that.
//
// A handler is called in user mode with interrupts off, on a stack of the kernel's that's
// kept for handlers (SHARED_STACK_TOP), and it returns
// to the kernel through a system call of the kernel's own, -5. A handler that returns -1 stops
// the ones after it. The interrupt's bit is cleared before its handlers run, so one that comes
// while its line is disabled waits in the hardware until the line is enabled.

#include "kernel.h"

#define D_STAT (*(volatile u32*)0xB000E010)

enum { HANDLERS = 128, LINES = 16, INTC = 0, DMAC = 1 };

enum { FREE = 0, ON, OFF }; // OFF: turned off by number, it stays where it is and isn't called
struct Handler {
    u32 function, argument;
    u32 gp;     // What $gp was when it was added: a handler runs with that (probes/handlergp.c)
    short next; // The one called after it, or -1. Left as it is when this one is removed,
    u8 state;   // so that a line's handlers can be gone through while one removes itself
};
_Static_assert(sizeof(struct Handler) == 16, "a handler is found by its number times 16");
static struct Handler handlers[HANDLERS];
static s32 last_added; // Numbers are given round from the last one given

// The handlers of each interrupt and of each channel, in the order they're called: the
// first's number, or -1, and each has the next's.
struct Chain {
    s32 count;
    s32 first;
};
static struct Chain chains[2][LINES];

static s64 add_handler(int kind, u64 line, u64 function, u64 next, u64 argument) {
    if ((u32)line >= LINES) {
        return -1;
    }
    struct Chain* chain = &chains[kind][(u32)line];
    for (s32 tried = 1; tried <= HANDLERS; ++tried) {
        const s32 id = (last_added + tried) % HANDLERS;
        struct Handler* handler = &handlers[id];
        if (handler->state != FREE) {
            continue;
        }
        handler->state = ON;
        handler->function = (u32)function;
        handler->argument = (u32)argument;
        handler->gp = (u32)calling->gpr[28].lo;
        last_added = id;

        // 0 puts it first and -1 last; another handler's number puts it before that one.
        s32 before = chain->first, after = -1;
        if ((s32)next != 0) {
            for (; before >= 0 && before != (s32)next; before = handlers[before].next) {
                after = before;
            }
        }
        handler->next = (short)before;
        if (after < 0) {
            chain->first = id;
        } else {
            handlers[after].next = (short)id;
        }
        ++chain->count;
        return id;
    }
    return -1;
}

// Returns how many handlers the line has left.
static s64 remove_handler(int kind, u64 line, u64 id) {
    if ((u32)line >= LINES) {
        return -1;
    }
    struct Chain* chain = &chains[kind][(u32)line];
    for (s32 at = chain->first, after = -1; at >= 0; after = at, at = handlers[at].next) {
        if (at == (s32)id) {
            if (after < 0) {
                chain->first = handlers[at].next;
            } else {
                handlers[after].next = handlers[at].next;
            }
            handlers[at].state = FREE;
            return --chain->count;
        }
    }
    return -1;
}

static s64 add_intc(u64 line, u64 function, u64 next, u64 argument) {
    if ((u32)line == 2) {
        show_stage(2);
    }
    return add_handler(INTC, line, function, next, argument);
}
static s64 add_dmac(u64 line, u64 function, u64 next, u64 argument) {
    return add_handler(DMAC, line, function, next, argument);
}
static s64 remove_intc(u64 line, u64 id) {
    return remove_handler(INTC, line, id);
}
static s64 remove_dmac(u64 line, u64 id) {
    return remove_handler(DMAC, line, id);
}

// EnableIntcHandler, DisableIntcHandler, EnableDmacHandler and DisableDmacHandler: one
// handler turned on or off, by the number it was added as. Sony's 2.00 has one set of numbers
// for both kinds, either pair of calls works on either kind's handler, the interrupt's own
// mask isn't touched, and the number given is what's returned, whatever it was (watched:
// probes/timer.c).
static s64 handler_on(u64 id) {
    if ((u32)id < HANDLERS && handlers[(u32)id].state == OFF) {
        handlers[(u32)id].state = ON;
    }
    return (s32)id;
}
static s64 handler_off(u64 id) {
    if ((u32)id < HANDLERS && handlers[(u32)id].state == ON) {
        handlers[(u32)id].state = OFF;
    }
    return (s32)id;
}

// SetCPUTimer puts a time in the processor's Compare register, and 0 leaves it. Sony's 2.00
// never allows the interrupt that would come of it, so the function SetCPUTimerHandler is
// given is never called, and nothing was seen of the one SetPgifHandler is given: both are
// taken and kept nowhere. What the three return under Sony's is whatever a register held.
// Calls 0x53 and 0x52, PS2SDK's iSetEventFlag and SetEventFlag: under Sony's 2.00 the first
// returns how many handlers there are, of interrupts and DMA channels together, and the
// second how many alarms of the kernel's own are set, which a program whose library has its
// own alarms never has: Tabula has none of that kind (watched: probes/counts.c).
static s64 count_handlers(void) {
    s32 count = 0;
    for (s32 id = 0; id < HANDLERS; ++id) {
        count += handlers[id].state != FREE;
    }
    return count;
}

static s64 set_cpu_timer(u64 time) {
    if ((u32)time != 0) {
        __asm__ volatile("mtc0 %0, $11\nsync.p" : : "r"((u32)time));
    }
    return 0;
}
static s64 takes_a_handler(void) {
    return 0;
}

// SetVInterruptHandler: a function of the program's for one of the processor's eight
// interrupt lines, in place of the kernel's: 2 is every interrupt's and 3 every DMA
// channel's. It's entered as an exception handler of the program's is (exception.S), and
// nothing brings the kernel's back. Interrupts go by the lines' table only from the first
// time one is set, so nothing is added to their way in before.
static s64 set_line_handler(u64 line, u64 function) {
    if ((u32)line < 8) {
        line_handlers[(u32)line] = (u32)function;
        vector_handlers[0] = (u32)interrupt_by_line;
    }
    return 0;
}

// Each returns whether it changed anything. A mask's bit is turned over by writing it.
s64 enable_intc(u64 line) { // Reached from the shortest way for the vertical blank's start
    const u32 bit = 1u << ((u32)line & 15);
    if (I_MASK & bit) {
        return 0;
    }
    I_MASK = bit;
    if (bit == 4 && (I_MASK & 4) && chains[INTC][2].count) {
        show_stage(3);
    }
    return 1;
}
static s64 disable_intc(u64 line) {
    const u32 bit = 1u << ((u32)line & 15);
    if (!(I_MASK & bit)) {
        return 0;
    }
    I_MASK = bit;
    return 1;
}
static s64 enable_dmac(u64 line) {
    const u32 bit = 0x10000u << ((u32)line & 15);
    if (D_STAT & bit) {
        return 0;
    }
    D_STAT = bit;
    return 1;
}
static s64 disable_dmac(u64 line) {
    const u32 bit = 0x10000u << ((u32)line & 15);
    if (!(D_STAT & bit)) {
        return 0;
    }
    D_STAT = bit;
    return 1;
}

// SetVSyncFlag: at the next start of a vertical blank the kernel writes 1 to the first place
// and the GS's CSR to the second, once. Nothing of its own comes back from the call.
static volatile u32* vsync_flag;
static volatile u64* vsync_csr;

static s64 set_vsync_flag(u64 flag, u64 csr) {
    vsync_flag = (volatile u32*)(u32)flag;
    vsync_csr = (volatile u64*)(u32)csr;
    return (s64)calling->gpr[2].lo;
}

static void mark_vsync(void) {
    if (vsync_flag) {
        *vsync_flag = 1;
    }
    if (vsync_csr) {
        *vsync_csr = *(volatile u64*)0xB2001000;
    }
    vsync_flag = 0;
    vsync_csr = 0;
}

// Calls a line's handlers in order, those that are on, each with the $gp it was added with,
// until one answers -1. The next is read before each is called: a handler may remove
// itself, and one added while they run may or may not be called this time.
static inline __attribute__((always_inline)) void run(const struct Chain* chain, u32 line) {
    for (s32 id = chain->first; id >= 0;) {
        const struct Handler* handler = &handlers[id];
        id = handler->next;
        if (handler->state == ON &&
            call_handler(line, handler->argument, 0, handler->function, handler->gp) == -1) {
            break;
        }
    }
}

// The lowest of 16 bits that's set, one of them being.
static u32 lowest(u32 bits) {
    u32 line = 0;
    if (!(bits & 0xFF)) {
        line = 8;
        bits >>= 8;
    }
    if (!(bits & 0xF)) {
        line += 4;
        bits >>= 4;
    }
    if (!(bits & 3)) {
        line += 2;
        bits >>= 2;
    }
    return line + !(bits & 1);
}

// What the kernel does itself at an interrupt, before the program's handlers.
static __attribute__((noinline)) void blank_start(void) {
    mark_vsync();
    if (chains[INTC][2].count) {
        show_stage(4);
    }
}
static __attribute__((noinline)) void after_blank(void) {
    static u32 back;
    show_stage(++back < 60 ? 5 : 6);
}

static __attribute__((noinline)) void channels(void) {
    const u32 state = D_STAT;
    u32 pending = state & (state >> 16) & 0xFFFF;
    if (colours) {
        trace(0xD0000000 | (state & 0x0FFFFFFF)); // The trace: a DMA interrupt, and its state
    }
    for (; pending; pending &= pending - 1) {
        const u32 line = lowest(pending);
        D_STAT = 1u << line;
        run(&chains[DMAC][line], line);
    }
}

static inline __attribute__((always_inline)) void all(u32 cause) {
    if (cause & 0x400) {
        for (u32 pending = I_STAT & I_MASK; pending; pending &= pending - 1) {
            const u32 line = lowest(pending);
            I_STAT = 1u << line;
            if (line == 12) {
                ring_alarms(); // Timer 3 is the kernel's own
            } else if (line == 2 && (vsync_flag || vsync_csr || colours)) {
                blank_start();
            }
            run(&chains[INTC][line], line);
            if (line == 2 && colours && chains[INTC][2].count) {
                after_blank();
            }
        }
    }
    if (cause & 0x800) {
        channels();
    }
}

void interrupts(u32 cause) { // The long way's (syscall.c), which puts Status back as it leaves
    handler_status();
    all(cause);
}

// An interrupt that came to a thread with no watch set, by its own way in (exception.S):
// the handlers are run, and the answer is whether another thread is now the one to run.
u32 interrupt(u32 cause) {
    all(cause);
    reschedule = 0;
    return another_runs();
}

// No handlers, every interrupt and channel disabled and none waiting, the DMA controller on.
void reset_handlers(void) {
    for (s32 id = 0; id < HANDLERS; ++id) {
        handlers[id].state = FREE;
    }
    for (u32 line = 0; line < LINES; ++line) {
        chains[INTC][line].count = chains[DMAC][line].count = 0;
        chains[INTC][line].first = chains[DMAC][line].first = -1;
    }
    vsync_flag = 0;
    vsync_csr = 0;
    I_MASK = I_MASK; // Writing a mask's bits turns them over: off
    I_STAT = I_STAT; // Writing what's waiting clears it
    const u32 state = D_STAT;
    D_STAT = state;
    *(volatile u32*)0xB000E000 = 1;
    reset_alarms();
}

// The handlers for the link's own interrupt causes, calls 10 and 11 (probes/sbus.c, watched
// under Sony's kernel in the emulator): adding answers the cause, and -1 when it has a
// handler already; removing answers the cause whether it had one or not. A handler is kept
// and never called: nothing here raises a cause, and no game of the census adds one. One
// removes cause 0's, sixteen times. A handler stays across ExecPS2, as BIOS 2.00's was
// watched to (probes/exec.c): reset_handlers leaves these.
enum { SBUS_CAUSES = 32 };
static u32 sbus_handlers[SBUS_CAUSES];

static s32 add_sbus(u32 cause, u32 handler) {
    if (cause >= SBUS_CAUSES || sbus_handlers[cause]) {
        return -1;
    }
    sbus_handlers[cause] = handler;
    return (s32)cause;
}

static s32 remove_sbus(u32 cause) {
    if (cause < SBUS_CAUSES) {
        sbus_handlers[cause] = 0;
    }
    return (s32)cause;
}

void set_interrupt_calls(void) {
    for (u32 cause = 0; cause < SBUS_CAUSES; ++cause) {
        sbus_handlers[cause] = 0;
    }
    static const struct Call calls[] = {
        {0x0A, ANSWERS, LONG, CALL(add_sbus), 0},
        {0x0B, ANSWERS, LONG, CALL(remove_sbus), 0},
        {0x0F, ANSWERS, SHORT, CALL(set_line_handler), 0},
        {0x10, ANSWERS, LONG, CALL(add_intc), 0},
        {0x11, ANSWERS, LONG, CALL(remove_intc), 0},
        {0x12, ANSWERS, LONG, CALL(add_dmac), 0},
        {0x13, ANSWERS, LONG, CALL(remove_dmac), 0},
        {0x14, ANSWERS, SHORT, CALL(enable_intc), shortest_enable_intc},
        {0x15, ANSWERS, SHORT, CALL(disable_intc), shortest_disable_intc},
        {0x16, ANSWERS, SHORT, CALL(enable_dmac), shortest_enable_dmac},
        {0x17, ANSWERS, SHORT, CALL(disable_dmac), shortest_disable_dmac},
        {0x1A, ANSWERS, SHORT, CALL(enable_intc), shortest_enable_intc},
        {0x1B, ANSWERS, SHORT, CALL(disable_intc), shortest_disable_intc},
        {0x1C, ANSWERS, SHORT, CALL(enable_dmac), shortest_enable_dmac},
        {0x1D, ANSWERS, SHORT, CALL(disable_dmac), shortest_disable_dmac},
        {0x73, ANSWERS, LONG, CALL(set_vsync_flag), 0},
        {0x53, ANSWERS, SHORT, CALL(count_handlers), 0},
        {0x5C, ANSWERS, SHORT, CALL(handler_on), 0},
        {0x5D, ANSWERS, SHORT, CALL(handler_off), 0},
        {0x5E, ANSWERS, SHORT, CALL(handler_on), 0},
        {0x5F, ANSWERS, SHORT, CALL(handler_off), 0},
        {0x6C, ANSWERS, SHORT, CALL(takes_a_handler), 0},
        {0x6D, ANSWERS, SHORT, CALL(set_cpu_timer), 0},
        {0x72, ANSWERS, SHORT, CALL(takes_a_handler), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
