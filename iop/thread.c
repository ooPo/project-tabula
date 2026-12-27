// The core's threads, and Sony's calls for them as a layer over the core's own scheduler
// (docs/iop/threads.md). A thread is a stack and a frame in it: every exception keeps all the
// registers in a frame on the stack of what was running (start.S), and `scheduled` answers
// whose frame to come back by. A thread gives way by a system call, so one that stopped itself
// and one an interrupt stopped are the same thing.
//
// Who runs is the first ready thread of the best priority, in the order they became ready;
// a lower number is a better priority. The core's own loop is thread 0, under all of them.

#include "core.h"

enum {
    THREADS = 64,
    RUNNING = 1,
    READY = 2,
    WAITING = 4,
    DORMANT = 16,
    SLEEPING = 1, // What a waiting thread waits for
    DELAYED = 2,
    FOR_THE_CORE = 4,
    FOR_AN_EVENT = 8,
    FOR_A_SEMAPHORE = 16,
    FOR_A_BOX = 5, // As a thread's status gives it, which a box's waiter was watched to read
    FRAME = 160 / 4, // The frame's words (start.S)
    F_ARGUMENT = (16 + 4 * 3) / 4,
    F_FUNCTION = (16 + 4 * 7) / 4,
    F_GP = (16 + 4 * 27) / 4,
    F_BACK_TO = 148 / 4,
    F_STATUS = 152 / 4,
    LEAST_STACK = 0x200, // Taken to be: 0x100 was refused and 0x800 is in use
    KE_ILLEGAL_PRIORITY = -403,
    KE_ILLEGAL_STACK = -404,
    KE_UNKNOWN_THREAD = -407,
    KE_NOT_DORMANT = -414,
    KE_NO_MEMORY = -400,
    KE_ILLEGAL_THREAD = -406,
    KE_DORMANT = -413,
    KE_NOT_WAITING = -416,
    KE_RELEASED = -418,
};

struct Thread {
    u32 number; // 0 when the place is free
    u8 state, waits_for, priority, first_priority;
    u32 since;  // When it last became ready, by `order`
    u32* frame; // Where its registers are while it isn't running
    u8* stack;
    u32 stack_size;
    u32 function, gp, attribute, option;
    u32 wakeups;     // Wakeups that came while it wasn't asleep
    u32 passes;      // The same for the core's own waits
    u32 until[2];    // When a delay ends, low word first
    u32 tell;        // A thread to wake when this one ends, for the core's own use
    u32 flag, bits;  // The event flag it waits on, and for which bits
    u32 mode, asked; // All of them or any, and to clear; and when it began, by `order`
    u32* got;        // Where what was set goes
    s32 answer;      // What its wait returns
};

int in_interrupt;
static struct Thread threads[THREADS] __attribute__((section(".bss.after"))); // core.ld: after where commands arrive
static struct Thread* current = &threads[0];
static u32 order, made;
static u32 places = 1; // One past the highest place in use: what a look through them goes to

void thread_begins(void);
void give_way(void);

// --- Time: the core's 32-bit timer, counting the IOP's clock, and how often it has gone
// round. It's looked at often enough: at every interrupt, and whenever the core has nothing
// to do.

#define TIMER_COUNT REGISTER(0xBF8014A0)
#define TIMER_MODE REGISTER(0xBF8014A4)
#define TIMER_TARGET REGISTER(0xBF8014A8)
static u32 rounds, last_count;

static void time_now(u32* time) {
    const u32 count = TIMER_COUNT;
    if (count < last_count) {
        ++rounds;
    }
    last_count = count;
    time[0] = count;
    time[1] = rounds;
}

static int reached(const u32* time, const u32* until) {
    return time[1] > until[1] || (time[1] == until[1] && time[0] >= until[0]);
}

// --- Who runs.

static void make_ready(struct Thread* thread) {
    thread->state = READY;
    thread->waits_for = 0;
    thread->since = ++order;
}

static struct Thread* best(void) {
    struct Thread* found = &threads[0];
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (thread->number && (thread->state == RUNNING || thread->state == READY) &&
            (thread->priority < found->priority ||
             (thread->priority == found->priority && thread->since < found->since))) {
            found = thread;
        }
    }
    return found;
}

