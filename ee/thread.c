// The kernel's threads. docs/ee-kernel/threads.md is what a console's kernel showed, and each
// call here does that. Where the console wasn't asked, the comment says what was chosen.
//
// One thread runs: the one of the best priority, a smaller number, that can, and among those
// of one priority the one whose turn came first: the first in the line of those that can. A thread's registers are kept in it whenever
// the kernel is entered, so changing which thread runs is changing `current`.

#include "kernel.h"

struct Thread threads[THREADS];
struct Context* current_context;
s32 current;
int reschedule;

// The numbers free for a new thread, in a line: a thread's number joins the end when the
// thread goes, and a new thread takes the one at the front.
static u8 free_ids[THREADS];
static u32 free_first, free_count;
static u32 heap_end;
static u32 root; // Where a thread's function returns to: what the program gave InitMainThread

// The threads there are, in no order: what a look through the threads goes by, so that it
// takes as long as there are threads and not as long as the table is.
u8 live[THREADS];
s32 live_count;

static void free_id(s32 id) {
    free_ids[(free_first + free_count++) % THREADS] = (u8)id;
    for (s32 i = 0; i < live_count; ++i) {
        if (live[i] == id) {
            live[i] = live[--live_count];
            break;
        }
    }
}

static struct Thread* thread_of(u64 id, int zero_is_self) {
    const s32 number = (s32)id;
    if (number == 0 && zero_is_self) {
        return &threads[current];
    }
    if (number < 0 || number >= THREADS) {
        return 0;
    }
    return &threads[number];
}

static s32 id_of(const struct Thread* thread) {
    return (s32)(thread - threads);
}

// The threads that can run, in the order they would: by priority, and among those of one
// priority by whose turn came first. The first is the one that runs or is about to. A thread
// is in the line while its status is RUNNING or READY and at no other time, and the kernel's
// own thread, which can always run and comes after every other, is always its last. So who
// runs next is read, not looked for, and a thread's turn is its place.
static u8 line[THREADS];
static s32 line_count;

// Puts a thread in the line behind every thread of its priority.
static void join_line(const struct Thread* thread) {
    s32 at = line_count++;
    for (; at > 0 && threads[line[at - 1]].priority > thread->priority; --at) {
        line[at] = line[at - 1];
    }
    line[at] = (u8)id_of(thread);
}

// Takes a thread out of the line, if it's there.
void leave_line(const struct Thread* thread) {
    const s32 id = id_of(thread);
    s32 at = 0;
    while (at < line_count && line[at] != id) {
        ++at;
    }
    if (at < line_count) {
        for (--line_count; at < line_count; ++at) {
            line[at] = line[at + 1];
        }
    }
}

void make_ready(struct Thread* thread) {
    reschedule = 1;
    thread->status = READY;
    join_line(thread);
}

void schedule(void) {
    const s32 best = line[0];
    if (threads[current].status == RUNNING) {
        threads[current].status = READY; // With its place kept: it goes on before its equals
    }
    threads[best].status = RUNNING;
    current = best;
    current_context = &threads[best].context;
}

// Whether a call has made another thread the one to run. The short way asks before it takes
// the long way to change threads (exception.S): a thread made ready or put aside that
// doesn't come before the caller changes nothing, and the caller goes on.
u32 another_runs(void) {
    return line[0] != current;
}

// Puts a thread at its function's start, as StartThread finds it.
static void set_context(struct Thread* thread, u32 argument) {
    struct Context* context = &thread->context;
    _Static_assert(sizeof *context % 64 == 0, "a thread's registers are emptied 64 bytes at a time");
    for (u64* at = (u64*)context; at < (u64*)(context + 1); at += 8) {
        at[0] = at[1] = at[2] = at[3] = at[4] = at[5] = at[6] = at[7] = 0;
    }
    context->epc = thread->function;
    context->status = STATUS_THREAD;
    context->gpr[4].lo = argument;
    context->gpr[28].lo = thread->gp;
    context->gpr[29].lo = thread->stack + thread->stack_size - 32;
    context->gpr[31].lo = root;
}

// --- The calls

