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

void stop(const char* why) {
    say("tabula: the kernel stops: ");
    say(why);
    say("\n");
    for (;;) {
    }
}
