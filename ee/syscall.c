// What the kernel does with an exception, which so far is a system call or the end: the
// call's number picks a function from a table, and SetSyscall lets a program put its own there.
//
// docs/ee-kernel/setsyscall.md is what a console showed of this: a function is called as a C
// function, in kernel mode with interrupts off, and what it returns is the caller's $v0. The
// negative form of a number, made by handlers with interrupts already off, reaches the same
// function with Status left as the exception made it.

#include "kernel.h"

SystemCall system_calls[SYSTEM_CALLS];
struct Context* calling;

static void system_call(struct Context* frame) {
    const s32 number = (s32)frame->gpr[3].lo;
    const u32 index = number < 0 ? 0u - (u32)number : (u32)number;
    if (index >= SYSTEM_CALLS || !system_calls[index]) {
        say("tabula: system call ");
        say_number(number);
        say(" from ");
        say_hex(frame->epc);
        say(" isn't one the kernel has\n");
        stop("a call it hasn't got");
    }
    frame->epc += 4;

    struct Context* const outer = calling;
    calling = frame;
    if (number >= 0) {
        write_status(read_status() & ~(u32)(STATUS_USER | STATUS_EXL | STATUS_IE));
    }
    const struct Register* r = frame->gpr;
    const s64 result =
        system_calls[index](r[4].lo, r[5].lo, r[6].lo, r[7].lo, r[8].lo, r[9].lo, r[10].lo, r[11].lo);
    frame->gpr[2].lo = (u64)result;
    calling = outer;
}

struct Context* exception(struct Context* frame) {
    const u32 cause = read_cause();
    const u32 code = (cause >> 2) & 31;
    if (code == 0) {
        interrupts(cause);
        if (nesting > 1) {
            return frame;
        }
        schedule();
        reschedule = 0;
        return &threads[current].context;
    }
    if (code != 8) {
        say("tabula: exception ");
        say_number((s32)code);
        say(" at ");
        say_hex(frame->epc);
        say(", for address ");
        say_hex(read_bad_address());
        say(", in thread ");
        say_number(current);
        say(nesting > 1 ? ", in the kernel\n" : "\n");
        stop("an exception it has no answer to");
    }
    if ((s32)frame->gpr[3].lo == -5 && handler_stack != 0) { // A handler's way back
        finish_handler((s32)frame->gpr[2].lo);
    }
    const int switches = (s32)frame->gpr[3].lo >= 0;
    system_call(frame);
    if (nesting > 1) {
        return frame;
    }
    // Another thread takes over only after a call that could have made one the thread to run,
    // and not after the forms made with interrupts off: what those made ready waits for the
    // next call that does.
    if (switches && reschedule) {
        schedule();
    }
    reschedule = 0;
    return &threads[current].context;
}

// --- The calls that are nobody else's

// SetSyscall: nothing of its own comes back, so $v0 is left as the caller had it.
static s64 set_syscall(u64 number, u64 function) {
    if ((u32)number < SYSTEM_CALLS) {
        system_calls[(u32)number] = (SystemCall)(u32)function;
    }
    return (s64)calling->gpr[2].lo;
}

// The caches are taken to be fit to use (docs/design.md), and 2 is what a console's kernel
// returned.
static s64 flush_cache(void) {
    return 2;
}

static u32 settings;
static s64 get_settings(u64 to) {
    *(u32*)(u32)to = settings;
    return 0;
}
static s64 set_settings(u64 from) {
    settings = *(const u32*)(u32)from;
    return 0;
}

// The GS's interrupt mask can't be read back from the GS, so the kernel keeps what it wrote.
static u32 gs_mask = 0xFF00;
static s64 gs_get_mask(void) {
    return gs_mask;
}
static s64 gs_put_mask(u64 mask) {
    const u32 before = gs_mask;
    gs_mask = (u32)mask;
    *(volatile u64*)0xB2001010 = gs_mask;
    return before;
}

static s64 memory_size(void) {
    return MEMORY_SIZE;
}

// SetVTLBRefillHandler and SetVCommonHandler: a program's own handler for a cause, for the
// TLB's three by the first call and for 4 to 13 but system calls by the second. Each returns
// the handler given, and 0 for a cause that isn't its to set, as Sony's kernels were watched
// to. The table is one: Tabula's vectors all come by the same way in.
static s64 set_refill_handler(u64 cause, u64 function) {
    if ((u32)cause < 1 || (u32)cause > 3) {
        return 0;
    }
    vector_handlers[(u32)cause] = (u32)function;
    return (s64)(u32)function;
}
static s64 set_common_handler(u64 cause, u64 function) {
    if ((u32)cause < 4 || (u32)cause > 13 || (u32)cause == 8) {
        return 0;
    }
    vector_handlers[(u32)cause] = (u32)function;
    return (s64)(u32)function;
}

void set_system_calls(void) {
    system_calls[0x0D] = CALL(set_refill_handler);
    system_calls[0x0E] = CALL(set_common_handler);
    system_calls[0x4A] = CALL(set_settings);
    system_calls[0x4B] = CALL(get_settings);
    system_calls[0x64] = CALL(flush_cache);
    system_calls[0x70] = CALL(gs_get_mask);
    system_calls[0x71] = CALL(gs_put_mask);
    system_calls[0x74] = CALL(set_syscall);
    system_calls[0x7F] = CALL(memory_size);
    set_interrupt_calls();
    set_alarm_calls();
    set_display_calls();
    set_sif_calls();
    reset_sif();
    set_hardware();
    set_thread_calls();
    set_sema_calls();
}