struct ThreadParameters {
    s32 status;
    u32 function, stack;
    s32 stack_size;
    u32 gp;
    s32 initial_priority, current_priority;
    u32 attr, option;
};

struct ThreadStatus {
    s32 status;
    u32 function, stack;
    s32 stack_size;
    u32 gp;
    s32 initial_priority, current_priority;
    u32 attr, option, wait_type, wait_id, wakeups;
};
_Static_assert(sizeof(struct Thread) == 752 && __builtin_offsetof(struct Thread, status) == 0x2C0
                   && __builtin_offsetof(struct Thread, priority) == 0x2C0 + 24
                   && __builtin_offsetof(struct Thread, wait_type) == 0x2C0 + 28
                   && __builtin_offsetof(struct Thread, wakeups) == 0x2C0 + 36
                   && __builtin_offsetof(struct ThreadStatus, current_priority) == 24
                   && __builtin_offsetof(struct ThreadStatus, attr) == 28
                   && __builtin_offsetof(struct ThreadStatus, wait_type) == 36
                   && __builtin_offsetof(struct ThreadStatus, wakeups) == 44,
               "shortest.S has a thread's size and where its status is read and written");
_Static_assert(WAITING == 0x04 && DORMANT == 0x10, "shortest.S has two of a thread's statuses");

static s64 create_thread(u64 from) {
    const struct ThreadParameters* given = (const struct ThreadParameters*)(u32)from;
    if (free_count > 0) {
        const s32 id = free_ids[free_first];
        free_first = (free_first + 1) % THREADS;
        --free_count;
        struct Thread* thread = &threads[id];
        live[live_count++] = (u8)id;
        thread->status = DORMANT;
        thread->function = given->function;
        thread->stack = given->stack;
        thread->stack_size = (u32)given->stack_size;
        thread->gp = given->gp;
        thread->initial_priority = thread->priority = given->initial_priority;
        thread->wait_type = WAIT_NONE;
        thread->wait_id = 0;
        thread->wakeups = 0;
        return id;
    }
    return -1;
}

static s64 delete_thread(u64 id) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread || thread->status != DORMANT) { // Itself, one that runs, or none at all
        return -1;
    }
    thread->status = 0;
    free_id(id_of(thread));
    return id_of(thread);
}

static s64 start_thread(u64 id, u64 argument) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread || thread->status != DORMANT) {
        return -1;
    }
    set_context(thread, (u32)argument);
    make_ready(thread);
    return id_of(thread);
}

// Ends the thread that runs: it's as it was before it was started.
static s64 exit_thread(void) {
    struct Thread* thread = &threads[current];
    leave_line(thread);
    thread->status = DORMANT;
    thread->priority = thread->initial_priority;
    thread->wakeups = 0;
    reschedule = 1;
    return 0;
}

static s64 exit_delete_thread(void) {
    leave_line(&threads[current]);
    threads[current].status = 0;
    free_id(current);
    reschedule = 1;
    return 0;
}

static s64 terminate_thread(u64 id) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread || thread == &threads[current] || thread->status == 0
        || thread->status == DORMANT) {
        return -1;
    }
    if (thread->status & WAITING) {
        leave_sema(thread);
    }
    leave_line(thread);
    thread->status = DORMANT;
    thread->priority = thread->initial_priority;
    thread->wait_type = WAIT_NONE;
    thread->wakeups = 0;
    return id_of(thread);
}

// Returns the priority there was. The thread goes behind the others of its new priority, even
// when the new one is the old one: that's how a thread gives up its turn. A thread that
// hasn't been started is refused, and so is a priority of 128 (watched: probes/thread4.c).
static s64 change_priority(u64 id, u64 priority) {
    struct Thread* thread = thread_of(id, 1);
    if (!thread || thread->status == 0 || thread->status == DORMANT || (u32)priority >= PRIORITIES) {
        return -1;
    }
    reschedule = 1;
    const s32 before = thread->priority;
    const int in_line = thread->status == RUNNING || thread->status == READY;
    if (in_line) {
        leave_line(thread);
    }
    thread->priority = (s32)priority;
    if (in_line) {
        join_line(thread);
    }
    return before;
}

