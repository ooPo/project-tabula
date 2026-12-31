// What the EE's kernel's files share. The kernel is C and a little assembly, with nothing of
// PS2SDK's and nothing of Sony's: what it does is what the probes' records say Sony's does
// (docs/ee-kernel).

#pragma once

// Where things lie in a Context, for the assembly that keeps and gives back the registers.
#define CONTEXT_HI 512
#define CONTEXT_LO 520
#define CONTEXT_HI1 528
#define CONTEXT_LO1 536
#define CONTEXT_SA 544
#define CONTEXT_EPC 548
#define CONTEXT_STATUS 552
#define CONTEXT_FCR31 556
#define CONTEXT_ACC 560
#define CONTEXT_FPR 576
#define CONTEXT_SIZE 704

// Status's bits
#define STATUS_IE 0x00000001
#define STATUS_EXL 0x00000002
#define STATUS_USER 0x00000010
// A thread's: the three coprocessors, EDI and EIE, the interrupts' two lines and the timer's,
// user mode, and EXL as it is until the `eret` that starts the thread
#define STATUS_THREAD 0x70030C13
#define STATUS_EIE 0x00010000u
// What user mode reaches of the kernel's, in the half megabyte under 1 MB that programs have
// and don't load into: two pieces of code a program's code returns to, and the stack its
// interrupt handlers run on. 0x82000 is left alone: programs' libraries put code there.
#define SHARED_HANDLER_DONE 0x00084000
#define SHARED_THREAD_RETURN 0x00084010
#define SHARED_STACK_TOP 0x00090000
// The kernel's own: the same with interrupts off, in kernel mode
#define STATUS_KERNEL 0x70030C00
// A handler's: user mode with interrupts off, and EXL until the `eret` that starts it
#define STATUS_HANDLER 0x70030C12

#ifndef __ASSEMBLER__

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
#include "handover.h"
typedef unsigned long long u64;
typedef long long s64;

// The registers more than one file uses. One that a single file uses is defined there
#define REGISTER(address) (*(volatile u32*)(address))
#define I_STAT REGISTER(0xB000F000) // The interrupts' lines: what's waiting
#define I_MASK REGISTER(0xB000F010) // And what's let through
#define MSCOM REGISTER(0xB000F200)  // The link to the IOP: a word each way, and flags each way
#define SMCOM REGISTER(0xB000F210)
#define MSFLG REGISTER(0xB000F220)
#define SMFLG REGISTER(0xB000F230)
#define GS_BGCOLOR (*(volatile u64*)0xB20000E0) // The colour around the picture

struct Register {
    u64 lo, hi;
} __attribute__((aligned(16)));

// Everything of a thread's that the processor holds.
struct Context {
    struct Register gpr[32];
    u64 hi, lo, hi1, lo1;
    u32 sa, epc, status, fcr31;
    u32 acc, unused[3];
    u32 fpr[32];
} __attribute__((aligned(16)));

// --- console.c: the EE's serial port
void say(const char* text);
void say_hex(u32 value);
void say_number(s32 value);
void stop(const char* why) __attribute__((noreturn));
extern u32 colours; // A console's screen says how far things got (console.c)
void show_stage(u32 reached);
void show_stop(u32 colour);
void trace(u32 word);
void trace_idle(void);

// --- exception.S
extern u32 nesting;            // How many exceptions deep: 1 is a thread's own
extern const u32 vector_stub[]; // What goes at each of the processor's vectors
extern u32 vector_handlers[32]; // Where each cause's exceptions go
extern u32 line_handlers[8];    // A program's own for a line of the processor's interrupts, or 0
void interrupt_entry(void);     // An interrupt's own way in
void interrupt_by_line(void);   // Where interrupts go once a program has set one of those
void exception_entry(void);     // The kernel's own handler for all of them
void idle(void);               // What runs when no thread can
void start_first_thread(struct Context* context) __attribute__((noreturn));

static inline u32 read_status(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $12" : "=r"(value));
    return value;
}
static inline void write_status(u32 value) {
    __asm__ volatile("mtc0 %0, $12\nsync.p" : : "r"(value));
}
static inline u32 read_cause(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $13" : "=r"(value));
    return value;
}
static inline u32 read_bad_address(void) {
    u32 value;
    __asm__ volatile("mfc0 %0, $8" : "=r"(value));
    return value;
}

// --- syscall.c
// A system call's function: the caller's argument registers as they were, and what it returns
// is the caller's $v0. A program's own function, given with SetSyscall, is called the same way.
typedef s64 (*SystemCall)(u64, u64, u64, u64, u64, u64, u64, u64);
#define SYSTEM_CALLS 512
// A function of fewer arguments is called as one of all eight: it ignores the rest.
#define CALL(function) ((SystemCall)(void (*)(void))(function))
extern SystemCall fast_calls[]; // The calls that go the short way

