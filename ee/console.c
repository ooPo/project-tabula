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

// --- On a console the serial port shows nothing, so a kernel that was handed one
// (main.c) says that it has stopped on the screen: the GS's background, with both of its
// pictures put off, blinking against black. White for a system call the kernel hasn't got,
// cyan for an exception of the TLB's, yellow for an address or a bus error, red for any
// other stop.

u32 on_console;
static u32 stop_colour;

void show_stop(u32 colour) {
    if (!stop_colour) {
        stop_colour = colour;
    }
}

void stop(const char* why) {
    say("tabula: the kernel stops: ");
    say(why);
    say("\n");
    show_stop(0x0000FF);
    for (;;) {
        if (on_console) {
            GS_PMODE = 0;
            GS_BGCOLOR = stop_colour;
            for (volatile u32 i = 0; i < 12000000; ++i) {
            }
            GS_BGCOLOR = 0;
            for (volatile u32 i = 0; i < 12000000; ++i) {
            }
        }
    }
}
