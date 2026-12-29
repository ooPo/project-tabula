// The kernel's semaphores. docs/ee-kernel/semaphores.md is what a console's kernel showed, and
// each call here does that, its oddities included: a count goes past its maximum, waiters are
// woken in the order they came whatever their priorities, and waiting on a number in range
// that has no semaphore returns at once as if it had taken one.

#include "kernel.h"

enum { SEMAS = 256 };

struct Sema {
    s32 used, count, max_count, waiting;
    u32 attr, option;
};
struct Sema semas[SEMAS]; // Read by the shortest way too (shortest.S), which counts on this:
_Static_assert(sizeof(struct Sema) == 24 && __builtin_offsetof(struct Sema, used) == 0
                   && __builtin_offsetof(struct Sema, count) == 4
                   && __builtin_offsetof(struct Sema, waiting) == 12,
               "shortest.S has a semaphore's size and places");
static u32 arrivals;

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

// The thread that has waited longest on a semaphore.
static struct Thread* first_waiter(s32 id) {
    struct Thread* first = 0;
    for (s32 each = 0; each < live_count; ++each) {
        struct Thread* thread = &threads[live[each]];
        if ((thread->status & WAITING) && thread->status != DORMANT
            && thread->wait_type == WAIT_SEMA && (s32)thread->wait_id == id
            && (!first || thread->waiting < first->waiting)) {
            first = thread;
        }
    }
    return first;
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
    thread->waiting = ++arrivals;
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
    }
}

void set_sema_calls(void) {
    system_calls[0x40] = CALL(create_sema);
    system_calls[0x41] = CALL(delete_sema);
    system_calls[0x42] = system_calls[0x43] = CALL(signal_sema);
    system_calls[0x44] = CALL(wait_sema);
    system_calls[0x45] = system_calls[0x46] = CALL(poll_sema);
    system_calls[0x47] = system_calls[0x48] = CALL(refer_sema);
}