// The first thread in line of a priority goes behind the others of it, and the priority is
// what's returned, whether a thread had it or not. The thread running is in the line too: it
// gives its turn to the next of its own priority.
static s64 rotate_ready(u64 priority) {
    if ((u32)priority >= PRIORITIES) {
        return -1;
    }
    for (s32 at = 0; at < line_count; ++at) {
        struct Thread* thread = &threads[line[at]];
        if (thread->priority == (s32)priority) {
            leave_line(thread);
            join_line(thread);
            reschedule = 1;
            break;
        }
    }
    return (s32)priority;
}

// Sony's 2.00 answers 1 to DisableDispatchThread and to EnableDispatchThread, and a thread
// woken between the two takes over all the same (watched: probes/thread4.c).
static s64 dispatch_as_ever(void) {
    return 1;
}

// Call 0x50, which PS2SDK names CreateEventFlag: under Sony's 2.00 it takes nothing and
// returns how many threads there are (watched: probes/counts.c).
static s64 count_threads(void) {
    return live_count;
}

static s64 get_thread_id(void) {
    return current;
}

// Returns the thread's status. A number in range with no thread answers as a thread whose
// status is 0, and only a number out of range fails.
static s64 refer_status(u64 id, u64 to) {
    const struct Thread* thread = thread_of(id, 1);
    if (!thread) {
        return -1;
    }
    struct ThreadStatus* status = (struct ThreadStatus*)(u32)to;
    if (status) {
        status->status = thread->status;
        if (thread->status == 0) {
            return 0; // What else a console's kernel writes then wasn't asked
        }
        status->function = thread->function;
        status->stack = thread->stack;
        status->stack_size = (s32)thread->stack_size;
        status->gp = thread->gp;
        status->initial_priority = thread->initial_priority;
        status->current_priority = thread->priority;
        status->attr = 0; // What a thread was made with isn't kept
        status->option = 0;
        status->wait_type = thread->wait_type;
        status->wait_id = thread->wait_id;
        status->wakeups = thread->wakeups;
    }
    return thread->status;
}

static s64 sleep_thread(void) {
    struct Thread* thread = &threads[current];
    if (thread->wakeups > 0) {
        --thread->wakeups;
    } else {
        leave_line(thread);
        thread->status = WAITING;
        thread->wait_type = WAIT_SLEEP;
        thread->wait_id = 0;
        reschedule = 1;
    }
    return current;
}

s64 wakeup_thread(u64 id) { // Reached from the shortest way for a thread that waits, or itself
    struct Thread* thread = thread_of(id, 0);
    if (!thread || thread->status == 0 || thread->status == DORMANT
        || (thread == &threads[current] && nesting == 1)) { // A thread can't wake itself
        return -1;
    }
    if ((thread->status & WAITING) && thread->wait_type == WAIT_SLEEP) {
        thread->wait_type = WAIT_NONE;
        if (thread->status & SUSPENDED) {
            thread->status = SUSPENDED;
        } else {
            make_ready(thread);
        }
    } else {
        ++thread->wakeups; // Kept for its next sleep
    }
    return id_of(thread);
}

// Ends a thread's sleep or its wait for a semaphore, which answers -1 to the thread. A thread
// that isn't waiting is left as it is, and its number is returned all the same; a suspended
// one stays suspended.
static s64 release_wait(u64 id) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread || (s32)id == 0 || thread->status == 0) {
        return -1;
    }
    if (thread->status & WAITING) {
        leave_sema(thread);
        thread->context.gpr[2].lo = (u64)(s64)-1;
        thread->wait_type = WAIT_NONE;
        if (thread->status & SUSPENDED) {
            thread->status = SUSPENDED;
        } else {
            make_ready(thread);
        }
    }
    return id_of(thread);
}

static s64 cancel_wakeup(u64 id) {
    struct Thread* thread = thread_of(id, 1);
    if (!thread || thread->status == 0) {
        return -1;
    }
    const u32 kept = thread->wakeups;
    thread->wakeups = 0;
    return kept;
}