static void wake_delayed(void) {
    u32 time[2];
    time_now(time);
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (thread->number && thread->state == WAITING && thread->waits_for == DELAYED &&
            reached(time, thread->until)) {
            make_ready(thread);
        }
    }
}

// Called at the end of every exception with the frame just kept: answers the frame to come
// back by.
int hold_threads;

u32* scheduled(u32* frame) {
    current->frame = frame;
    if (hold_threads) {
        return frame;
    }
    wake_delayed();
    struct Thread* next = best();
    if (next != current) {
        if (current->state == RUNNING) {
            current->state = READY;
        }
        next->state = RUNNING;
        current = next;
    }
    return current->frame;
}

// After something that may have made another thread the one to run.
static void settle(u32 status) {
    const int other = !in_interrupt && best() != current;
    interrupts_back(status);
    if (other) {
        give_way();
    }
}

// What the core does when it has nothing else to: lets delays end and anything ready run.
void threads_idle(void) {
    const u32 status = interrupts_off();
    wake_delayed();
    settle(status);
}

void set_threads(void) {
    threads[0].number = 1;
    threads[0].state = RUNNING;
    threads[0].priority = threads[0].first_priority = 127;
    TIMER_TARGET = 0;
    TIMER_MODE = 0x50; // Counting the IOP's clock all the way round, its line raised at the target
}

// --- Sony's calls (thbase).

static struct Thread* thread_numbered(s32 number) {
    if (number == 0) {
        return current;
    }
    for (u32 i = 1; i < places; ++i) {
        if (threads[i].number == (u32)number) {
            return &threads[i];
        }
    }
    return 0;
}

s32 make_thread(const struct Asked* asked, u32 gp) {
    if (asked->priority < 1 || asked->priority > 126) {
        return KE_ILLEGAL_PRIORITY;
    }
    if (asked->stack_size < LEAST_STACK) {
        return KE_ILLEGAL_STACK;
    }
    const u32 status = interrupts_off();
    struct Thread* thread = 0;
    for (u32 i = 1; i < THREADS && !thread; ++i) {
        if (!threads[i].number) {
            thread = &threads[i];
            if (i >= places) {
                places = i + 1;
            }
        }
    }
    u8* stack = thread ? lend(asked->stack_size) : 0;
    if (!stack) {
        interrupts_back(status);
        return KE_NO_MEMORY;
    }
    // A number that's above the ones before it and says which place is its
    thread->number = (++made << 8) | (u32)(thread - threads);
    thread->state = DORMANT;
    thread->waits_for = 0;
    thread->priority = thread->first_priority = (u8)asked->priority;
    thread->stack = stack;
    thread->stack_size = asked->stack_size;
    thread->function = asked->function;
    thread->gp = gp;
    thread->attribute = asked->attribute;
    thread->option = asked->option;
    thread->wakeups = 0;
    thread->tell = 0;
    interrupts_back(status);
    return (s32)thread->number;
}

s32 lib_create_thread(const struct Asked* asked) {
    register u32 gp __asm__("$28"); // The caller's, which is the module's
    return make_thread(asked, gp);
}

s32 lib_start_thread(s32 number, u32 argument) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : 0;
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    if (thread->state != DORMANT) {
        interrupts_back(status);
        return KE_NOT_DORMANT;
    }
    // The frame it begins by, at the top of its stack under 16 bytes for its function's use
    u32* frame = (u32*)(thread->stack + (thread->stack_size & ~15u) - 16) - FRAME;
    for (u32 i = 0; i < FRAME; ++i) {
        frame[i] = 0;
    }
    frame[F_ARGUMENT] = argument;
    frame[F_FUNCTION] = thread->function;
    frame[F_GP] = thread->gp;
    frame[F_BACK_TO] = (u32)thread_begins;
    frame[F_STATUS] = 0x404; // Interrupts on once it's come back to, in kernel mode
    thread->frame = frame;
    thread->priority = thread->first_priority;
    thread->wakeups = 0;
    make_ready(thread);
    settle(status);
    return 0;
}

