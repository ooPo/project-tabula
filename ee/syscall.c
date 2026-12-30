// What the kernel does with an exception, which so far is a system call or the end: the
// call's number picks a function from a table, and SetSyscall lets a program put its own there.
//
// docs/ee-kernel/setsyscall.md is what a console showed of this: a function is called as a C
// function, in kernel mode with interrupts off, and what it returns is the caller's $v0. The
// negative form of a number, made by handlers with interrupts already off, reaches the same
// function with Status left as the exception made it.

#include "kernel.h"

SystemCall system_calls[SYSTEM_CALLS];

// The calls that go the short way (exception.S): the same functions, for the numbers whose
// functions don't look at the caller's kept registers, call nothing of a program's, and
// don't mind the exception level staying set. `call_done` says the short way has made the
// call already and only the change of threads is left.
SystemCall fast_calls[SYSTEM_CALLS];
u32 call_done;
struct Context* calling;

static void system_call(struct Context* frame) {
    const s32 number = (s32)frame->gpr[3].lo;
    const u32 index = number < 0 ? 0u - (u32)number : (u32)number;
    if (index >= SYSTEM_CALLS || !system_calls[index]) {
        say("tabula: system call ");
        say_number(number);
        say(" from ");
        say_hex(frame->epc);
        say(" isn't one the kernel has: it was given ");
        say_hex((u32)frame->gpr[4].lo);
        say(" and ");
        say_hex((u32)frame->gpr[5].lo);
        say("\n");
        show_stop(0xFFFFFF);
        stop("a call it hasn't got");
    }
    show_stage(1);
    trace(((u32)number & 0xFF) << 24 | ((u32)frame->gpr[4].lo & 0x00FFFFFF));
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
    if (colours && (index == 0x7A || index == 0x79 || index == 0x77 || index == 0x16 || index == 0x12)) {
        trace((u32)result); // What the link's calls and the DMA handlers' answered
    }
}