static s64 suspend_thread(u64 id) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread) {
        return -1;
    }
    if (thread->status == RUNNING) {
        return id_of(thread); // A thread that suspends itself is told it worked, and goes on
    }
    if (thread->status == READY) {
        leave_line(thread);
        thread->status = SUSPENDED;
    } else if (thread->status == WAITING) {
        thread->status = WAITING | SUSPENDED;
    } else {
        return -1;
    }
    return id_of(thread);
}

static s64 resume_thread(u64 id) {
    struct Thread* thread = thread_of(id, 0);
    if (!thread || !(thread->status & SUSPENDED)) {
        return -1;
    }
    if (thread->status & WAITING) {
        thread->status = WAITING;
    } else {
        make_ready(thread);
    }
    return id_of(thread);
}

// --- What a program's start-up code asks

// The arguments ExecPS2 was given, kept until the new program's start-up code asks for them.
enum { ARGUMENTS = 16, ARGUMENT_TEXT = 256 };
static u32 argument_count;
static char argument_text[ARGUMENT_TEXT];

// What InitMainThread fills in for the start-up code: PS2SDK's start-up code reads it so.
struct Arguments {
    s32 count;
    u32 text[ARGUMENTS];
    char kept[ARGUMENT_TEXT];
};

static void give_arguments(struct Arguments* to) {
    u32 at = 0;
    to->count = (s32)argument_count;
    for (u32 i = 0; i < argument_count; ++i) {
        to->text[i] = (u32)&to->kept[at];
        do {
            to->kept[at] = argument_text[at];
        } while (argument_text[at++] != 0);
    }
}

// Keeps a program's arguments, with the one that comes before them when there is one.
static void keep_arguments(const char* first, u32 count, const u32* given) {
    u32 at = 0;
    argument_count = 0;
    for (u32 i = first ? 0 : 1; i <= count && argument_count < ARGUMENTS; ++i) {
        if (i > 0 && !given) {
            break;
        }
        const char* text = i == 0 ? first : (const char*)given[i - 1];
        u32 length = 0;
        while (text[length] != 0) {
            ++length;
        }
        if (at + length + 1 > ARGUMENT_TEXT) {
            break;
        }
        for (u32 letter = 0; letter <= length; ++letter) {
            argument_text[at++] = text[letter];
        }
        ++argument_count;
    }
}

// The asking thread goes on alone, as a program's first, at `entry`.
static void start_over(u32 entry, u32 gp) {
    free_first = free_count = 0;
    live[0] = 0;
    live[1] = (u8)current;
    live_count = 2;
    line[0] = (u8)current; // Which runs, and its priority is 1 from here
    line[1] = 0;
    line_count = 2;
    for (s32 id = 1; id < THREADS; ++id) {
        if (id != current) {
            threads[id].status = 0;
            free_id(id);
        }
    }
    reset_semas();
    reset_handlers();
    end_deci2();
    set_hardware(); // The start state, for the program that's coming
    set_masks();

    struct Thread* thread = &threads[current];
    thread->function = (u32)entry;
    thread->gp = (u32)gp;
    thread->initial_priority = 0;
    thread->priority = 1;
    thread->wakeups = 0;
    thread->context.epc = (u32)entry;
    thread->context.gpr[28].lo = (u32)gp;
    // A program starts with EIE clear, as BIOS 2.00 and 1.60 start it: its interrupts are
    // off until its own start-up code turns them on. 1.10 started it as any thread
    thread->context.status = STATUS_THREAD & ~STATUS_EIE;
    thread->context.fcr31 = 0; // No flags left of the program before's arithmetic
    root = SHARED_THREAD_RETURN;
    heap_end = 0;
}

// The first program again, in place of whatever runs, from an interrupt's end (watch.c): as
// ExecPS2 by a thread that could be made to ask. If only the kernel's own thread was running,
// thread 1 is the one that goes on.
void restart_program(u32 entry, u32 gp, const char* name) {
    if (current == 0) {
        current = 1;
    }
    start_over(entry, gp);
    struct Thread* thread = &threads[current];
    thread->status = RUNNING;
    thread->wait_type = 0;
    current_context = &thread->context;
    keep_arguments(name, 0, 0);
}