s32 lib_exit_thread(void) {
    interrupts_off();
    current->state = DORMANT;
    struct Thread* told = current->tell ? thread_numbered((s32)current->tell) : 0;
    current->tell = 0;
    if (told && told->state == WAITING && told->waits_for == SLEEPING) {
        make_ready(told);
    } else if (told) {
        ++told->wakeups;
    }
    give_way();
    stop("a thread that had ended ran");
}

void thread_ended(void) { // A thread's function returned (start.S)
    lib_exit_thread();
}

s32 lib_delete_thread(s32 number) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : 0;
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    if (thread->state != DORMANT) {
        interrupts_back(status);
        return KE_NOT_DORMANT;
    }
    take_back(thread->stack);
    thread->number = 0;
    interrupts_back(status);
    return 0;
}

s32 lib_thread_id(void) {
    return (s32)current->number;
}

s32 lib_change_priority(s32 number, s32 priority) {
    if (priority < 1 || priority > 126) {
        return KE_ILLEGAL_PRIORITY;
    }
    const u32 status = interrupts_off();
    struct Thread* thread = thread_numbered(number);
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    thread->priority = (u8)priority;
    if (thread->state == READY || thread->state == RUNNING) {
        thread->since = ++order; // It goes behind the others at its new priority
    }
    settle(status);
    return 0;
}

s32 lib_rotate_ready(s32 priority) {
    if (priority < 0 || priority > 126) {
        return KE_ILLEGAL_PRIORITY;
    }
    const u32 status = interrupts_off();
    if (priority == 0) {
        priority = current->priority;
    }
    // The first at that priority goes behind the rest of it
    struct Thread* first = 0;
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (thread->number && (thread->state == RUNNING || thread->state == READY) &&
            thread->priority == priority && (!first || thread->since < first->since)) {
            first = thread;
        }
    }
    if (first) {
        first->since = ++order;
    }
    settle(status);
    return 0;
}

struct Status { // What ReferThreadStatus fills in
    u32 attribute, option;
    s32 state;
    u32 function, stack;
    s32 stack_size;
    u32 gp;
    s32 first_priority, priority, waits_for, waits_on, wakeups;
    u32 registers, kept[4];
};

s32 lib_thread_status(s32 number, struct Status* to) {
    const u32 status = interrupts_off();
    const struct Thread* thread = thread_numbered(number);
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    *to = (struct Status){thread->attribute, thread->option, thread->state, thread->function,
                          (u32)thread->stack, (s32)thread->stack_size, thread->gp,
                          thread->first_priority, thread->priority, thread->waits_for, 0,
                          (s32)thread->wakeups, 0, {0, 0, 0, 0}};
    interrupts_back(status);
    return 0;
}

s32 lib_sleep_thread(void) {
    const u32 status = interrupts_off();
    if (current == &threads[0]) {
        stop("the core's own thread was put to sleep");
    }
    if (current->wakeups) {
        --current->wakeups;
        interrupts_back(status);
        return 0;
    }
    current->answer = 0;
    current->state = WAITING;
    current->waits_for = SLEEPING;
    interrupts_back(status);
    give_way();
    return current->answer;
}

s32 lib_wakeup_thread(s32 number) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : 0;
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    if (thread->state == WAITING && thread->waits_for == SLEEPING) {
        make_ready(thread);
    } else {
        ++thread->wakeups;
    }
    settle(status);
    return 0;
}

// A wait of the core's own, for a driver built into it: apart from sleeping, so that the
// wakeups a module sends its threads are never used up by it. It reads as a wait of kind 4,
// an event flag's, which is how a thread waiting in Sony's SIO2MAN was seen.
void core_wait(void) {
    const u32 status = interrupts_off();
    if (current->passes) {
        --current->passes;
        interrupts_back(status);
        return;
    }
    current->state = WAITING;
    current->waits_for = FOR_THE_CORE;
    interrupts_back(status);
    give_way();
}

void core_wake(s32 number) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : 0;
    if (!thread) {
        interrupts_back(status);
        return;
    }
    if (thread->state == WAITING && thread->waits_for == FOR_THE_CORE) {
        make_ready(thread);
    } else {
        ++thread->passes;
    }
    settle(status);
}