// A call's row, beside its function (docs/ee-kernel/way-in.md). The kind is what the call
// can cause, read off what its function does:
//   ANSWERS  it can't make another thread the one to run: it reads the kernel's state, or
//            changes what no thread is waiting on;
//   CHANGES  it can: it wakes, starts, signals, waits or sleeps;
//   LEAVES   it doesn't come back to where it was called, or calls a program's own code.
// The way is the way in (exception.S). A call that leaves takes the long way, where
// everything of the caller's is kept. The others may take the short way, and take the long
// one where the row says LONG: its function reads the caller's registers, which only the
// long way keeps where a function finds them, or nobody has yet looked whether it can go
// the short way. A routine is the shortest way's, for a call on the short way that has one.
enum Kind { ANSWERS, CHANGES, LEAVES };
enum Way { SHORT, LONG };
struct Call {
    u16 number;
    u8 kind, way;
    SystemCall function;
    void (*routine)(void);
};
void add_calls(const struct Call* rows, u32 count);
// The shortest way's routines (shortest.S), which aren't functions and are never called
void shortest_thread_id(void), shortest_memory_size(void), shortest_gs_get_mask(void);
void shortest_gs_put_mask(void), shortest_dma_stat(void), shortest_enable_intc(void);
void shortest_disable_intc(void), shortest_enable_dmac(void), shortest_disable_dmac(void);
void shortest_signal_sema(void), shortest_poll_sema(void);
void shortest_handler_done(void);
u32 interrupt(u32 cause);
void shortest_refer_thread(void), shortest_refer_sema(void);
void shortest_wakeup(void), shortest_cancel_wakeup(void);
extern int reschedule; // Set by a call after which another thread may be the one to run
extern SystemCall system_calls[SYSTEM_CALLS];
extern struct Context* calling; // The registers of whoever made the call now being answered
struct Context* exception(struct Context* frame);
void set_system_calls(void);

// --- interrupt.c
void interrupts(u32 cause);
void set_interrupt_calls(void);
// Calls a program's handler in user mode, and returns what it returned (exception.S).
void handler_status(void); // Status as a handler runs with it, set once before a line's handlers
s32 call_handler(u32 a0, u32 a1, u32 a2, u32 function, u32 gp); // A $gp of 0 is none given
void finish_handler(s32 result, const struct Context* handler) __attribute__((noreturn));
extern u32 handler_stack; // Not 0 while a handler runs

// --- thread.c
enum { THREADS = 256, PRIORITIES = 128 };
enum {
    RUNNING = 0x01, READY = 0x02, WAITING = 0x04, SUSPENDED = 0x08, DORMANT = 0x10,
};
enum { WAIT_NONE = 0, WAIT_SLEEP = 1, WAIT_SEMA = 2 };

struct Thread {
    struct Context context;
    s32 status; // 0 when there's no such thread
    u32 function, stack, stack_size, gp;
    s32 initial_priority, priority;
    u32 wait_type, wait_id, wakeups;
    u32 unused;
    u32 behind;  // The thread behind it in the line it waits in, or 0 for none
};
extern struct Thread threads[THREADS];
extern u8 live[THREADS]; // The threads there are
extern s32 live_count;
extern s32 current;

void set_threads(u32 entry, u32 gp, const char* name);
void schedule(void);
u32 another_runs(void);
void make_ready(struct Thread* thread);
void leave_line(const struct Thread* thread); // For a thread that stops being able to run
void set_thread_calls(void);

// --- display.c
void set_display_calls(void);
void keep_video_output(u32 kept);
void keep_settings(u32 word, const u8* more);

// --- alarm.c
void ring_alarms(void);
void reset_alarms(void);
void set_alarm_calls(void);

// --- hardware.c
void set_hardware(void);
s64 reset_ee(u64 what); // ResetEE, call 1
void set_tlb(void);     // The TLB as the kernel starts with it (main.c)
void set_masks(void);

// --- watch.c: on a console, the IOP's flags watched for a request to start over
extern u32 watch_bits;
extern int restart_wanted;
void set_watch(u32 bits, u32 reboot_bit, u32 after, u32 entry, u32 gp, const char* name);
void watch_look(void);
void watch_restart(void);
void restart_program(u32 entry, u32 gp, const char* name); // thread.c

// --- reboot.c
enum { REBOOT_CALL = 0x1FF }; // Tabula's own call, the table's last: no console's kernel has it
void reboot(void) __attribute__((noreturn));
void set_reboot_calls(void);

// --- sif.c
void reset_sif(void);
void restart_iop(void);
void keep_numbers(const u32* kept);
void set_sif_calls(void);

// --- What ExecPS2 puts back as it was at the start
void reset_semas(void);
void reset_handlers(void);

// --- sema.c
void set_sema_calls(void);
void set_deci2_calls(void); // deci2.c: the development link's call
void end_deci2(void);
void leave_sema(struct Thread* thread); // A waiting thread is taken out of its line

#define MEMORY_SIZE 0x02000000u
#define USER_MEMORY 0x00080000u // Where what programs may use begins

// --- cache.S: each is to be called through AROUND_THE_CACHE
void renew_data_cache(void);
void renew_instruction_cache(void);
#define AROUND_THE_CACHE(function) ((void (*)(void))(((u32)(function) & 0x1FFFFFFF) | 0xA0000000))
void renew_caches(void); // main.c: both, after the kernel has written instructions to memory

// --- main.c
u32 load_from_rom(const char* name);
void set_shared(void);

#endif