// Starts another program in place of the one that asks: ExecPS2(where it starts, its gp, the
// count of its arguments, the arguments). The thread that asks goes on as the new program's
// first, its registers as they were but for where it runs and its gp; every other thread,
// every semaphore and every handler goes. docs/ee-kernel/exec.md has what was seen of Sony's.
static s64 exec(u64 entry, u64 gp, u64 count, u64 arguments) {
    keep_arguments(0, (u32)count, (const u32*)(u32)arguments);
    start_over((u32)entry, (u32)gp);
    return (s64)calling->gpr[2].lo;
}

// Starts a program from a file in place of the one that asks: LoadExecPS2(the file's name, the
// count of its arguments, the arguments). The new program's first argument is the name, and
// the ones given follow. Everything of the old program goes, its memory too, and the asking
// thread goes on in EELOAD, the ROM's program that has the IOP restarted and the file loaded
// (eeload/eeload.c), with the arguments in the page under it.
// docs/ee-kernel/loadexec.md has what was seen of Sony's.
enum { LOADER_ARGUMENTS = 0x0009F000, SCRATCHPAD = 0x70000000, SCRATCHPAD_SIZE = 0x4000 };

static s64 load_exec(u64 name, u64 count, u64 arguments) {
    keep_arguments((const char*)(u32)name, (u32)count, (const u32*)(u32)arguments);
    for (u64* at = (u64*)(0x80000000 | USER_MEMORY); at < (u64*)(0x80000000 | MEMORY_SIZE); ++at) {
        *at = 0;
    }
    for (u64* at = (u64*)SCRATCHPAD; at < (u64*)(SCRATCHPAD + SCRATCHPAD_SIZE); ++at) {
        *at = 0;
    }
    set_shared(); // What the kernel keeps in programs' memory was cleared with it
    const u32 entry = load_from_rom("EELOAD");
    if (!entry) {
        stop("the ROM has no EELOAD to load a program with");
    }
    give_arguments((struct Arguments*)LOADER_ARGUMENTS);
    start_over(entry, 0);
    reset_sif();
    threads[current].context.gpr[4].lo = LOADER_ARGUMENTS;
    threads[current].context.gpr[4].hi = 0;
    return (s64)calling->gpr[2].lo;
}

// KExit, call 4, and _ExecOSD, 0x7B: the program ends and the console's own is started in its
// place, as LoadExecPS2 would start it. Sony's 2.00 was watched to do the same for both
// (scripts/loadexec-test). _ExecOSD takes arguments for it.
static s64 exit_to_osdsys(void) {
    return load_exec((u64)(u32)"rom0:OSDSYS", 0, 0);
}
static s64 exec_osdsys(u64 count, u64 arguments) {
    return load_exec((u64)(u32)"rom0:OSDSYS", count, arguments);
}

// Gives the first thread its stack and its arguments, and returns where its stack pointer
// starts. A stack address of -1 asks for one that ends 4 KB under the top of memory.
static s64 init_main_thread(u64 gp, u64 stack, u64 stack_size, u64 arguments, u64 given_root) {
    struct Thread* thread = &threads[current];
    if ((u32)arguments != 0) {
        give_arguments((struct Arguments*)(u32)arguments);
    }
    thread->gp = (u32)gp;
    thread->stack_size = (u32)stack_size;
    thread->stack = (u32)stack == 0xFFFFFFFF ? MEMORY_SIZE - 0x1000 - (u32)stack_size : (u32)stack;
    root = (u32)given_root;
    // 0x2A0 under its top: with that, a program's stack pointer deep in its first run is
    // where Sony's kernel had it (docs/ee-kernel/exec.md).
    return (s64)(thread->stack + thread->stack_size - 0x2A0);
}

// The heap runs from where the program says to the first thread's stack, or for as long as
// the program says.
static s64 init_heap(u64 start, u64 size) {
    heap_end = (s32)size == -1 ? threads[current].stack : (u32)start + (u32)size;
    return heap_end;
}

static s64 end_of_heap(void) {
    return heap_end;
}

