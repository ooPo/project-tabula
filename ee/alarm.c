// The kernel's alarms: a program's function called once, a number of the display's lines from
// now. docs/ee-kernel/alarms.md is what a console showed of them, and this does that.
//
// Timer 3 counts lines, round and round its 16 bits, and belongs to the kernel for this. An
// alarm is due at a line, counted in 32 bits; the alarms are kept in the order they're due,
// and the timer's compare at the count the first is due at. Its interrupt, the interrupt
// controller's line 12, is on from the reset.

#include "kernel.h"

#define T3_COUNT (*(volatile u32*)0xB0001800)
#define T3_MODE (*(volatile u32*)0xB0001810)
#define T3_COMP (*(volatile u32*)0xB0001820)

enum {
    ALARMS = 32, LINE = 12,
    WATCH = 8192, // Lines between the watch's looks: about half a second
    COUNT_LINES = 0x003, COUNTING = 0x080, COMPARE_INTERRUPT = 0x100, REACHED = 0x400,
};

struct Alarm {
    u32 time, function, argument;
    u32 due;  // In lines counted in 32 bits (lines_now): its low 16 are the timer's count then
    s32 next; // The one due after it, or -1
};
static struct Alarm alarms[ALARMS];
static u32 set_bits; // A bit for each alarm that's set, by its number
static u32 own_bits; // And for each set by one of the numbers of Sony's kernel's own alarms
static s32 first = -1; // The alarm due soonest: they're kept in the order they're due

// The timer's lines counted in 32 bits, so that an alarm more than half the timer's round
// away isn't taken for one that's late. Right while it's read once a round of the timer at
// least, which an alarm that's set sees to; with none set a round missed changes nothing,
// since its low 16 bits are the timer's count either way.
static u32 lines, last_count;
static u32 lines_now(void) {
    const u32 count = T3_COUNT & 0xFFFF;
    lines += (count - last_count) & 0xFFFF;
    last_count = count;
    return lines;
}

// Points the timer at the alarm due soonest. With none set it stays where it was, and its
// interrupt comes once a round of the timer to nothing: the interrupt controller's line
// is on from the reset, as it reads under Sony's kernel with or without an alarm set
// (watched, 2026-12-31: docs/ee-kernel/alarms.md).
static void aim(void) {
    if (watch_bits && (first < 0 || alarms[first].due - lines_now() > WATCH)) {
        T3_COMP = (T3_COUNT + WATCH) & 0xFFFF; // The watch's look, with no alarm sooner
    } else if (first >= 0) {
        T3_COMP = alarms[first].due & 0xFFFF;
    }
}

// Returns the alarm's number: the lowest free. There are 32.
static s64 set_alarm(u64 time, u64 function, u64 argument) {
    const s32 number = (s32)calling->gpr[3].lo < 0 ? -(s32)calling->gpr[3].lo : (s32)calling->gpr[3].lo;
    for (s32 id = 0; id < ALARMS; ++id) {
        struct Alarm* alarm = &alarms[id];
        if (!(set_bits >> id & 1)) {
            set_bits |= 1u << id;
            own_bits = (own_bits & ~(1u << id)) | (u32)(number == 0x18 || number == 0x1E) << id;
            alarm->time = (u32)time & 0xFFFF;
            alarm->due = lines_now() + alarm->time;
            alarm->function = (u32)function;
            alarm->argument = (u32)argument;
            // After every one due before it or with it
            s32* link = &first;
            while (*link >= 0 && (s32)(alarms[*link].due - alarm->due) <= 0) {
                link = &alarms[*link].next;
            }
            alarm->next = *link;
            *link = id;
            aim();
            return id;
        }
    }
    return -1;
}

// Returns the timer's count less the time the alarm was set for, as a number of 16 bits:
// what a console returned in the one case asked, a time less than the count, and what
// Sony's BIOS was watched to return for thirteen times from 1 to 65535, most of them more
// than the count (experiments/2026-12-30/alarmtime). -1 for an alarm that isn't set.
static s64 release_alarm(u64 id) {
    if ((u32)id >= ALARMS || !(set_bits >> (u32)id & 1)) {
        return -1;
    }
    struct Alarm* alarm = &alarms[(u32)id];
    set_bits &= ~(1u << (u32)id);
    s32* link = &first;
    while (*link != (s32)id) {
        link = &alarms[*link].next;
    }
    *link = alarm->next;
    aim();
    return (s64)((T3_COUNT - alarm->time) & 0xFFFF);
}