s32 lib_system_time(u32* time) {
    const u32 status = interrupts_off();
    time_now(time);
    interrupts_back(status);
    return 0;
}

// A delay is in microseconds, and the clock counts 36.864 to each.
s32 lib_delay_thread(u32 microseconds) {
    const u32 status = interrupts_off();
    if (current == &threads[0]) {
        stop("the core's own thread was delayed");
    }
    u32 time[2];
    time_now(time);
    const u32 ticks = microseconds * 36 + microseconds / 1000 * 864 +
                      microseconds % 1000 * 864 / 1000;
    current->until[0] = time[0] + ticks;
    current->until[1] = time[1] + (current->until[0] < time[0]);
    current->answer = 0;
    current->state = WAITING;
    current->waits_for = DELAYED;
    interrupts_back(status);
    give_way();
    return current->answer;
}

// --- A thread ended, or let go of its wait, from outside (tests/modules/boxes).

// ExitDeleteThread: the ROM's hasn't got it. Under BIOS 2.00, as under 1.10 and 1.60, it
// returned -1 and the thread went on.
s32 lib_exit_delete_thread(void) {
    return -1;
}

// TerminateThread: another thread is made as it was before it was started, whatever it was
// doing, and can be started again.
s32 lib_terminate_thread(s32 number) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : current;
    if (thread == current) {
        interrupts_back(status);
        return KE_ILLEGAL_THREAD;
    }
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    if (thread->state == DORMANT) {
        interrupts_back(status);
        return KE_DORMANT;
    }
    thread->state = DORMANT;
    thread->waits_for = 0;
    interrupts_back(status);
    return 0;
}

// ReleaseWaitThread, and from a handler: a waiting thread's wait ends there, and what it
// waited by returns -418. A wait of the core's own, in one of its drivers, isn't a
// module's to end: chosen, not watched.
s32 lib_release_wait(s32 number) {
    const u32 status = interrupts_off();
    struct Thread* thread = number ? thread_numbered(number) : 0;
    if (!in_interrupt && (thread == current || !number)) {
        interrupts_back(status);
        return KE_ILLEGAL_THREAD;
    }
    if (!thread || thread == &threads[0]) {
        interrupts_back(status);
        return KE_UNKNOWN_THREAD;
    }
    if (thread->state != WAITING || thread->waits_for == FOR_THE_CORE) {
        interrupts_back(status);
        return KE_NOT_WAITING;
    }
    thread->answer = KE_RELEASED;
    make_ready(thread);
    settle(status);
    return 0;
}

// SysClock2USec: a count of the IOP's clock, 36,864,000 a second, as seconds and what's
// over in microseconds.
void lib_from_clock(const u32* time, u32* seconds, u32* microseconds) {
    const unsigned long long count = (unsigned long long)time[1] << 32 | time[0];
    *seconds = (u32)(count / 36864000u);
    *microseconds = (u32)(count % 36864000u * 1000000u / 36864000u);
}

// --- For the core's own use: whether a thread has ended, and its going.

int thread_is_dormant(s32 number) {
    const struct Thread* thread = thread_numbered(number);
    return !thread || thread->state == DORMANT;
}

void thread_tells_at_end(s32 number, s32 whom) {
    struct Thread* thread = thread_numbered(number);
    if (thread) {
        thread->tell = (u32)whom;
    }
}

// --- Event flags (thevent): 32 bits that threads set, clear and wait on, as Sony's were
// watched to behave (docs/iop/interrupts.md). A wait is answered with all that's set; a
// wait that clears, clears all of it; waiters are seen to in the order they asked.

enum {
    FLAGS = 32,
    FOR_MANY = 2, ANY = 1, CLEAR = 0x10,
    NOT_A_FLAG = -409, ILLEGAL_ATTRIBUTE = -401, NOT_SET = -421, ONE_WAITER = -422,
    NO_BITS = -423, DELETED = -425, NO_ROOM = -400,
};

static struct Flag {
    u32 number; // 0 when the place is free
    u32 bits, attribute;
} flags[FLAGS];
static u32 flags_made;

static struct Flag* flag_numbered(s32 number) {
    struct Flag* flag = &flags[(u32)number % FLAGS];
    return number > 0 && flag->number == (u32)number ? flag : 0;
}

