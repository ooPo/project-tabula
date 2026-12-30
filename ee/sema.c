// The kernel's semaphores. docs/ee-kernel/semaphores.md is what a console's kernel showed, and
// each call here does that, its oddities included: a count goes past its maximum, waiters are
// woken in the order they came whatever their priorities, and waiting on a number in range
// that has no semaphore returns at once as if it had taken one.

#include "kernel.h"

enum { SEMAS = 256 };

struct Sema {
    s32 used, count, max_count, waiting;
    u32 attr, option;
} __attribute__((aligned(32))); // 32 bytes, so that the shortest way finds one by a shift
struct Sema semas[SEMAS]; // Read by the shortest way too (shortest.S), which counts on this:
_Static_assert(sizeof(struct Sema) == 32 && __builtin_offsetof(struct Sema, used) == 0
                   && __builtin_offsetof(struct Sema, count) == 4
                   && __builtin_offsetof(struct Sema, waiting) == 12,
               "shortest.S has a semaphore's size and places");

struct SemaParameters {
    s32 count, max_count, init_count, wait_threads;
    u32 attr, option;
};

_Static_assert(__builtin_offsetof(struct Sema, max_count) == 8
                   && __builtin_offsetof(struct Sema, attr) == 16
                   && __builtin_offsetof(struct Sema, option) == 20
                   && __builtin_offsetof(struct SemaParameters, max_count) == 4
                   && __builtin_offsetof(struct SemaParameters, wait_threads) == 12
                   && __builtin_offsetof(struct SemaParameters, attr) == 16,
               "shortest.S has where a semaphore's status is read and written");

static struct Sema* sema_of(u64 id) {
    const s32 number = (s32)id;
    return number >= 0 && number < SEMAS && semas[number].used ? &semas[number] : 0;
}

// Each semaphore's line of waiting threads, in the order they came: its first and its last,
// and each thread has the one behind it (kernel.h). 0 is none: the kernel's own thread never
// waits. So the thread that has waited longest is read, not looked for.
static u8 first_in_line[SEMAS], last_in_line[SEMAS];

static void join_line(s32 id, s32 thread) {
    threads[thread].behind = 0;
    if (first_in_line[id]) {
        threads[last_in_line[id]].behind = (u32)thread;
    } else {
        first_in_line[id] = (u8)thread;
    }
    last_in_line[id] = (u8)thread;
}

// Takes a thread out of a semaphore's line, wherever in it the thread is.
static void leave_line_of(s32 id, s32 thread) {
    s32 before = 0;
    s32 at = first_in_line[id];
    while (at && at != thread) {
        before = at;
        at = (s32)threads[at].behind;
    }
    if (!at) {
        return;
    }
    if (before) {
        threads[before].behind = threads[at].behind;
    } else {
        first_in_line[id] = (u8)threads[at].behind;
    }
    if (last_in_line[id] == at) {
        last_in_line[id] = (u8)before;
    }
}

// The thread that has waited longest on a semaphore, taken out of its line.
static struct Thread* first_waiter(s32 id) {
    const s32 first = first_in_line[id];
    if (!first) {
        return 0;
    }
    leave_line_of(id, first);
    return &threads[first];
}

// Ends a thread's wait. A suspended thread stays suspended.
static void wake(struct Thread* thread, s32 result) {
    thread->context.gpr[2].lo = (u64)(s64)result;
    thread->wait_type = WAIT_NONE;
    if (thread->status & SUSPENDED) {
        thread->status = SUSPENDED;
    } else {
        make_ready(thread);
    }
}

void leave_sema(struct Thread* thread) {
    if (thread->wait_type == WAIT_SEMA && thread->wait_id < SEMAS) {
        --semas[thread->wait_id].waiting;
        leave_line_of((s32)thread->wait_id, (s32)(thread - threads));
    }
}