// The timer reached its compare: every alarm that's due is called, soonest due first, with
// its number, the count it was due at and its argument, and is set no longer. Two due at
// the same line ring in the order they were set.
static __attribute__((noinline)) s32 ring_first(void) {
    const s32 id = first;
    const struct Alarm* alarm = &alarms[id];
    if ((s32)(lines_now() - alarm->due) < 0) {
        return 0; // Not yet, and so none after it
    }
    first = alarm->next;
    set_bits &= ~(1u << id);
    call_handler((u32)id, alarm->due & 0xFFFF, alarm->argument, alarm->function, 0);
    return 1;
}
void ring_alarms(void) {
    T3_MODE = COUNT_LINES | COUNTING | COMPARE_INTERRUPT | REACHED; // Writing the flag clears it
    while (first >= 0 && ring_first()) { // On its own, so that nothing is kept across a function
    }
    if (watch_bits) {
        watch_look();
    }
    if (first >= 0 || watch_bits) {
        aim();
    }
}

void reset_alarms(void) {
    set_bits = 0;
    first = -1;
    last_count = lines = T3_COUNT & 0xFFFF;
    // The compare interrupt's bit is also how a program's library sees that the kernel has
    // alarms, and leaves its own replacement for them out (docs/ee-kernel/kernel.md).
    T3_MODE = COUNT_LINES | COUNTING | COMPARE_INTERRUPT | REACHED;
    if (!(I_MASK & (1u << LINE))) {
        I_MASK = 1u << LINE; // Writing a mask's bit turns it over: on
    }
    aim(); // The watch's first look
}

// 253 and 254 are each two calls, told apart by the number's sign, because two libraries
// number the four differently and both leave their own code out for a kernel with alarms.
// PS2SDK's has ReleaseAlarm at 254 and its SetAlarm for a handler at -253; the library in
// games has ReleaseAlarm at 253, as two games of the census call it, and so, it's taken,
// its SetAlarm for a handler at -254 (docs/ee-kernel/alarms.md).
static s64 set_or_release(u64 a, u64 function, u64 argument) {
    return (s32)calling->gpr[3].lo < 0 ? set_alarm(a, function, argument) : release_alarm(a);
}

// Call 0x52, which counts the alarms of Sony's kernel's own that are set: here, the ones
// set by its numbers (docs/ee-kernel/small.md).
static s64 count_own_alarms(void) {
    s32 count = 0;
    for (s32 id = 0; id < ALARMS; ++id) {
        count += set_bits & own_bits & (1u << id) ? 1 : 0;
    }
    return count;
}

// 0x18 and 0x19, with 0x1E and 0x1F for a handler, are Sony's kernel's own alarms, which
// under Sony's stop the machine or never ring. Tabula's answers them with these alarms,
// Naomi's decision of 2026-12-30: one kind, by either set of numbers.
void set_alarm_calls(void) {
    static const struct Call calls[] = {
        {0x18, ANSWERS, LONG, CALL(set_alarm), 0},
        {0x19, ANSWERS, LONG, CALL(release_alarm), 0},
        {0x1E, ANSWERS, LONG, CALL(set_alarm), 0},
        {0x1F, ANSWERS, LONG, CALL(release_alarm), 0},
        {0x52, ANSWERS, SHORT, CALL(count_own_alarms), 0},
        {0xFC, ANSWERS, LONG, CALL(set_alarm), 0},
        {0xFD, ANSWERS, LONG, CALL(set_or_release), 0},
        {0xFE, ANSWERS, LONG, CALL(set_or_release), 0},
        {0xFF, ANSWERS, LONG, CALL(release_alarm), 0},
    };
    add_calls(calls, sizeof calls / sizeof calls[0]);
}