static int has(const struct Flag* flag, u32 bits, u32 mode) {
    return mode & ANY ? (flag->bits & bits) != 0 : (flag->bits & bits) == bits;
}

s32 lib_create_flag(const u32* asked) { // Its attribute, an option, and the bits it starts with
    if (asked[0] != 0 && asked[0] != FOR_MANY) {
        return ILLEGAL_ATTRIBUTE;
    }
    const u32 status = interrupts_off();
    s32 number = NO_ROOM;
    for (u32 i = 0; i < FLAGS; ++i) {
        if (!flags[i].number) {
            number = (s32)(++flags_made * FLAGS + i);
            flags[i] = (struct Flag){(u32)number, asked[2], asked[0]};
            break;
        }
    }
    interrupts_back(status);
    return number;
}

// Lets on every waiter whose bits are there, the first to have asked first.
static void see_to_waiters(struct Flag* flag) {
    for (;;) {
        struct Thread* next = 0;
        for (u32 i = 1; i < places; ++i) {
            struct Thread* thread = &threads[i];
            if (thread->number && thread->state == WAITING && thread->waits_for == FOR_AN_EVENT &&
                thread->flag == flag->number && has(flag, thread->bits, thread->mode) &&
                (!next || thread->asked < next->asked)) {
                next = thread;
            }
        }
        if (!next) {
            return;
        }
        if (next->got) {
            *next->got = flag->bits;
        }
        if (next->mode & CLEAR) {
            flag->bits = 0;
        }
        next->answer = 0;
        make_ready(next);
    }
}

s32 lib_set_flag(s32 number, u32 bits) {
    const u32 status = interrupts_off();
    struct Flag* flag = flag_numbered(number);
    if (!flag) {
        interrupts_back(status);
        return NOT_A_FLAG;
    }
    flag->bits |= bits;
    see_to_waiters(flag);
    settle(status);
    return 0;
}

s32 lib_clear_flag(s32 number, u32 bits) { // Keeps only the bits given
    const u32 status = interrupts_off();
    struct Flag* flag = flag_numbered(number);
    if (flag) {
        flag->bits &= bits;
    }
    interrupts_back(status);
    return flag ? 0 : NOT_A_FLAG;
}

static s32 ask_flag(s32 number, u32 bits, u32 mode, u32* got, int wait) {
    const u32 status = interrupts_off();
    struct Flag* flag = flag_numbered(number);
    if (!flag || !bits) {
        interrupts_back(status);
        return flag ? NO_BITS : NOT_A_FLAG;
    }
    if (has(flag, bits, mode)) {
        if (got) {
            *got = flag->bits;
        }
        if (mode & CLEAR) {
            flag->bits = 0;
        }
        interrupts_back(status);
        return 0;
    }
    if (!wait) {
        interrupts_back(status);
        return NOT_SET;
    }
    if (flag->attribute != FOR_MANY) {
        for (u32 i = 1; i < places; ++i) {
            if (threads[i].number && threads[i].state == WAITING &&
                threads[i].waits_for == FOR_AN_EVENT && threads[i].flag == flag->number) {
                interrupts_back(status);
                return ONE_WAITER;
            }
        }
    }
    current->flag = flag->number;
    current->bits = bits;
    current->mode = mode;
    current->got = got;
    current->asked = ++order;
    current->state = WAITING;
    current->waits_for = FOR_AN_EVENT;
    interrupts_back(status);
    give_way();
    return current->answer;
}

s32 lib_wait_flag(s32 number, u32 bits, u32 mode, u32* got) {
    return ask_flag(number, bits, mode, got, 1);
}

s32 lib_poll_flag(s32 number, u32 bits, u32 mode, u32* got) {
    return ask_flag(number, bits, mode, got, 0);
}

s32 lib_delete_flag(s32 number) { // Its waiters go on, told it's gone
    const u32 status = interrupts_off();
    struct Flag* flag = flag_numbered(number);
    if (!flag) {
        interrupts_back(status);
        return NOT_A_FLAG;
    }
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (thread->number && thread->state == WAITING && thread->waits_for == FOR_AN_EVENT &&
            thread->flag == flag->number) {
            thread->answer = DELETED;
            make_ready(thread);
        }
    }
    flag->number = 0;
    settle(status);
    return 0;
}