struct Context* exception(struct Context* frame) {
    const u32 cause = read_cause();
    const u32 code = (cause >> 2) & 31;
    if (code == 0) {
        interrupts(cause);
        if (nesting > 1) {
            return frame;
        }
        if (restart_wanted == 2) {
            reboot();
        }
        if (restart_wanted) {
            watch_restart();
        }
        schedule();
        reschedule = 0;
        return &threads[current].context;
    }
    if (code != 8) {
        show_stop(code >= 1 && code <= 3 ? 0xFFFF00 : code <= 7 ? 0x00FFFF : 0x0000FF);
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
    if (call_done) { // Made the short way: what's left is who runs
        call_done = 0;
        frame->epc += 4;
        if (reschedule) {
            schedule();
        }
        reschedule = 0;
        return &threads[current].context;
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
        fast_calls[(u32)number] = 0; // A program's function may change any register
    }
    return (s64)calling->gpr[2].lo;
}

// FlushCache: 0 writes back and empties the data cache, 2 empties the instruction cache, by
// PS2SDK's names for them, and 2 is what a console's kernel returned for both. Each is done
// with the processor's own operations by index, on both ways of every line (cache.S), run
// from addresses that go around the cache. 1 stopped the console, and nothing is done
// for it here (docs/ee-kernel/start.md).
static s64 flush_cache(u64 mode) {
    if ((u32)mode == 0) {
        AROUND_THE_CACHE(renew_data_cache)();
    } else if ((u32)mode == 2) {
        AROUND_THE_CACHE(renew_instruction_cache)();
    }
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

// The second pair of calls for the settings, 0x6E and 0x6F: bytes the kernel keeps, set and
// got by a size and a place among them. A program's library asks for them once the first
// word says the settings are a later console's. Watched under Sony's 1.10 and 1.60 by a
// disc's program (tests/boot): they were zeros, 128 were got at once, and eight set were
// got back; each call returned 0. How many Sony's keeps wasn't found: 128 are kept here,
// and what's asked beyond them isn't copied.
static u8 more_settings[128];
static s64 copy_more_settings(u64 memory, u64 size, u64 place, int set) {
    for (u32 i = 0; i < (u32)size && (u32)place + i < sizeof more_settings; ++i) {
        u8* kept = &more_settings[(u32)place + i];
        u8* theirs = (u8*)(u32)memory + i;
        if (set) {
            *kept = *theirs;
        } else {
            *theirs = *kept;
        }
    }
    return 0;
}
// On a console, what the kernel before this one had of both (handover.h): a program there
// is to find the console's language and screen, not zeros.
void keep_settings(u32 word, const u8* more) {
    settings = word;
    for (u32 i = 0; i < 4; ++i) {
        more_settings[i] = more[i];
    }
}
static s64 set_more_settings(u64 from, u64 size, u64 place) {
    return copy_more_settings(from, size, place, 1);
}
static s64 get_more_settings(u64 to, u64 size, u64 place) {
    return copy_more_settings(to, size, place, 0);
}

// The GS's interrupt mask can't be read back from the GS, so the kernel keeps what it wrote.
u32 gs_mask = 0xFF00; // Read by the shortest way too (shortest.S)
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

// Fills the table, and nothing else: what the kernel resets as it starts is main.c's.
void set_system_calls(void) {
    system_calls[0x0D] = CALL(set_refill_handler);
    system_calls[0x0E] = CALL(set_common_handler);
    system_calls[0x4A] = CALL(set_settings);
    system_calls[0x4B] = CALL(get_settings);
    system_calls[0x6E] = CALL(set_more_settings);
    system_calls[0x6F] = CALL(get_more_settings);
    system_calls[0x64] = CALL(flush_cache);
    system_calls[0x70] = CALL(gs_get_mask);
    system_calls[0x71] = CALL(gs_put_mask);
    system_calls[0x74] = CALL(set_syscall);
    system_calls[0x7F] = CALL(memory_size);
    set_interrupt_calls();
    set_alarm_calls();
    set_display_calls();
    set_sif_calls();
    set_reboot_calls();
    set_thread_calls();
    set_sema_calls();
    set_deci2_calls();

    // The short way's list: threads' calls but for the ones that end a thread or start a
    // program, the semaphores', the link's, and a few that only answer.
    static const u16 fast[] = {
        0x14, 0x15, 0x16, 0x17, 0x1A, 0x1B, 0x1C, 0x1D, 0x20, 0x21, 0x22, 0x29,
        0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x37, 0x39, 0x40, 0x41, 0x42, 0x43,
        0x44, 0x45, 0x46, 0x47, 0x48, 0x64, 0x6B, 0x70, 0x71, 0x76, 0x77, 0x78, 0x79,
        0x7A, 0x7F,
    };
    for (u32 i = 0; i < sizeof fast / sizeof fast[0]; ++i) {
        fast_calls[fast[i]] = system_calls[fast[i]];
    }

    // The shortest way's (shortest.S): the calls that only answer or turn a mask's bit, the
    // semaphores' two that handlers make, the two that tell of a thread or a semaphore, and
    // the wake-up a handler gives a thread with its cancelling,
    // each by a routine that touches nothing. The list has a routine with its address's top
    // bit clear, to tell it from a function. The functions above stay for a call made in a
    // branch's delay slot, which goes the long way, and each routine answers as its
    // function does.
    static const struct {
        u16 number;
        void (*routine)(void);
    } shortest[] = {
        {0x14, shortest_enable_intc}, {0x1A, shortest_enable_intc},
        {0x15, shortest_disable_intc}, {0x1B, shortest_disable_intc},
        {0x16, shortest_enable_dmac}, {0x1C, shortest_enable_dmac},
        {0x17, shortest_disable_dmac}, {0x1D, shortest_disable_dmac},
        {0x2F, shortest_thread_id}, {0x70, shortest_gs_get_mask},
        {0x71, shortest_gs_put_mask}, {0x76, shortest_dma_stat},
        {0x7F, shortest_memory_size}, {0x43, shortest_signal_sema}, {0x46, shortest_poll_sema},
        {0x30, shortest_refer_thread}, {0x31, shortest_refer_thread},
        {0x47, shortest_refer_sema}, {0x48, shortest_refer_sema},
        {0x34, shortest_wakeup}, {0x35, shortest_cancel_wakeup},
        {0x36, shortest_cancel_wakeup},
    };
#ifndef NO_ROUTINES // Left out, every one of these calls reaches its function: `make test` runs both
    for (u32 i = 0; i < sizeof shortest / sizeof shortest[0]; ++i) {
        fast_calls[shortest[i].number] = (SystemCall)((u32)shortest[i].routine & 0x7FFFFFFF);
    }
#else
    (void)shortest;
#endif
}
