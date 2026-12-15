// What the core's libraries do, behind the tables in exports.S: the few functions Project
// Emotion's modules call so far, each answering as Sony's was watched to (docs/iop/modules.md).

#include "core.h"

// --- For a table's first four, and for what isn't written.

s32 nothing(void) {
    return 0;
}

void not_written(void) {
    stop("tabula: a module called a library's function that isn't written\n");
}

// --- stdio and sysclib: printing by a format.

struct Out {
    char* at; // Where the next character goes, or 0 for the console
    s32 count;
};

static void put(struct Out* out, char c) {
    if (out->at) {
        *out->at++ = c;
    } else {
        say_byte(c);
    }
    ++out->count;
}

static void put_padded(struct Out* out, const char* text, u32 length, u32 width, int left,
                       char fill) {
    u32 i;
    if (fill == '0' && length && *text == '-') { // The sign goes before the zeros
        put(out, *text++);
        --length;
        width = width ? width - 1 : 0;
    }
    for (i = length; !left && i < width; ++i) {
        put(out, fill);
    }
    for (i = 0; i < length; ++i) {
        put(out, text[i]);
    }
    for (i = length; left && i < width; ++i) {
        put(out, ' ');
    }
}

// %d %i %u %x %X %p %c %s and %%, with a width, `-` and `0`, a precision for %s, and the
// lengths `l`, `h` and `z` taken as none. Returns how many characters it made.
static s32 format(struct Out* out, const char* text, __builtin_va_list list) {
    for (; *text; ++text) {
        if (*text != '%') {
            put(out, *text);
            continue;
        }
        int left = 0, limited = 0;
        char fill = ' ';
        u32 width = 0, limit = 0;
        for (++text; *text == '-' || *text == '0'; ++text) {
            if (*text == '-') {
                left = 1;
            } else {
                fill = '0';
            }
        }
        for (; *text >= '0' && *text <= '9'; ++text) {
            width = width * 10 + (u32)(*text - '0');
        }
        if (*text == '.') {
            limited = 1;
            for (++text; *text >= '0' && *text <= '9'; ++text) {
                limit = limit * 10 + (u32)(*text - '0');
            }
        }
        while (*text == 'l' || *text == 'h' || *text == 'z') {
            ++text;
        }
        if (left) {
            fill = ' ';
        }
        char digits[12];
        char* first = digits + sizeof digits;
        switch (*text) {
        case 'd':
        case 'i':
        case 'u':
        case 'x':
        case 'X':
        case 'p': {
            const u32 base = *text == 'd' || *text == 'i' || *text == 'u' ? 10 : 16;
            const char* const figures = *text == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            u32 value = __builtin_va_arg(list, u32);
            const int negative = (*text == 'd' || *text == 'i') && (s32)value < 0;
            if (negative) {
                value = 0u - value;
            }
            do {
                *--first = figures[value % base];
                value /= base;
            } while (value);
            if (negative) {
                *--first = '-';
            }
            put_padded(out, first, (u32)(digits + sizeof digits - first), width, left, fill);
            break;
        }
        case 'c':
            digits[0] = (char)__builtin_va_arg(list, int);
            put_padded(out, digits, 1, width, left, ' ');
            break;
        case 's': {
            const char* string = __builtin_va_arg(list, const char*);
            u32 length = 0;
            if (!string) {
                string = "(null)";
            }
            while (string[length] && !(limited && length == limit)) {
                ++length;
            }
            put_padded(out, string, length, width, left, ' ');
            break;
        }
        case '%': put(out, '%'); break;
        case 0: return out->count; // The format ended in the middle of one
        default:
            put(out, '%');
            put(out, *text);
            break;
        }
    }
    return out->count;
}

s32 lib_printf(const char* text, ...) {
    struct Out out = {0, 0};
    __builtin_va_list list;
    __builtin_va_start(list, text);
    // One call's characters go out together, with no other thread's between them
    const u32 status = interrupts_off();
    const s32 count = format(&out, text, list);
    interrupts_back(status);
    __builtin_va_end(list);
    return count;
}

s32 lib_sprintf(char* to, const char* text, ...) {
    struct Out out = {to, 0};
    __builtin_va_list list;
    __builtin_va_start(list, text);
    const s32 count = format(&out, text, list);
    __builtin_va_end(list);
    *out.at = 0;
    return count;
}

// --- sysclib: memory.

s32 lib_memcmp(const void* a, const void* b, u32 bytes) {
    const u8* one = a;
    const u8* other = b;
    for (; bytes; --bytes, ++one, ++other) {
        if (*one != *other) {
            return (s32)*one - (s32)*other;
        }
    }
    return 0;
}

void* lib_memcpy(void* to, const void* from, u32 bytes) {
    copy(to, from, bytes);
    return to;
}