// The system's flag (thbase's GetSystemStatusFlag): an event flag of the kernel's own.
// Sony's was watched to have 0x208 set in it while the boot list was gone through, and
// 0xB01 once a program had started its side of the link. A SIFCMD sets bits in it and waits
// on them, Sony's own too. Which bit says what is taken from that: 0x100 that the EE has
// said where it takes commands, 0x800 that it wants remote calls, and at the list's end
// 0x008 put down and 0x001 set.
s32 lib_system_flag(void) {
    static s32 flag;
    if (!flag) {
        const u32 asked[3] = {FOR_MANY, 0, 0x208};
        flag = lib_create_flag(asked);
    }
    return flag;
}

void system_flag(u32 set, u32 clear) {
    const s32 flag = lib_system_flag();
    lib_set_flag(flag, set);
    if (clear) {
        const u32 status = interrupts_off();
        flag_numbered(flag)->bits &= ~clear;
        interrupts_back(status);
    }
}

// --- Semaphores (thsemap): a count that threads take from and give to, as Sony's were
// watched to behave (docs/iop/semaphores.md). Waiters go on in the order they asked.

enum {
    SEMAPHORES = 32,
    NOT_A_SEMAPHORE = -408, NOTHING_TO_TAKE = -419, AT_ITS_MOST = -420,
};

static struct Semaphore {
    u32 number; // 0 when the place is free
    s32 count, most;
} semaphores[SEMAPHORES];
static u32 semaphores_made;

static struct Semaphore* semaphore_numbered(s32 number) {
    struct Semaphore* semaphore = &semaphores[(u32)number % SEMAPHORES];
    return number > 0 && semaphore->number == (u32)number ? semaphore : 0;
}

static struct Thread* first_waiter(const struct Semaphore* semaphore) {
    struct Thread* first = 0;
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (thread->number && thread->state == WAITING && thread->waits_for == FOR_A_SEMAPHORE &&
            thread->flag == semaphore->number && (!first || thread->asked < first->asked)) {
            first = thread;
        }
    }
    return first;
}

s32 lib_create_semaphore(const s32* asked) { // Its attribute, an option, its count and its most
    if (asked[0] != 0 && asked[0] != 1) {
        return ILLEGAL_ATTRIBUTE;
    }
    const u32 status = interrupts_off();
    s32 number = NO_ROOM;
    for (u32 i = 0; i < SEMAPHORES; ++i) {
        if (!semaphores[i].number) {
            number = (s32)(++semaphores_made * SEMAPHORES + i);
            semaphores[i] = (struct Semaphore){(u32)number, asked[2], asked[3]};
            break;
        }
    }
    interrupts_back(status);
    return number;
}

s32 lib_signal_semaphore(s32 number) {
    const u32 status = interrupts_off();
    struct Semaphore* semaphore = semaphore_numbered(number);
    if (!semaphore) {
        interrupts_back(status);
        return NOT_A_SEMAPHORE;
    }
    struct Thread* waiter = first_waiter(semaphore);
    if (waiter) { // What's given goes straight to who has waited longest
        waiter->answer = 0;
        make_ready(waiter);
        settle(status);
        return 0;
    }
    const int full = semaphore->count >= semaphore->most;
    if (!full) {
        ++semaphore->count;
    }
    interrupts_back(status);
    return full ? AT_ITS_MOST : 0;
}

static s32 take_semaphore(s32 number, int wait) {
    const u32 status = interrupts_off();
    struct Semaphore* semaphore = semaphore_numbered(number);
    if (!semaphore) {
        interrupts_back(status);
        return NOT_A_SEMAPHORE;
    }
    if (semaphore->count > 0) {
        --semaphore->count;
        interrupts_back(status);
        return 0;
    }
    if (!wait) {
        interrupts_back(status);
        return NOTHING_TO_TAKE;
    }
    current->flag = semaphore->number;
    current->asked = ++order;
    current->state = WAITING;
    current->waits_for = FOR_A_SEMAPHORE;
    interrupts_back(status);
    give_way();
    return current->answer;
}