void set_thread_calls(void) {
    static const struct Call calls[] = {
        {0x04, LEAVES, LONG, CALL(exit_to_osdsys), 0},
        {0x06, LEAVES, LONG, CALL(load_exec), 0},
        {0x7B, LEAVES, LONG, CALL(exec_osdsys), 0},
        {0x07, LEAVES, LONG, CALL(exec), 0},
        {0x20, ANSWERS, SHORT, CALL(create_thread), 0},
        {0x21, ANSWERS, SHORT, CALL(delete_thread), 0},
        {0x22, CHANGES, SHORT, CALL(start_thread), 0},
        {0x23, LEAVES, LONG, CALL(exit_thread), 0},
        {0x24, LEAVES, LONG, CALL(exit_delete_thread), 0},
        {0x25, ANSWERS, LONG, CALL(terminate_thread), 0},
        {0x26, ANSWERS, LONG, CALL(terminate_thread), 0},
        {0x27, ANSWERS, SHORT, CALL(dispatch_as_ever), 0},
        {0x28, ANSWERS, SHORT, CALL(dispatch_as_ever), 0},
        {0x29, CHANGES, SHORT, CALL(change_priority), 0},
        {0x2A, CHANGES, SHORT, CALL(change_priority), 0},
        {0x2B, CHANGES, SHORT, CALL(rotate_ready), 0},
        {0x2C, CHANGES, SHORT, CALL(rotate_ready), 0},
        {0x2D, CHANGES, SHORT, CALL(release_wait), 0},
        {0x2E, CHANGES, SHORT, CALL(release_wait), 0},
        {0x2F, ANSWERS, SHORT, CALL(get_thread_id), shortest_thread_id},
        {0x30, ANSWERS, SHORT, CALL(refer_status), shortest_refer_thread},
        {0x31, ANSWERS, SHORT, CALL(refer_status), shortest_refer_thread},
        {0x32, CHANGES, SHORT, CALL(sleep_thread), 0},
        {0x33, CHANGES, SHORT, CALL(wakeup_thread), 0},
        {0x34, CHANGES, SHORT, CALL(wakeup_thread), shortest_wakeup},
        {0x35, ANSWERS, SHORT, CALL(cancel_wakeup), shortest_cancel_wakeup},
        {0x36, ANSWERS, SHORT, CALL(cancel_wakeup), shortest_cancel_wakeup},
        {0x37, ANSWERS, SHORT, CALL(suspend_thread), 0},
        {0x38, ANSWERS, SHORT, CALL(suspend_thread), 0},
        {0x39, CHANGES, SHORT, CALL(resume_thread), 0},
        {0x3A, CHANGES, SHORT, CALL(resume_thread), 0},
        {0x50, ANSWERS, SHORT, CALL(count_threads), 0},
        {0x3C, ANSWERS, LONG, CALL(init_main_thread), 0},
        {0x3D, ANSWERS, LONG, CALL(init_heap), 0},
        {0x3E, ANSWERS, LONG, CALL(end_of_heap), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}

// Thread 0 is the kernel's own, which runs when no other can. The program is thread 1, at
// priority 1 from a first priority of 0, as a console's kernel has a program's first thread.
void set_threads(u32 entry, u32 gp, const char* name) {
    struct Thread* nothing = &threads[0];
    nothing->status = READY;
    nothing->priority = nothing->initial_priority = PRIORITIES;
    nothing->context.epc = (u32)idle;
    nothing->context.status = STATUS_KERNEL | STATUS_EXL | STATUS_IE;

    struct Thread* first = &threads[1];
    first->function = entry;
    first->stack = MEMORY_SIZE - 0x1000 - 0x1000; // Until InitMainThread says
    first->stack_size = 0x1000;
    set_context(first, 0);
    first->status = RUNNING;
    first->initial_priority = 0;
    first->priority = 1;
    root = SHARED_THREAD_RETURN; // Until the program gives its own
    for (s32 id = 2; id < THREADS; ++id) {
        free_id(id);
    }
    live[0] = 0;
    live[1] = 1;
    live_count = 2;
    line[0] = 1;
    line[1] = 0;
    line_count = 2;
    current = 1;
    current_context = &first->context;
    first->gp = gp;
    first->context.gpr[28].lo = gp;
    // The first program is told its name, as Sony's kernels were watched to tell the ROM's
    keep_arguments(name, 0, 0);
}
