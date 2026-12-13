// The kernel's own words, through the EE's serial port: a register that takes a letter. Nothing
// is connected to it on a console as sold; an emulator shows what's written.

#include "kernel.h"

#define SERIAL (*(volatile u8*)0xB000F180)

void say(const char* text) {
    while (*text) {
        SERIAL = (u8)*text++;
    }
}

void say_hex(u32 value) {
    for (int shift = 28; shift >= 0; shift -= 4) {
        SERIAL = (u8) "0123456789abcdef"[(value >> shift) & 15];
    }
}

void say_number(s32 value) {
    char digits[12];
    int count = 0;
    u32 rest = value < 0 ? 0u - (u32)value : (u32)value;
    do {
        digits[count++] = (char)('0' + rest % 10);
        rest /= 10;
    } while (rest != 0);
    if (value < 0) {
        SERIAL = '-';
    }
    while (count > 0) {
        SERIAL = (u8)digits[--count];
    }
}

// --- On a console, where the serial port shows nothing: how far things got, as the screen's
// colour, when the kernel was handed the console with colours asked for (handover.h). The
// GS's background, which is all the screen shows while both its pictures are off.
//
// A steady colour is the furthest stage reached, in this order:
//   black    the first program has made no system call
//   grey     it has made one
//   blue     it has given a handler for the vertical blank's start
//   yellow   and that interrupt is let through, by the mask as read back
//   orange   the interrupt came, and the handler was called and hasn't come back
//   green    it came back
//   magenta  sixty have come back
// A stop blinks, against black: white for a system call the kernel hasn't got, cyan for an
// exception of the TLB's, yellow for an address or a bus error, red for any other.

#define GS_BGCOLOR (*(volatile u64*)0xB20000E0)

u32 colours;
static u32 stage, blinking;

void show_stage(u32 reached) {
    static const u32 colour[] = {0x000000, 0x808080, 0xFF0000, 0x00FFFF, 0x0080FF, 0x00FF00, 0xFF00FF};
    if (colours && !blinking && reached > stage) {
        stage = reached;
        GS_BGCOLOR = colour[reached];
    }
}

// And a trace the IOP can read, where a program on the IOP still answers and the EE's side
// doesn't: with colours asked for, the kernel keeps a log of words (each system call with
// its first argument, and what trace() is given besides), and whenever no thread can run it
// plays the log out, over and over, through the EE's word of the link, MSCOM, which a
// program's library writes once when it starts and nothing reads after. Each word is held
// long enough to be read: a marker with the word's place in the log, 0xA5 in the top byte,
// and then the word. After the log come the registers of the link and the interrupts as they
// stand, with 0xA6 in the marker's top byte. scripts/console-trace reads it on the host.

#define REGISTER(address) (*(volatile u32*)(address))
#define MSCOM REGISTER(0xB000F200)
enum { LOG = 768, HOLD = 12000000 }; // Of Count's ticks: some hundredths of a second
static u32 log_words[LOG];
static volatile u32 logged;

void trace(u32 word) {
    if (colours) { // The last LOG words are kept
        log_words[logged++ % LOG] = word;
    }
}

static void hold(u32 word) {
    u32 start, now;
    MSCOM = word;
    __asm__ volatile("mfc0 %0, $9" : "=r"(start));
    do {
        __asm__ volatile("mfc0 %0, $9" : "=r"(now));
    } while (now - start < HOLD);
}

// What the kernel's own thread runs in place of idling, in kernel mode with interrupts on.
void trace_idle(void) {
    static const u32 live[] = {
        0xB000C000, 0xB000C010, 0xB000C020, 0xB000C030, // SIF0, from the IOP: CHCR, MADR, QWC, TADR
        0xB000C400, 0xB000C410, 0xB000C420, 0xB000C430, // SIF1, to the IOP
        0xB000E000, 0xB000E010, 0xB000E020, 0xB000F520, // D_CTRL, D_STAT, D_PCR, D_ENABLER
        0xB000F000, 0xB000F010,                         // I_STAT, I_MASK
        0xB000F210, 0xB000F220, 0xB000F230,             // SMCOM, MSFLG, SMFLG
    };
    for (;;) {
        const u32 end = logged, count = end < LOG ? end : LOG;
        for (u32 i = 0; i < count; ++i) { // Oldest first
            hold(0xA5000000 | i);
            hold(log_words[(end - count + i) % LOG]);
        }
        for (u32 i = 0; i < sizeof live / sizeof live[0]; ++i) {
            hold(0xA6000000 | i);
            hold(REGISTER(live[i]));
        }
        hold(0xA7000000 | count); // The end of a round, and how long the log is
        say("tabula: the trace's round is out, of ");
        say_number((s32)count);
        say(" words\n");
    }
}

void show_stop(u32 colour) {
    if (colours && !blinking) {
        blinking = colour;
    }
}

void stop(const char* why) {
    say("tabula: the kernel stops: ");
    say(why);
    say("\n");
    show_stop(0x0000FF);
    for (;;) {
        if (colours) {
            GS_BGCOLOR = blinking;
            for (volatile u32 i = 0; i < 12000000; ++i) {
            }
            GS_BGCOLOR = 0;
            for (volatile u32 i = 0; i < 12000000; ++i) {
            }
        }
    }
}