s32 lib_wait_semaphore(s32 number) { return take_semaphore(number, 1); }
s32 lib_poll_semaphore(s32 number) { return take_semaphore(number, 0); }

s32 lib_delete_semaphore(s32 number) { // Its waiters go on, told it's gone
    const u32 status = interrupts_off();
    struct Semaphore* semaphore = semaphore_numbered(number);
    if (!semaphore) {
        interrupts_back(status);
        return NOT_A_SEMAPHORE;
    }
    for (struct Thread* waiter; (waiter = first_waiter(semaphore)) != 0;) {
        waiter->answer = DELETED;
        make_ready(waiter);
    }
    semaphore->number = 0;
    settle(status);
    return 0;
}

// --- Alarms (thbase): a function called from an interrupt after a time, and again after
// the time it answers, until it answers 0. The core's timer raises its line at a target,
// which is kept at the soonest alarm's time.

enum { ALARMS = 16, TIMER_LINE = 16, HAS_ONE = -104, HAS_NONE = -105, SOON = 400 };

static struct Alarm {
    u32 (*function)(void*);
    void* given;
    u32 at[2];
} alarms[ALARMS];

static void aim(void) {
    const struct Alarm* soonest = 0;
    for (u32 i = 0; i < ALARMS; ++i) {
        if (alarms[i].function && (!soonest || reached(soonest->at, alarms[i].at))) {
            soonest = &alarms[i];
        }
    }
    if (!soonest) {
        return;
    }
    u32 time[2];
    TIMER_TARGET = soonest->at[0];
    time_now(time);
    if (reached(time, soonest->at)) { // Its time came meanwhile: the line is raised a little on
        TIMER_TARGET = time[0] + SOON;
    }
}

static s32 alarms_ring(void* given) {
    (void)given;
    u32 time[2];
    time_now(time);
    for (u32 i = 0; i < ALARMS; ++i) {
        struct Alarm* alarm = &alarms[i];
        if (alarm->function && reached(time, alarm->at)) {
            const u32 again = alarm->function(alarm->given);
            if (!again) {
                alarm->function = 0;
            } else {
                const u32 low = alarm->at[0] + again;
                alarm->at[1] += low < again;
                alarm->at[0] = low;
            }
        }
    }
    aim();
    return 1;
}

s32 lib_set_alarm(const u32* after, u32 (*function)(void*), void* given) {
    static int listening;
    const u32 status = interrupts_off();
    struct Alarm* place = 0;
    for (u32 i = 0; i < ALARMS; ++i) {
        if (alarms[i].function == function && alarms[i].given == given) {
            interrupts_back(status);
            return HAS_ONE;
        }
        if (!alarms[i].function && !place) {
            place = &alarms[i];
        }
    }
    if (!place) {
        interrupts_back(status);
        return NO_ROOM;
    }
    if (!listening) {
        listening = 1;
        lib_register_handler(TIMER_LINE, 1, alarms_ring, 0);
        lib_enable_line(TIMER_LINE);
    }
    u32 time[2];
    time_now(time);
    place->at[0] = time[0] + after[0];
    place->at[1] = time[1] + after[1] + (place->at[0] < time[0]);
    place->given = given;
    place->function = function;
    aim();
    interrupts_back(status);
    return 0;
}

s32 lib_cancel_alarm(u32 (*function)(void*), void* given) {
    const u32 status = interrupts_off();
    s32 result = HAS_NONE;
    for (u32 i = 0; i < ALARMS; ++i) {
        if (alarms[i].function == function && alarms[i].given == given) {
            alarms[i].function = 0;
            result = 0;
        }
    }
    interrupts_back(status);
    return result;
}

// A time in millionths of a second as the clock's counts, 36,864,000 a second, and back.
void lib_to_clock(u32 microseconds, u32* time) {
    const u32 whole = microseconds / 1000000, rest = microseconds % 1000000;
    const u32 low = whole * 36864000u, part = rest * 4608u / 125u;
    time[1] = (u32)(((unsigned long long)whole * 36864000u) >> 32) + (low + part < low);
    time[0] = low + part;
}