char* lib_strncpy(char* to, const char* from, u32 most) {
    u32 at = 0;
    for (; at < most && from[at]; ++at) {
        to[at] = from[at];
    }
    for (; at < most; ++at) { // The rest is filled with nothing, as the C library's is
        to[at] = 0;
    }
    return to;
}

void* lib_memset(void* to, s32 value, u32 bytes) {
    u8* at = to;
    for (; bytes; --bytes) {
        *at++ = (u8)value;
    }
    return to;
}

// --- intrman: all interrupts off and back, by the register that lets them through. A read
// of it says whether they were let through and stops them.

#define I_CTRL REGISTER(0xBF801078)
enum { KE_CPUDI = -102, KE_NO_TIMER = -150 };

// --- timrman: the IOP's timers, lent one at a time (docs/iop/timers.md). A timer is asked
// for by what it counts, a bit for each (1 the IOP's clock, 2 the picture's dots, 4 its
// lines), how many bits it counts in and the most it can divide its clock by. The last
// 32-bit timer isn't lent: Sony's wasn't, and the core's threads count time with it.

static struct Timer {
    u16 offset;   // Of its registers, from 0xBF800000
    u8 bits;
    u8 counts;    // A bit for each thing it can count
    u16 divides;  // By this much at most
    u8 lent;
    u8 line;      // Its interrupt's
} timers[] = { // In the order they were seen lent
    {0x1120, 16, 1, 8, 0, 6},
    {0x1490, 32, 1, 256, 0, 15},
    {0x1100, 16, 1 | 2, 1, 0, 4},
    {0x1480, 32, 1 | 4, 1, 0, 14},
    {0x1110, 16, 1 | 4, 1, 0, 5},
};
enum { TIMERS = sizeof timers / sizeof timers[0], TIMER_ID = 0x2FE00000 };

static struct Timer* timer_of(s32 id) {
    for (u32 i = 0; i < TIMERS; ++i) {
        if (id == (s32)(TIMER_ID + (timers[i].offset >> 2)) && timers[i].lent) {
            return &timers[i];
        }
    }
    return 0;
}

s32 lib_lend_timer(s32 source, s32 bits, s32 prescale) {
    for (u32 i = 0; i < TIMERS; ++i) {
        struct Timer* timer = &timers[i];
        if (!timer->lent && (timer->counts & source) && timer->bits == bits &&
            prescale >= 1 && prescale <= (s32)timer->divides) {
            timer->lent = 1;
            return (s32)(TIMER_ID + (timer->offset >> 2));
        }
    }
    return KE_NO_TIMER;
}

s32 lib_timer_back(s32 id) {
    struct Timer* timer = timer_of(id);
    if (!timer) {
        return KE_NO_TIMER;
    }
    timer->lent = 0;
    return 0;
}

s32 lib_timer_line(s32 id) {
    const struct Timer* timer = timer_of(id);
    return timer ? timer->line : -1;
}

// A timer that's going already, by what it counts, its width and bits of its mode: watched
// to answer only for the IOP's clock in 32 bits, with the timer that's never lent, the one
// time is counted with. Its mode here is 0x50.
s32 lib_timer_going(s32 source, s32 bits, s32 mode, s32 mask) {
    return (source & 1) && bits == 32 && (0x50 & mask) == mode ? (s32)(TIMER_ID + (0x14A0 >> 2))
                                                               : KE_NO_TIMER;
}

// A lent timer's three registers, read and written: its count, its mode (read, it's the
// timer's state) and what it counts to. 0, or nothing done, for a number that isn't one's.
static volatile u32* timer_registers(s32 id) {
    const struct Timer* timer = timer_of(id);
    return timer ? &REGISTER(0xBF800000 + timer->offset) : 0;
}

u32 lib_timer_state(s32 id) {
    volatile u32* at = timer_registers(id);
    return at ? at[1] : 0;
}

void lib_timer_set_count(s32 id, u32 count) {
    volatile u32* at = timer_registers(id);
    if (at) {
        at[0] = count;
    }
}

void lib_timer_set_target(s32 id, u32 target) {
    volatile u32* at = timer_registers(id);
    if (at) {
        at[2] = target;
    }
}

u32 lib_timer_target(s32 id) {
    volatile u32* at = timer_registers(id);
    return at ? at[2] : 0;
}

u32 lib_timer_count(s32 id) {
    const struct Timer* timer = timer_of(id);
    return timer ? REGISTER(0xBF800000 + timer->offset) : 0;
}

void lib_timer_mode(s32 id, s32 mode) {
    const struct Timer* timer = timer_of(id);
    if (timer) {
        REGISTER(0xBF800000 + timer->offset + 4) = (u32)mode;
    }
}

