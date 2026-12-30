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

// GetCop0 and its form for a handler: one of the processor's own registers. Sony's 2.00,
// watched (probes/small.c), gives the register as it is but for Status, which is the
// caller's as the kernel has it while it answers: with user mode and interrupts taken out
// for a thread's call, and with the exception's bit in for a handler's form. Of a register
// the processor hasn't got, and of a number past 31, Sony's says nothing that can be relied
// on, and past 31 it can stop: here those read as the processor gives them, and -1.
static s64 get_cop0(u64 number) {
    u32 value = 0;
    switch ((u32)number) {
#define READS(n) \
    case n: \
        __asm__ volatile("mfc0 %0, $" #n : "=r"(value)); \
        break;
        READS(0) READS(1) READS(2) READS(3) READS(4) READS(5) READS(6)
        READS(7) READS(8) READS(9) READS(10) READS(11) READS(13)
        READS(15) READS(16) READS(17) READS(18) READS(19) READS(20)
        READS(21) READS(22) READS(23) READS(24) READS(25) READS(26)
        READS(27) READS(28) READS(29) READS(30) READS(31)
#undef READS
    case 12:
        value = (s32)calling->gpr[3].lo < 0 ? calling->status | 0x02 : calling->status & ~0x13u;
        break;
    case 14:
        value = calling->epc;
        break;
    default:
        return -1;
    }
    return (s32)value;
}

// The calls that change the processor's Config register, as Sony's 2.00 was watched to in
// the emulator (probes/config.c). CpuConfig turns one of three bits on with 0, 1 and 2 and
// off with 3, 4 and 5: bit 18, 13 and 12. It returns the register as it leaves it. With 6 or
// more Sony's stops; here it changes nothing. EnableCache and DisableCache turn bit 16 on
// and off for 1 and bit 17 for 2, and say nothing: $v0 comes back as the caller had it. Call
// 0x65, which has no name, answers 0x1000 whatever it's given and changes nothing seen.
static u32 read_config(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $16" : "=r"(value));
    return value;
}
static void write_config(u32 value) {
    __asm__ volatile("mtc0 %0, $16\nsync.p" : : "r"(value));
}
static s64 cpu_config(u64 what) {
    static const u32 bit[3] = {1u << 18, 1u << 13, 1u << 12};
    u32 config = read_config();
    if ((u32)what < 3) {
        config |= bit[(u32)what];
    } else if ((u32)what < 6) {
        config &= ~bit[(u32)what - 3];
    }
    write_config(config);
    return (s32)config;
}
static s64 enable_cache(u64 which) {
    write_config(read_config() | (((u32)which & 3) << 16));
    return (s64)calling->gpr[2].lo;
}
static s64 disable_cache(u64 which) {
    write_config(read_config() & ~(((u32)which & 3) << 16));
    return (s64)calling->gpr[2].lo;
}
static s64 call_65(void) {
    return 0x1000;
}

// Four with little to them, as Sony's 2.00 was watched to answer in the emulator
// (probes/misc.c). The kernel's own print, 0x75, prints nothing on a console as sold and
// says nothing. Calls 0x09 and 0x3B have no names: the first answers -1 and the second 0,
// whatever they're given, and neither wrote anything. Interrupt2Iop sets one of the link's
// sixteen flags for the IOP and writes the link's control register, and returns the flag's
// number, or -1 for a number that's none.
static s64 kernel_print(void) {
    return (s64)calling->gpr[2].lo;
}
static s64 call_09(void) {
    return -1;
}
static s64 call_3b(void) {
    return 0;
}
static s64 interrupt_iop(u64 flag) {
    if ((u32)flag >= 16) {
        return -1;
    }
    MSFLG = 1u << (u32)flag;
    REGISTER(0xB000F240) = 0x40100;
    return (s32)flag;
}

// _InitTLB, call 0x82: the TLB is made what it was at the start, the wired count with it,
// and the answer is 39, the entries Sony's 2.00 fills, whatever it's given (probes/reset.c).
static s64 init_tlb(void) {
    set_tlb();
    return 39;
}

// MachineType answers 0, and PSMode answers nothing: $v0 comes back as the caller had it.
// Neither was seen to change anything (watched: probes/small.c, probes/calls.c).
static s64 machine_type(void) {
    return 0;
}
static s64 ps_mode(void) {
    return (s64)calling->gpr[2].lo;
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

// A family's calls are put in the tables from its rows (kernel.h has what a row says). The
// way in follows from the row: the long way's table has every call, the short way's those
// whose row says so, and where a row has a routine the shortest way's entry takes its place,
// with the address's top bit clear to tell it from a function (exception.S).
void add_calls(const struct Call* rows, u32 count) {
    for (u32 i = 0; i < count; ++i) {
        const struct Call* row = &rows[i];
        if (row->way == LONG ? row->routine != 0 : row->kind == LEAVES) {
            stop("a call's row puts it on a way its kind can't take");
        }
        system_calls[row->number] = row->function;
        if (row->way == SHORT) {
            fast_calls[row->number] = row->function;
#ifndef NO_ROUTINES // Left out, every one of these calls reaches its function: `make test` runs both
            if (row->routine) {
                fast_calls[row->number] = (SystemCall)((u32)row->routine & 0x7FFFFFFF);
            }
#endif
        }
    }
}

// Fills the table, and nothing else: what the kernel resets as it starts is main.c's.
void set_system_calls(void) {
    static const struct Call calls[] = {
        {0x01, ANSWERS, SHORT, CALL(reset_ee), 0},
        {0x09, ANSWERS, SHORT, CALL(call_09), 0},
        {0x0C, ANSWERS, SHORT, CALL(interrupt_iop), 0},
        {0x0D, ANSWERS, LONG, CALL(set_refill_handler), 0},
        {0x3B, ANSWERS, SHORT, CALL(call_3b), 0},
        {0x75, ANSWERS, LONG, CALL(kernel_print), 0},
        {0x0E, ANSWERS, LONG, CALL(set_common_handler), 0},
        {0x4A, ANSWERS, LONG, CALL(set_settings), 0},
        {0x4B, ANSWERS, LONG, CALL(get_settings), 0},
        {0x61, ANSWERS, LONG, CALL(enable_cache), 0},
        {0x62, ANSWERS, LONG, CALL(disable_cache), 0},
        {0x63, ANSWERS, LONG, CALL(get_cop0), 0},
        {0x64, ANSWERS, SHORT, CALL(flush_cache), 0},
        {0x65, ANSWERS, SHORT, CALL(call_65), 0},
        {0x66, ANSWERS, SHORT, CALL(cpu_config), 0},
        {0x67, ANSWERS, LONG, CALL(get_cop0), 0},
        {0x69, ANSWERS, SHORT, CALL(call_65), 0},
        {0x6A, ANSWERS, SHORT, CALL(cpu_config), 0},
        {0x68, ANSWERS, SHORT, CALL(flush_cache), 0},
        {0x7D, ANSWERS, LONG, CALL(ps_mode), 0},
        {0x7E, ANSWERS, SHORT, CALL(machine_type), 0},
        {0x82, ANSWERS, SHORT, CALL(init_tlb), 0},
        {0x6E, ANSWERS, LONG, CALL(set_more_settings), 0},
        {0x6F, ANSWERS, LONG, CALL(get_more_settings), 0},
        {0x70, ANSWERS, SHORT, CALL(gs_get_mask), shortest_gs_get_mask},
        {0x71, ANSWERS, SHORT, CALL(gs_put_mask), shortest_gs_put_mask},
        {0x74, ANSWERS, LONG, CALL(set_syscall), 0},
        {0x7F, ANSWERS, SHORT, CALL(memory_size), shortest_memory_size},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
    set_interrupt_calls();
    set_alarm_calls();
    set_display_calls();
    set_sif_calls();
    set_reboot_calls();
    set_thread_calls();
    set_sema_calls();
    set_deci2_calls();
}