static s64 create_sema(u64 from) {
    const struct SemaParameters* given = (const struct SemaParameters*)(u32)from;
    if (given->init_count < 0) {
        return -1;
    }
    for (s32 id = 0; id < SEMAS; ++id) { // The lowest number free
        struct Sema* sema = &semas[id];
        if (!sema->used) {
            sema->used = 1;
            sema->count = given->init_count;
            sema->max_count = given->max_count;
            sema->waiting = 0;
            sema->attr = given->attr;
            sema->option = given->option;
            return id;
        }
    }
    return -1;
}

// Call 0x51, PS2SDK's DeleteEventFlag: under Sony's 2.00 it returns how many semaphores
// there are (watched: probes/counts.c).
static s64 count_semas(void) {
    s32 count = 0;
    for (s32 id = 0; id < SEMAS; ++id) {
        count += semas[id].used != 0;
    }
    return count;
}

static s64 delete_sema(u64 id) {
    struct Sema* sema = sema_of(id);
    if (!sema) {
        return -1;
    }
    for (struct Thread* thread; (thread = first_waiter((s32)id)) != 0;) {
        wake(thread, -1);
    }
    sema->used = 0;
    return (s32)id;
}

s64 signal_sema(u64 id) { // Reached from the shortest way when a thread waits
    struct Sema* sema = sema_of(id);
    if (!sema) {
        return -1;
    }
    struct Thread* thread = sema->waiting ? first_waiter((s32)id) : 0; // Not looked for if none
    if (thread) {
        --sema->waiting;
        wake(thread, (s32)id);
    } else {
        ++sema->count; // Past its maximum too
    }
    return (s32)id;
}

static s64 wait_sema(u64 id) {
    const s32 number = (s32)id;
    if (number < 0 || number >= SEMAS) {
        return -1;
    }
    struct Sema* sema = &semas[number];
    if (!sema->used) {
        return number; // As a console's kernel does for one that's been deleted
    }
    if (sema->count > 0) {
        --sema->count;
        return number;
    }
    struct Thread* thread = &threads[current];
    reschedule = 1;
    leave_line(thread);
    thread->status = WAITING;
    thread->wait_type = WAIT_SEMA;
    thread->wait_id = (u32)number;
    join_line(number, current);
    ++sema->waiting;
    return number; // Its answer when it's woken, unless the semaphore is deleted first
}

static s64 poll_sema(u64 id) {
    struct Sema* sema = sema_of(id);
    if (!sema || sema->count <= 0) {
        return -1;
    }
    --sema->count;
    return (s32)id;
}

// Writes everything but the first count, which a console's kernel leaves as the caller had it.
static s64 refer_sema(u64 id, u64 to) {
    const struct Sema* sema = sema_of(id);
    if (!sema) {
        return -1;
    }
    struct SemaParameters* status = (struct SemaParameters*)(u32)to;
    status->count = sema->count;
    status->max_count = sema->max_count;
    status->wait_threads = sema->waiting;
    status->attr = sema->attr;
    status->option = sema->option;
    return (s32)id;
}

void reset_semas(void) {
    for (s32 id = 0; id < SEMAS; ++id) {
        semas[id].used = 0;
        first_in_line[id] = last_in_line[id] = 0;
    }
}

void set_sema_calls(void) {
    static const struct Call calls[] = {
        {0x40, ANSWERS, SHORT, CALL(create_sema), 0},
        {0x41, CHANGES, SHORT, CALL(delete_sema), 0},
        {0x49, CHANGES, SHORT, CALL(delete_sema), 0},
        {0x51, ANSWERS, SHORT, CALL(count_semas), 0},
        {0x42, CHANGES, SHORT, CALL(signal_sema), 0},
        {0x43, CHANGES, SHORT, CALL(signal_sema), shortest_signal_sema},
        {0x44, CHANGES, SHORT, CALL(wait_sema), 0},
        {0x45, ANSWERS, SHORT, CALL(poll_sema), 0},
        {0x46, ANSWERS, SHORT, CALL(poll_sema), shortest_poll_sema},
        {0x47, ANSWERS, SHORT, CALL(refer_sema), shortest_refer_sema},
        {0x48, ANSWERS, SHORT, CALL(refer_sema), shortest_refer_sema},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