u32 lib_strlen(const char* text) {
    u32 length = 0;
    while (text[length]) {
        ++length;
    }
    return length;
}

char* lib_strcat(char* to, const char* from) {
    char* at = to + lib_strlen(to);
    while ((*at++ = *from++) != 0) {
    }
    return to;
}

s32 lib_strncmp(const char* a, const char* b, u32 most) {
    for (; most; --most, ++a, ++b) {
        if (*a != *b || !*a) {
            return (s32)(u8)*a - (s32)(u8)*b;
        }
    }
    return 0;
}

s32 lib_strcmp(const char* a, const char* b) {
    return lib_strncmp(a, b, ~0u);
}

char* lib_strcpy(char* to, const char* from) {
    char* at = to;
    while ((*at++ = *from++) != 0) {
    }
    return to;
}

// --- Ten more of the C library's, which the network's modules ask for (docs/history/monitor.md).
// Each does what Sony's was watched to do (tests/modules/clib).

void* lib_memmove(void* to, const void* from, u32 bytes) {
    u8* out = to;
    const u8* in = from;
    if (out < in) {
        for (u32 i = 0; i < bytes; ++i) {
            out[i] = in[i];
        }
    } else {
        for (u32 i = bytes; i > 0; --i) {
            out[i - 1] = in[i - 1];
        }
    }
    return to;
}

void lib_bzero(void* to, u32 bytes) {
    lib_memset(to, 0, bytes);
}

// The last of a character in a text, its end counted as one of its characters.
char* lib_strrchr(const char* text, s32 wanted) {
    const char* found = 0;
    for (;; ++text) {
        if (*text == (char)wanted) {
            found = text;
        }
        if (!*text) {
            return (char*)found;
        }
    }
}

static int one_of(char c, const char* set) {
    for (; *set; ++set) {
        if (*set == c) {
            return 1;
        }
    }
    return 0;
}

// The next part of a text between any of `ends`, which is cut off there. With no text given
// it goes on from where the last call stopped.
char* lib_strtok(char* text, const char* ends) {
    static char* next;
    if (!text) {
        text = next;
    }
    if (!text) {
        return 0;
    }
    while (*text && one_of(*text, ends)) {
        ++text;
    }
    if (!*text) {
        next = 0;
        return 0;
    }
    char* const part = text;
    while (*text && !one_of(*text, ends)) {
        ++text;
    }
    if (*text) {
        *text = 0;
        next = text + 1;
    } else {
        next = 0;
    }
    return part;
}

// What a character is, in bits: 1 a capital, 2 a small letter, 4 a digit, 8 space, 0x10
// punctuation, 0x20 a control, 0x40 a letter that's a hexadecimal digit. Sony's is a table of
// 128; past it, nothing.
u8 lib_character_class(char c) {
    const u8 u = (u8)c;
    if (u >= 9 && u <= 13) {
        return 0x08;
    }
    if (u < 32 || u == 127) {
        return 0x20;
    }
    if (u > 127) {
        return 0;
    }
    if (u == ' ') {
        return 0x18;
    }
    if (u >= '0' && u <= '9') {
        return 0x04;
    }
    if (u >= 'A' && u <= 'Z') {
        return u <= 'F' ? 0x41 : 0x01;
    }
    if (u >= 'a' && u <= 'z') {
        return u <= 'f' ? 0x42 : 0x02;
    }
    return 0x10;
}

char lib_tolower(char c) {
    return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}

// A number from a text. Space before it is passed over; with `minus_taken`, one '-' after
// that, and never a '+'; then "0x" when the base is 16 or 0, which makes it 16. A base of 0
// is otherwise 10: a leading 0 doesn't make it 8. A number too big wraps round. Where it
// stopped is after everything taken, digits or not.
static u32 number_from(const char* text, char** end, s32 base, int minus_taken) {
    const char* at = text;
    while (lib_character_class(*at) & 0x08) {
        ++at;
    }
    int negative = 0;
    if (minus_taken && *at == '-') {
        negative = 1;
        ++at;
    }
    if ((base == 16 || base == 0) && at[0] == '0' && (at[1] == 'x' || at[1] == 'X')) {
        base = 16;
        at += 2;
    }
    if (base == 0) {
        base = 10;
    }
    u32 value = 0;
    for (;; ++at) {
        const char c = *at;
        const s32 digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10
                        : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 99;
        if (digit >= base) {
            break;
        }
        value = value * (u32)base + (u32)digit;
    }
    if (end) {
        *end = (char*)at;
    }
    return negative ? 0u - value : value;
}

s32 lib_strtol(const char* text, char** end, s32 base) {
    return (s32)number_from(text, end, base, 1);
}

u32 lib_strtoul(const char* text, char** end, s32 base) {
    return number_from(text, end, base, 0);
}