// --- Message boxes (thmsgbx): a queue of messages that are the sender's own memory, each
// beginning with a word for the queue's use and a byte of priority, and threads that wait
// for one (tests/modules/boxes). A box hands its messages out in the order sent, or lowest
// priority number first with attribute 4; and to its waiters longest first, or the thread of
// best priority first with attribute 1.

enum { BOXES = 32, BY_THREAD = 1, BY_MESSAGE = 4, NOT_A_BOX = -410, NO_MESSAGE = -424 };

struct Message {
    struct Message* next;
    u8 priority;
};

static struct Box {
    u32 number; // 0 when the place is free
    u32 attribute;
    struct Message* first;
} boxes[BOXES];
static u32 boxes_made;

static struct Box* box_numbered(s32 number) {
    struct Box* box = &boxes[(u32)number % BOXES];
    return number > 0 && box->number == (u32)number ? box : 0;
}

static struct Thread* box_waiter(const struct Box* box) {
    struct Thread* first = 0;
    for (u32 i = 1; i < places; ++i) {
        struct Thread* thread = &threads[i];
        if (!thread->number || thread->state != WAITING || thread->waits_for != FOR_A_BOX ||
            thread->flag != box->number) {
            continue;
        }
        const int better = !first ? 1
                           : (box->attribute & BY_THREAD) && thread->priority != first->priority
                                 ? thread->priority < first->priority
                                 : thread->asked < first->asked;
        if (better) {
            first = thread;
        }
    }
    return first;
}

s32 lib_create_box(const u32* asked) { // Its attribute and an option
    if (asked[0] & ~(u32)(BY_THREAD | BY_MESSAGE)) {
        return ILLEGAL_ATTRIBUTE;
    }
    const u32 status = interrupts_off();
    s32 number = NO_ROOM;
    for (u32 i = 0; i < BOXES; ++i) {
        if (!boxes[i].number) {
            number = (s32)(++boxes_made * BOXES + i);
            boxes[i] = (struct Box){(u32)number, asked[0], 0};
            break;
        }
    }
    interrupts_back(status);
    return number;
}

s32 lib_send_box(s32 number, struct Message* message) {
    const u32 status = interrupts_off();
    struct Box* box = box_numbered(number);
    if (!box) {
        interrupts_back(status);
        return NOT_A_BOX;
    }
    struct Thread* waiter = box_waiter(box);
    if (waiter) { // Straight to who's waiting
        *(struct Message**)waiter->got = message;
        waiter->answer = 0;
        make_ready(waiter);
        settle(status);
        return 0;
    }
    struct Message** at = &box->first;
    while (*at && (!(box->attribute & BY_MESSAGE) || (*at)->priority <= message->priority)) {
        at = &(*at)->next;
    }
    message->next = *at;
    *at = message;
    interrupts_back(status);
    return 0;
}

static s32 take_from_box(struct Message** to, s32 number, int wait) {
    const u32 status = interrupts_off();
    struct Box* box = box_numbered(number);
    if (!box) {
        interrupts_back(status);
        return NOT_A_BOX;
    }
    if (box->first) {
        *to = box->first;
        box->first = box->first->next;
        interrupts_back(status);
        return 0;
    }
    if (!wait) {
        interrupts_back(status);
        return NO_MESSAGE;
    }
    current->flag = box->number;
    current->got = (u32*)to;
    current->asked = ++order;
    current->state = WAITING;
    current->waits_for = FOR_A_BOX;
    interrupts_back(status);
    give_way();
    return current->answer;
}

s32 lib_receive_box(struct Message** to, s32 number) { return take_from_box(to, number, 1); }
s32 lib_poll_box(struct Message** to, s32 number) { return take_from_box(to, number, 0); }

s32 lib_delete_box(s32 number) { // Its waiters go on, told it's gone
    const u32 status = interrupts_off();
    struct Box* box = box_numbered(number);
    if (!box) {
        interrupts_back(status);
        return NOT_A_BOX;
    }
    for (struct Thread* waiter; (waiter = box_waiter(box)) != 0;) {
        waiter->answer = DELETED;
        make_ready(waiter);
    }
    box->number = 0;
    settle(status);
    return 0;
}
