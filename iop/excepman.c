// The exception manager's library, `excepman`: a module's handlers for the processor's
// exceptions. What's here is what Sony's was watched to do (tests/modules/traps), and
// docs/iop/excepman.md has it.
//
// A handler is a record (PS2SDK's public exception_handler_struct_t): a word the manager
// writes, a word of the handler's own, and its code. The word the manager writes is where
// the code of the next handler is, which a handler jumps to when the exception isn't its
// own. Each of the sixteen exceptions has its handlers in order of a priority, and after
// the last of them comes the newest of the handlers for any exception, then the one before
// it, and last the core's own (start.S), which stops. For interrupts and system calls the
// core's own is among the rest as Sony's was seen to be, at priority 2 and the oldest
// there: a module's handler at 0, 1 or 2 is entered before it, and one at 3 never is,
// since the core's passes nothing on.

#ifdef TABULA_PIECE // Built as EXCEPMAN, a module of its own (modules/excepman.c)
#include "modules/piece.h"
enum { OWN_AMONG = 0 }; // There the interrupt manager registers its own, as any module does
#else
#include "core.h"
enum { OWN_AMONG = 1 };
#endif

enum { EXCEPTIONS = 16, HANDLERS = 32, CODE = 8, KE_NO_EXCEPTION = -50, KE_NOT_THERE = -51, KE_THERE = -52 };

struct Record {
    u32 next, own;
};

static struct Kept {
    struct Record* record; // None when the place is free
    s32 exception;         // -1 for any
    s32 priority;
} kept[HANDLERS];

u32 first_code[EXCEPTIONS]; // What start.S jumps to for each exception
extern const u8 own_entry[];

static struct Kept* find(const struct Record* record, s32 exception) {
    for (u32 i = 0; i < HANDLERS; ++i) {
        if (kept[i].record == record && kept[i].exception == exception) {
            return &kept[i];
        }
    }
    return 0;
}

// Every record's word and the table are written again from what's kept. A place's number
// stands for when it was taken only among those of one priority, so each is given a count.
static u32 counts[HANDLERS], count;

static void join(void) {
    // Those for any, the newest first
    u32 after_all = (u32)own_entry;
    for (;;) {
        struct Kept* oldest = 0;
        for (u32 i = 0; i < HANDLERS; ++i) {
            if (kept[i].record && kept[i].exception < 0 && kept[i].record->next == 0 &&
                (!oldest || counts[i] < counts[oldest - kept])) {
                oldest = &kept[i];
            }
        }
        if (!oldest) {
            break;
        }
        oldest->record->next = after_all;
        after_all = (u32)oldest->record + CODE;
    }
    // Each exception's own, from the last of them back: the highest priority's number
    // first, and among those of one priority the oldest.
    for (s32 exception = 0; exception < EXCEPTIONS; ++exception) {
        const int cores = OWN_AMONG && (exception == 0 || exception == 8);
        u32 next = after_all;
        for (int low = 0; low < 2; ++low) { // Those at priority 3, then the rest
            if (low && cores) {
                next = (u32)own_entry;
            }
            for (;;) {
                struct Kept* last = 0;
                for (u32 i = 0; i < HANDLERS; ++i) {
                    if (!kept[i].record || kept[i].exception != exception || kept[i].record->next != 0 ||
                        (!low && kept[i].priority != 3)) {
                        continue;
                    }
                    if (!last || kept[i].priority > last->priority ||
                        (kept[i].priority == last->priority && counts[i] < counts[last - kept])) {
                        last = &kept[i];
                    }
                }
                if (!last) {
                    break;
                }
                last->record->next = next;
                next = (u32)last->record + CODE;
            }
        }
        first_code[exception] = next;
    }
}

static void join_again(void) {
    for (u32 i = 0; i < HANDLERS; ++i) {
        if (kept[i].record) {
            kept[i].record->next = 0;
        }
    }
    join();
}

static s32 keep(struct Record* record, s32 exception, s32 priority) {
    const u32 status = interrupts_off();
    s32 answer = KE_THERE;
    if (!find(record, exception)) {
        for (u32 i = 0; i < HANDLERS; ++i) {
            if (!kept[i].record) {
                kept[i] = (struct Kept){record, exception, priority & 3};
                counts[i] = ++count;
                join_again();
                answer = 0;
                break;
            }
        }
        if (answer) {
            stop("more exception handlers than the core keeps");
        }
    }
    interrupts_back(status);
    return answer;
}

static s32 let_go(struct Record* record, s32 exception) {
    const u32 status = interrupts_off();
    struct Kept* found = find(record, exception);
    if (found) {
        found->record = 0;
        join_again();
    }
    interrupts_back(status);
    return found ? 0 : KE_NOT_THERE;
}

// A priority is its two low bits; a lower number comes first, and of two with one number
// the newer.
s32 lib_exception_handler_at(s32 exception, s32 priority, struct Record* record) {
    return exception < 0 || exception >= EXCEPTIONS ? KE_NO_EXCEPTION : keep(record, exception, priority);
}

s32 lib_exception_handler(s32 exception, struct Record* record) {
    return lib_exception_handler_at(exception, 2, record);
}

s32 lib_exception_handler_for_any(struct Record* record) { return keep(record, -1, 0); }

s32 lib_release_exception_handler(s32 exception, struct Record* record) {
    return exception < 0 || exception >= EXCEPTIONS ? KE_NOT_THERE : let_go(record, exception);
}

s32 lib_release_exception_handler_for_any(struct Record* record) { return let_go(record, -1); }

void set_exceptions(void) { join(); }
